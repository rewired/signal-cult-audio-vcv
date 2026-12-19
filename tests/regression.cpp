#include <engine/Engine.hpp>
#include <history.hpp>
#include <context.hpp>
#include <random.hpp>
#undef PRIVATE
#include "../src/drift/plugin.cpp"
#include "../src/plate.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

static void checkCondition(bool passed, const char* expr, const char* path, int line) {
    if (passed)
        return;
    std::fprintf(stderr, "%s:%d: regression check failed: %s\n", path, line, expr);
    std::exit(EXIT_FAILURE);
}

#define CHECK(expr) checkCondition(bool(expr), #expr, __FILE__, __LINE__)

// A1 & A3: Plate Field initialization deadlock & targeted Undo regression tests.
static void testPlateDeadlockAndUndo() {
    Context ctx;
    ctx.engine = new engine::Engine;
    ctx.history = new history::State;
    contextSet(&ctx);

    auto* plate = new plates::Plate;
    plate->id = 42;
    {
        std::lock_guard<std::mutex> lock(plate->guard);
        plate->name = "Drums";
        plate->accent = 0x20e6c1;
        plate->size = 0;
    }
    ctx.engine->addModule(plate);

    // Watchdog: if Field constructor deadlocks, abort cleanly with exit code 42.
    std::atomic<bool> done{false};
    std::thread watchdog([&] {
        for (int i = 0; i < 100 && !done.load(std::memory_order_acquire); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if (!done.load(std::memory_order_acquire)) {
            std::fprintf(stderr, "Timeout: deadlock in Plate Field constructor!\n");
            std::_Exit(42);
        }
    });

    const uint32_t revBefore = plate->revision.load(std::memory_order_acquire);
    {
        plates::Field nameField(plate, false, false);
        CHECK(nameField.text == "Drums");
        CHECK(!nameField.edited);
        plates::Field colorField(plate, true, false);
        CHECK(colorField.text == "#20E6C1");
        CHECK(!colorField.edited);
    }
    done.store(true, std::memory_order_release);
    watchdog.join();

    // Opening and closing fields without editing must not bump revision or push undo history.
    CHECK(plate->revision.load(std::memory_order_acquire) == revBefore);
    CHECK(ctx.history->actions.empty());

    // A3: Opening name field, changing size separately, closing name field without editing ->
    // MUST push only "change plate size" (no spurious "rename plate").
    {
        plates::Field nameField(plate, false, false);
        int beforeSize = 0;
        {
            std::lock_guard<std::mutex> lock(plate->guard);
            beforeSize = plate->size;
            plate->size = 24;
        }
        plates::commitPlateInt(plate, plates::PlateAction::Prop::Size, "change plate size", beforeSize, 24);
    }
    CHECK(ctx.history->actions.size() == 1);
    CHECK(ctx.history->actions[0]->name == "change plate size");

    // A3: Editing name field pushes exactly one "rename plate" action whose undo only reverts name.
    {
        plates::Field nameField(plate, false, false);
        nameField.setText("Bass");
        CHECK(nameField.edited);
    }
    CHECK(ctx.history->actions.size() == 2);
    CHECK(ctx.history->actions[1]->name == "rename plate");
    CHECK(plate->name == "Bass");
    CHECK(plate->size == 24);

    ctx.history->undo();
    CHECK(plate->name == "Drums");
    CHECK(plate->size == 24);
    ctx.history->redo();
    CHECK(plate->name == "Bass");
    CHECK(plate->size == 24);

    // A3: Editing color field pushes accent undo without touching name or size.
    {
        plates::Field colorField(plate, true, false);
        colorField.setText("#E5334B");
        CHECK(colorField.edited);
    }
    CHECK(ctx.history->actions.size() == 3);
    CHECK(plate->accent == 0xE5334B);
    ctx.history->undo();
    CHECK(plate->accent == 0x20e6c1);
    CHECK(plate->name == "Bass");
    CHECK(plate->size == 24);

    // A preset chosen while the text editor is still alive must follow the typed edit.
    {
        plates::Field field(plate,true,false);
        field.setText("#ABCDEF");
        field.chooseAccent(0x6491ff);
        CHECK(field.text == "#6491FF");
    }
    CHECK(ctx.history->actions.size() == 4); // replaces the undone accent action
    CHECK(plate->accent == 0x6491ff);
    ctx.history->undo();
    CHECK(plate->accent == 0xabcdef);
    ctx.history->undo();
    CHECK(plate->accent == 0x20e6c1);
    ctx.history->redo();
    CHECK(plate->accent == 0xabcdef);
    ctx.history->redo();
    CHECK(plate->accent == 0x6491ff);

    ctx.engine->removeModule(plate);
    delete plate;
    contextSet(nullptr);
    std::printf("Plate A1 (no deadlock) & A3 (targeted undo) OK\n");
}

// A2: Drift late poly cable plugging across all 5 output types.
static void testDriftLatePolyPlugging() {
    Drift m;
    m.params[Poly].setValue(2); // Groups of 4 -> hubs on tracks 3 and 7
    // Process while all outputs are disconnected.
    for (int64_t f = 0; f < 256; ++f)
        m.process({48000.f, 1.f / 48000.f, f});

    // Late-connect all 5 output types on hub track 3 (Pitch, Gate, Drift, EOS, Velocity).
    const int hub3Jacks[5] = {4 * 3 + 0, 4 * 3 + 1, 4 * 3 + 2, 4 * 3 + 3, VelOut + 3};
    for (int jack : hub3Jacks)
        m.outputs[jack].channels = 1;

    // Very first sample must expand all 5 jacks to 4 channels.
    m.process({48000.f, 1.f / 48000.f, 256});
    for (int jack : hub3Jacks)
        CHECK(m.outputs[jack].getChannels() == 4);

    // Must stay 4 over 2048 more samples.
    for (int64_t f = 257; f < 257 + 2048; ++f)
        m.process({48000.f, 1.f / 48000.f, f});
    for (int jack : hub3Jacks)
        CHECK(m.outputs[jack].getChannels() == 4);

    // Unplug and replug all 5 jacks.
    for (int jack : hub3Jacks)
        m.outputs[jack].channels = 0;
    for (int64_t f = 2305; f < 2369; ++f)
        m.process({48000.f, 1.f / 48000.f, f});
    for (int jack : hub3Jacks)
        m.outputs[jack].channels = 1;
    m.process({48000.f, 1.f / 48000.f, 2369});
    for (int jack : hub3Jacks)
        CHECK(m.outputs[jack].getChannels() == 4);

    // Switch Poly to All-on-8 (hub track 7) and late-connect track 7 jacks.
    m.params[Poly].setValue(3);
    const int hub7Jacks[5] = {4 * 7 + 0, 4 * 7 + 1, 4 * 7 + 2, 4 * 7 + 3, VelOut + 7};
    for (int jack : hub7Jacks)
        m.outputs[jack].channels = 1;
    m.process({48000.f, 1.f / 48000.f, 2370});
    for (int jack : hub7Jacks)
        CHECK(m.outputs[jack].getChannels() == 8);
    for (int jack : hub3Jacks)
        CHECK(m.outputs[jack].getChannels() == 1);

    std::printf("Drift A2 (late poly cable plugging across all 5 output types) OK\n");
}

// A4: Drift bounded command queue per refresh & CaptureB ordering.
static void testDriftCommandBudgetAndOrder() {
    Drift m;
    // Queue 5 commands; a single refresh sample must process at most 1 command.
    for (int i = 0; i < 5; ++i)
        m.commands.push(QueuePart | (i << 4));
    m.process({48000.f, 1.f / 48000.f, 0});
    CHECK(m.commands.size() == 4);
    m.process({48000.f, 1.f / 48000.f, 64});
    CHECK(m.commands.size() == 3);
    while (!m.commands.empty())
        m.commands.shift();

    // CaptureB ordering: change Length from 16 to 8 and queue CaptureB before next refresh.
    // CaptureB must see the updated Length = 8 (tiling steps 0..7 onto steps 8..15 in bank B).
    m.params[trackParamId(0, Length)].setValue(16);
    m.process({48000.f, 1.f / 48000.f, 128});
    for (int j = 0; j < 16; ++j)
        m.pattern[0].b[j] = 12345u;

    m.params[trackParamId(0, Length)].setValue(8);
    m.commands.push(CaptureB | (0 << 4));
    m.process({48000.f, 1.f / 48000.f, 192});
    CHECK(m.v[0].line.p[Length] == 8);
    for (int j = 8; j < 16; ++j) {
        CHECK(m.pattern[0].b[j].load() != 12345u);
        CHECK(m.pattern[0].b[j].load() == m.pattern[0].b[j % 8].load());
    }

    std::printf("Drift A4 (bounded command queue & CaptureB order) OK\n");
}

int main() {
    random::init();
    testPlateDeadlockAndUndo();
    testDriftLatePolyPlugging();
    testDriftCommandBudgetAndOrder();
    return 0;
}
