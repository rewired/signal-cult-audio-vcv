#include "../shared/plugin.hpp"
#include "../shared/panel.hpp"
#include <atomic>
#include "line.hpp"
using namespace rack;
using namespace drift;
std::string controlName(int c) {
    if (c > Humanize)
        return spec[c].name;
    std::string full = spec[c].name;
    if (c == CycleChance)
        full += ", probability of skipping a cycle";
    std::string label = panelNames[c];
    return string::uppercase(full) == label ? full : label + " (" + full + ")";
}
enum {
    Run,
    Hold,
    Reset,
    Roll,
    All,
    Bpm,
    Root,
    Scale,
    Weight,
    Selected,
    Solo,
    Target,
    Poly,
    Color,
    Bipolar,
    StopClock,
    Base
};
constexpr int trackParamCount = Count + 8;
int trackParamId(int t, int c) {
    return Base + t * trackParamCount + c;
}
#include "performance.hpp"
struct Voice {
    int fx[ExtraCount]{}, repeatCount = 1, velocity = 0;
    bool odd = false;
    unsigned visits[64]{};
    bool previous = false, earlyBlocked = false, fillPending = false;
    void resetRules() {
        std::fill_n(visits, 64, 0u);
        previous = earlyBlocked = fillPending = false;
        earlyHead = -1;
        earlyAt = 2.f;
    }
    int gateOverride = 0, earlyHead = -1;
    int flamMs = 0;
    bool legato = false, hasPitch = false, onset = false, uneven = false;
    int glideMs = 0;
    float glideFrom = 0, glidePos = 1, edges[9]{};
    float pulsePhase(float phase) const {
        if (!uneven || phase < 0 || phase >= 1)
            return phase * repeatCount;
        int i = 0;
        while (i + 1 < repeatCount && phase >= edges[i + 1])
            ++i;
        return i + (phase - edges[i]) / (edges[i + 1] - edges[i]);
    }
    float graceStart = 0, mainStart = 0;
    unsigned nextNoise = 0;
    float earlyAt = 2.f;
    float vel = 0;
    Line line;
    double phase = 0, edgePhase = 0;
    int lastRate = -1;
    int pending = -1, count = 0, chordWait = 0;
    float pitch = 0, start = 0, current = 0, end = 0, next = 0;
    Line::Event noteEvent{};
    bool tieIn = false, eos = false, started = false;
};
struct View {
    std::atomic<int> why[64]{}, ghost[64]{};
    std::atomic<int> head{-1}, pending{-1}, n{16}, notes[64]{}, live[8]{}, vel[64]{}, hits[64]{}, oct{0},
        humanize{0};
    std::atomic<bool> gate{false}, sleeping{false};
    View() {
        for (auto& x : ghost)
            x = 999;
        for (auto& x : why)
            x = Unheard;
        for (auto& x : notes)
            x = 0;
        for (auto& x : live)
            x = 0;
        for (auto& x : vel)
            x = 0;
        for (auto& x : hits)
            x = 1;
    }
};
struct Drift : Module {
    Voice v[8];
    View view[8];
    dsp::SchmittTrigger clockTrig, rstTrig, rollTrig;
    dsp::BooleanTrigger resetButton, oneButton, allButton;
    double elapsed = 0, period = .5, beat = 0;
    bool external = false, locked = false, waiting = true;
    bool lastFrozen = false, lastFilling = false;
    int lastBpm = -1, lastGroup = 0, lastScaleMask = -1;
    double cachedBpmPeriod = .5;
    bool liveGate[8]{};
    bool hasEarlyTiming[8]{};
    int seedCV = -1, seedTrack = -1;
    std::atomic<bool> frozen{false}, filling{false};
    int angles[4];
    // Parameter values also index tables and fixed-size track buffers.
    int val(int i) {
        const auto* q = paramQuantities[i];
        float x = params[i].getValue();
        return int(std::round(std::isfinite(x) ? std::clamp(x, q->minValue, q->maxValue) : q->defaultValue));
    }
    inline bool flag(int i) {
        return params[i].getValue() >= .5f;
    }
    double bpmPeriod() {
        int bpm = val(Bpm);
        if (bpm != lastBpm) {
            lastBpm = bpm;
            cachedBpmPeriod = 60. / bpm;
        }
        return cachedBpmPeriod;
    }
    std::atomic<unsigned> inputMask{0};
    bool patched(int i) const { return inputMask.load(std::memory_order_relaxed) & (1u << i); }
    void resetPlayback() {
        inner.ready = false;
        chordLatchWait = 0;
        chord.count = 0;
        chordDisplay = 0;
        waiting = true;
        locked = false;
        external = false;
        beat = elapsed = 0;
        period = .5;
        lastGroup = 0;
        lastScaleMask = -1;
        std::fill_n(liveGate, 8, false);
        std::fill_n(hasEarlyTiming, 8, true);
        seedCV = seedTrack = -1;
        clockCount = 0;
        frozen = false;
        clockTrig.reset();
        clockTrig.process(0);
        rstTrig.reset();
        rstTrig.process(0);
        rollTrig.reset();
        rollTrig.process(0);
        resetButton.reset();
        oneButton.reset();
        allButton.reset();
        for (auto& x : v)
            x = Voice{};
        for (auto& track : view)
            for (auto& w : track.why)
                w = Unheard;
    }
#include "operations.inc"
    Drift() {
        config(paramCount, InputCount, VelOut + 8, 0);
        leftExpander.producerMessage = &linkBuffers[0];
        leftExpander.consumerMessage = &linkBuffers[1];
        configureExtras();
        clockTrig.process(0);
        rstTrig.process(0);
        rollTrig.process(0);
        for (auto& a : angles)
            a = random::u32() % 90;
        auto integer = [&](int i, int lo, int hi, int def, std::string name) {
            auto q = configParam(i, lo, hi, def, name);
            q->snapEnabled = true;
            return q;
        };
        configSwitch(Run, 0, 1, 1, "Run", {"Paused", "Playing"});
        configSwitch(Hold, 0, 1, 0, "Freeze", {"Off", "On"});
        configButton(Reset, "Restart");
        configButton(Roll, "New seed at next loop");
        configButton(All, "Reseed all");
        integer(Bpm, 20, 300, 120, "Tempo");
        configSwitch(Root, 0, 11, 0, "Key", {keys, keys + 12});
        configSwitch(Scale, 0, 13, 0, "Scale", {modes, modes + 14});
        integer(Weight, 0, 100, 0, "WT - Chord weight %");
        integer(Selected, 0, 7, 0, "Edit track")->displayOffset = 1;
        integer(Solo, 0, 8, 0, "Solo");
        integer(Target, 0, 8, 1, "CV track (0 = poly)");
        configSwitch(Poly, 0, 3, 3, "Output grouping", {"Mono", "Pairs", "Groups of four", "All on 8"});
        configSwitch(Color, 0, 5, 4, "Accent color",
                     {"Red", "Yellow", "Green", "Blue", "Turquoise", "Purple"})
            ->randomizeEnabled = false;
        configSwitch(Bipolar, 0, 1, 0, "Drift range", {"0 to 10 V", "-5 to 5 V"});
        configSwitch(StopClock, 0, 1, 0, "Clock during freeze", {"Run", "Stop"});
        const char* names[] = {"CLK IN - Clock input (one pulse per beat)", "RST - Reset on next beat",
                               "ALL - Reseed all unlocked tracks", "HOLD - Freeze playback while high",
                               "SEED - Melody seed (0 to 10 V, edited track)"};
        for (int i = 0; i < 5; i++)
            configInput(i, names[i]);
        configOutput(32, "CLK OUT - Clock output (one pulse per beat)");
        for (int t = 0; t < 8; t++) {
            std::string prefix = std::to_string(t + 1) + " / ";
            configInput(5 + t, controlName(t) + " CV");
            for (int c = 0; c < Count; c++) {
                auto s = spec[c];
                auto name = prefix + controlName(c);
                if (c == Direction)
                    configSwitch(trackParamId(t, c), 0, 14, 0, name, {walks, walks + 15});
                else if (c == Rate)
                    configSwitch(trackParamId(t, c), 0, 28, t % 3 == 1 ? 11 : 13, name,
                                 {ratios, ratios + 29});
                else
                    integer(trackParamId(t, c), s.lo, s.hi, c == Seed ? 73 + 107 * t : s.initial, name);
                if (c < 8)
                    integer(trackParamId(t, Count + c), -100, 100, 100, name + " CV depth %");
            }
            const char* out[] = {"V/OCT - Pitch (volts per octave)", "Gate", "Drift",
                                 "EOS - End of sequence"};
            for (int c = 0; c < 4; c++)
                configOutput(t * 4 + c, prefix + out[c]);
        }
    }
    json_t* dataToJson() override {
        auto j = json_object();
        auto a = json_array();
        for (int x : angles)
            json_array_append_new(a, json_integer(x));
        json_object_set_new(j, "angles", a);
        writePerformance(j);
        return j;
    }
    void dataFromJson(json_t* j) override {
        resetPlayback();
        readPerformance(j);
        if (auto a = json_object_get(j, "angles"))
            for (int i = 0; i < 4; i++)
                angles[i] = json_integer_value(json_array_get(a, i));
    }
    static inline float safeVoltage(float v, float lo, float hi) {
        return std::isfinite(v) ? clamp(v, lo, hi) : 0.f;
    }
    void processBypass(const ProcessArgs&) override {
        sendTransport(Transport{});
    }
    void onExpanderChange(const ExpanderChangeEvent& e) override {
        Module::onExpanderChange(e);
        if (e.side == 0) {
            linkBuffers[0] = Transport{};
            linkBuffers[1] = Transport{};
            lastUpstreamFrame = 0;
        }
    }
    void onReset(const ResetEvent& e) override {
        Module::onReset(e);
        resetPerformance();
        resetPlayback();
    }
    void readControls(int t) { readControls(t, val(Target)); }
    void readControls(int t, int target) {
        auto& l = v[t].line;
        for (int c = 0; c < Count; c++) {
            int x = val(trackParamId(t, c));
            if (c < 8) {
                auto& in = inputs[5 + c];
                if (in.isConnected() && (!target || target == t + 1)) {
                    float volts = target ? in.getVoltage() : in.getPolyVoltage(t);
                    x += int(std::round(safeVoltage(volts, -10.f, 10.f) * val(trackParamId(t, Count + c)) *
                                        (spec[c].hi - spec[c].lo) / 1000));
                }
                x = std::clamp(x, spec[c].lo, spec[c].hi);
                view[t].live[c].store(x, std::memory_order_relaxed);
            }
            l.p[c] = x;
        }
        if (!target || target == t + 1) {
            auto cv = [&](int i) {
                return safeVoltage(target ? inputs[i].getVoltage() : inputs[i].getPolyVoltage(t), -10.f, 10.f);
            };
            l.p[Octave] = std::clamp(l.p[Octave] + int(std::round(cv(OctaveIn) * .6f)), -3, 3);
            l.p[Humanize] = std::clamp(l.p[Humanize] + int(std::round(cv(HumanizeIn) * 10)), 0, 100);
        }
        if (takes[t].playing) {
            l.p[Length] = 32;
            l.p[Rate] = 20;
            l.p[Direction] = 0;
        }
        view[t].oct.store(l.p[Octave], std::memory_order_relaxed);
        view[t].humanize.store(l.p[Humanize], std::memory_order_relaxed);
        for (int c = 0; c < ExtraCount; c++)
            v[t].fx[c] = val(extra(t, c));
        if (pattern[t].knownSeed < 0)
            pattern[t].knownSeed = l.p[Seed];
        bool early = false;
        const int len = l.p[Length];
        for (int j = 0; j < len; j++) {
            int shift = (playedCell(t, j) >> 27) & 15;
            if (shift > 8) {
                early = true;
                break;
            }
        }
        hasEarlyTiming[t] = early;
    }
    const Line& source(int t) {
        int seen = 0, start = t;
        while (v[t].line.p[Follow]) {
            if (seen & (1 << t))
                return v[start].line;
            seen |= 1 << t;
            t = v[t].line.p[Follow] - 1;
        }
        return v[t].line;
    }
    void process(const ProcessArgs& a) override {
        auto& upstream = *static_cast<Transport*>(leftExpander.consumerMessage);
        bool sync = linked() && upstream.valid;
        bool freshUpstream = sync && (upstream.frame != lastUpstreamFrame);
        if (sync)
            lastUpstreamFrame = upstream.frame;
        else
            lastUpstreamFrame = 0;
        bool ext = sync || inputs[0].isConnected(), run = sync ? upstream.run : flag(Run);
        bool freeze = flag(Hold) || inputs[3].getVoltage() >= 1;
        if (sync)
            freeze = upstream.freeze;
        if (freeze != lastFrozen) {
            lastFrozen = freeze;
            frozen.store(freeze, std::memory_order_relaxed);
        }
        bool fill = flag(FillButton) || (!flag(RecordExternal) && inputs[FillIn].getVoltage() >= 1.f);
        if (ext != external) {
            locked = false;
            external = ext;
            elapsed = 0;
            beat = 0;
            waiting = true;
        }
        bool pulse = sync ? (freshUpstream && upstream.pulse) : clockTrig.process(inputs[0].getVoltage(), .1f, 1.f);
        if (ext) {
            elapsed += a.sampleTime;
            if (pulse) {
                if (locked)
                    period = std::max(elapsed, double(a.sampleTime));
                locked = true;
                elapsed = 0;
            }
        } else
            period = bpmPeriod();
        if (sync) {
            period = upstream.period;
            if (freshUpstream && upstream.restart) {
                waiting = true;
                if (!run)
                    beat = 0;
            }
        }
        if (rstTrig.process(inputs[1].getVoltage(), .1f, 1.f) | resetButton.process(val(Reset))) {
            waiting = true;
            if (!run)
                beat = 0;
        }
        bool all = rollTrig.process(inputs[2].getVoltage(), .1f, 1.f) | allButton.process(val(All));
        int sel = val(Selected);
        if (oneButton.process(val(Roll)) || all)
            for (int t = 0; t < 8; t++)
                if (all ? !val(extra(t, Protect)) : t == sel)
                    v[t].pending = (val(trackParamId(t, Seed)) + 1 + random::u32() % 999999) % 1000000;
        if (inputs[4].isConnected()) {
            int s = std::round(safeVoltage(inputs[4].getVoltage(), 0.f, 10.f) * (val(WideSeed) ? 99999.9f : 99.9f));
            if (s != seedCV || seedTrack != sel) {
                seedCV = s;
                seedTrack = sel;
                v[sel].pending = s;
            }
        } else
            seedCV = -1;
        bool clk = run && !(freeze && val(StopClock));
        bool tick = ext ? pulse : beat >= 1. - 1e-10 || (!beat && waiting);
        if (clk && tick)
            beat = ext ? 0 : std::max(0., beat - 1.);
        bool restart = run && !freeze && waiting && tick;
        if (restart) {
            for (auto& track : view)
                for (auto& w : track.why)
                    w = Unheard;
            resetHistory();
            waiting = false;
            clockCount = 0;
            rewindForm();
        }
        if (formPos >= 0 && !val(FormOn))
            rewindForm();
        const int timing = val(ChordTiming);
        const bool chordEdge = run && !freeze && tick && (timing == 1 || (timing == 2 && clockCount == 0));
        bool launched = false;
        int launchedSlot = -1;
        if (val(MacroInput) == 4 && inputs[WeightIn].isConnected()) {
            int slot = std::min(7, macroLevel() * 8 / 100);
            if (slot != lastCVScene) {
                lastCVScene = slot;
                requested = slot;
            }
        } else
            lastCVScene = -1;
        if (run && !freeze && tick) {
            int slot = -1;
            if (clockCount == 0 && val(FormOn))
                slot = advanceForm();
            if (requested >= 0 && (!val(Quant) || clockCount == 0)) {
                int manual = requested.exchange(-1);
                if (manual >= 0)
                    slot = manual;
            }
            if (freshUpstream && upstream.slot >= 0)
                slot = upstream.slot;
            if (slot >= 0) {
                launch(slot);
                launched = true;
                launchedSlot = slot;
            }
            if (finished) {
                run = clk = restart = false;
                finished = false;
            }
            clockCount = (clockCount + 1) % 4;
        }
        sendTransport({true, run, freeze, run && !freeze && tick, restart, launchedSlot, period, uint64_t(a.frame) + 1});
        int transition = lastPartBar() ? val(TransitionAt + formPos.load(std::memory_order_relaxed)) : 0;
        bool fillNow = fill || transition == 1;
        if (fillNow != lastFilling) {
            lastFilling = fillNow;
            filling.store(fillNow, std::memory_order_relaxed);
        }
        bool motion = run && !freeze && (!waiting || v[0].started) && (!ext || (locked && elapsed < period));
        double delta = ext ? a.sampleTime / period : 1. / (a.sampleRate * period);
        outputs[32].setVoltage(clk && (ext ? locked && elapsed < period * .5 : beat < .5) ? 10 : 0);
        if (launched && !ext) {
            period = bpmPeriod();
            delta = 1. / (a.sampleRate * period);
        }
        if (clk && !ext)
            beat += delta;
        if (motion || restart)
            stepHistory(tick, ext);
        if (nextScan < 8) {
            scoreBars(nextScan);
            ++nextScan;
        }
        bool barEdge = motion && tick && clockCount == 1;
        if (barEdge)
            switchTakes();
        bool refresh =
            barEdge || (a.frame % 64) == 0 || restart || launched || (ext && pulse) || (tick && flag(FormOn));
        if (refresh) {
            unsigned mask = 0;
            for (int i = 0; i < InputCount; i++)
                if (inputs[i].isConnected())
                    mask |= 1u << i;
            inputMask.store(mask, std::memory_order_relaxed);
            while (!commands.empty())
                perform(commands.shift());
            readMap();
            int target = val(Target);
            for (int t = 0; t < 8; t++)
                readControls(t, target);
        }
        // Snapshot the shared harmony on the transport grid, even when no track
        // plays that beat. A disconnected port always returns control to FORM.
        const bool connected = inputs[ChordIn].isConnected();
        const bool smooth = connected && val(VoiceLeading);
        if (!smooth || restart)
            inner.ready = false;
        bool updateVoices = false;
        if (!connected || !timing) {
            chordLatchWait = 0;
            if (connected ? refresh : chord.count != 0)
                readChord();
        } else if (chordEdge) {
            chordLatchWait = int(std::min(.001 * a.sampleRate, .1 / delta));
            if (!chordLatchWait) {
                readChord();
                updateVoices = true;
            }
        } else if (motion && chordLatchWait && !--chordLatchWait) {
            readChord();
            updateVoices = true;
        }
        bool due[8]{};
        for (int t = 0; t < 8; t++) {
            auto& x = v[t];
            auto& l = x.line;
            if (restart) {
                l.lastSeed = -1;
                x.phase = 0;
                x.started = false;
                x.count = 0;
                x.noteEvent = {};
                x.odd = false;
            }
            // Use measured time only between pulses. At each edge recompute the
            // fractional position so prediction errors cannot accumulate across beats.
            bool stepNow = !x.started || x.phase >= 1. - 1e-10;
            if (ext && pulse && run && !freeze) {
                double rate = rates[l.p[Rate]];
                double pos = (!x.started || x.lastRate != l.p[Rate]) ? 0 : x.edgePhase + rate;
                x.edgePhase = pos - std::floor(pos + 1e-10);
                if (x.edgePhase < 1e-10)
                    x.edgePhase = 0;
                stepNow = x.edgePhase == 0 || (x.phase >= 1 && x.edgePhase < .99999) ||
                          (rate < 1 && x.edgePhase < rate - 1e-10 && x.phase > x.edgePhase + .5);
                x.phase = x.edgePhase;
                x.lastRate = l.p[Rate];
            }
            if ((motion || restart) && stepNow) {
                due[t] = true;
                if (x.phase >= 1. - 1e-10)
                    x.phase = std::max(0., x.phase - std::floor(x.phase + 1e-10));
                if (!x.started) {
                    x.hasPitch = false;
                    x.resetRules();
                    x.nextNoise = l.freeWalk() ? random::u32() : 0;
                }
                x.odd = x.started ? !x.odd : false;
                x.started = true;
                if (x.pending >= 0 && (!l.index || l.freeWalk())) {
                    params[trackParamId(t, Seed)].setValue(x.pending);
                    l.p[Seed] = x.pending;
                    x.pending = -1;
                }
                pattern[t].remember(l.p[Seed]);
                l.advance(l.freeWalk() ? x.nextNoise : 0);
                if (x.earlyHead != l.head) {
                    x.earlyHead = -1;
                    x.earlyBlocked = false;
                }
                x.earlyAt = 2.f;
                x.eos = ++x.count >= l.p[Length];
                if (x.eos)
                    x.count = 0;
                x.start = x.current;
                x.end = (mix(l.p[Seed] * 101 + l.head + 17) % 10001) * .001f;
            }
        }
        // External sequencers see the same clock through a cable. Allow up to 1 ms
        // for their pitch to settle, then latch it once, before raising the gate.
        bool sampled = false;
        for (int t = 0; t < 8; t++) {
            auto& x = v[t];
            if (due[t]) {
                x.chordWait = 0;
                if (x.earlyHead < 0 && connected && (!timing || chordLatchWait) &&
                    (val(RoleAt + t) || val(Landing + t) || val(Ensemble + t) || val(Memory + t) ||
                     val(Dialogue + t) || val(Colour + t)) &&
                    !Cell::unpack(playedCell(t, x.line.head)).pitch) {
                    x.chordWait = int(std::min(.001 * a.sampleRate, .1 / (delta * rates[x.line.p[Rate]])));
                    if (timing) {
                        // An extremely fast line can have a shorter settling window.
                        chordLatchWait = std::min(chordLatchWait, x.chordWait);
                        x.chordWait = chordLatchWait;
                        if (!chordLatchWait) {
                            readChord();
                            updateVoices = true;
                        }
                    }
                    if (x.chordWait)
                        due[t] = false;
                }
            } else if (motion && x.chordWait && !--x.chordWait)
                due[t] = true;
            // In Note mode, ignore changes between inner-voice steps. A display
            // refresh or an unrelated bass step must never advance the voicing.
            if (smooth && !timing && due[t] && val(RoleAt + t) >= 3 &&
                !Cell::unpack(playedCell(t, x.line.head)).pitch)
                updateVoices = true;
            if (!timing && due[t] && !sampled && connected) {
                readChord();
                sampled = true;
            }
        }
        if (smooth && updateVoices)
            inner.follow(chord);

        const bool previewAll = restart || launched || a.frame == 0;
        const int previewTrack = ((a.frame & 127) == 0) ? int((a.frame >> 7) & 7) : -1;
        bool anyStepOrPreview = previewAll || previewTrack >= 0;
        for (int t = 0; !anyStepOrPreview && t < 8; t++)
            anyStepOrPreview |= due[t];
        if (anyStepOrPreview) {
            for (int t = 0; t < 8; t++) {
                priorGate[t] = !restart && liveGate[t];
                priorNote[t] = v[t].noteEvent.semi;
            }
        }
        int group = 1 << val(Poly);
        const int groupMask = group - 1;
        if (group != lastGroup) {
            lastGroup = group;
            for (int t = 0; t < 8; t++) {
                bool hub = ((t + 1) & groupMask) == 0;
                int chCount = hub ? group : 1;
                for (int c = 0; c < 5; c++) {
                    int jack = c == 4 ? VelOut + t : 4 * t + c;
                    outputs[jack].setChannels(chCount);
                }
            }
        }
        int solo = val(Solo);
        float driftOffset = flag(Bipolar) ? 5.f : 0.f;
        for (int t = 0; t < 8; t++) {
            auto& x = v[t];
            auto& l = x.line;
            auto& ui = view[t];
            bool audible = transition != 2 && !l.p[Mute] && (!solo || solo == t + 1);
            auto muteReason = [&]() {
                return transition == 2 ? TransitionRest : l.p[Mute] ? MutedTrack : OtherSolo;
            };
            auto startEvent = [&](Sound s, float shift) {
                x.tieIn = x.noteEvent.hit && x.noteEvent.tied;
                x.noteEvent = s.event;
                x.repeatCount = s.repeats;
                x.velocity = s.velocity;
                x.gateOverride = s.gate;
                x.legato = s.art.legato;
                if (x.legato)
                    x.noteEvent.tied = true;
                x.uneven = x.repeatCount > 1 && s.art.spacing;
                if (x.uneven)
                    for (int i = 0; i <= x.repeatCount; i++)
                        x.edges[i] = s.art.boundary(i, x.repeatCount);
                x.glideMs = glideTimes[s.art.glide];
                x.onset = true;
                x.flamMs = s.flamMs;
                x.mainStart = 0;
                x.noteEvent.delay = shift;
                x.next = clamp(x.noteEvent.semi * l.p[Gain] / 1200.f + l.p[Offset] * .1f, -10.f, 10.f);
            };
            const bool doPreview = previewAll || previewTrack == t;
            if (due[t] || refresh || doPreview) {
                const auto& src = source(t);
                if (due[t]) {
                    if (x.earlyHead < 0 || x.earlyBlocked) {
                        auto s = sound(t, l.head, src);
                        startEvent(s, std::max(0.f, s.timing));
                        x.fillPending = x.noteEvent.delay > 0 && playedRule(t, l.head) == OnFill;
                        x.noteEvent.hit &= !l.sleeping && !x.earlyBlocked && (x.fillPending || allows(t, l));
                        if (!x.earlyBlocked)
                            ui.why[l.head].store(!audible           ? int(muteReason())
                                                 : l.sleeping       ? int(SkippedCycle)
                                                 : !s.event.hit     ? s.why
                                                 : !x.noteEvent.hit ? RuleMiss + playedRule(t, l.head)
                                                                    : int(WaitingAttack),
                                                 std::memory_order_relaxed);
                    }
                    ++x.visits[l.head];
                    x.previous = x.earlyHead >= 0 && x.noteEvent.hit && audible;
                    x.earlyHead = -1;
                    x.earlyBlocked = false;
                    // Reserve one direction draw so preview and actual playback agree.
                    x.nextNoise = l.freeWalk() ? random::u32() : 0;
                    const bool checkGroove = grooveFrom(t) >= 0 && flag(GrooveTime + t);
                    if (hasEarlyTiming[t] || checkGroove) {
                        Line next = l;
                        next.advance(x.nextNoise);
                        float shift = Cell::unpack(playedCell(t, next.head)).timing * .03f;
                        if (checkGroove)
                            shift = sound(t, next.head, &src == &l ? next : src, true, &next).timing;
                        if (shift < 0)
                            x.earlyAt = 1.f + shift;
                    }
                }
                if (doPreview) {
                    for (int j = 0; j < l.p[Length]; j++) {
                        auto s = sound(t, j, src, true, nullptr, true);
                        ui.notes[j].store(s.event.hit ? s.event.semi : 999, std::memory_order_relaxed);
                        ui.ghost[j].store((s.why == SpaceRest || s.why == LandingRest || s.why == BreathRest ||
                                           s.why == ReplyRest)
                                              ? s.event.semi
                                              : 999,
                                          std::memory_order_relaxed);
                        ui.vel[j].store(s.velocity, std::memory_order_relaxed);
                        ui.hits[j].store(s.repeats, std::memory_order_relaxed);
                    }
                    ui.n.store(l.p[Length], std::memory_order_relaxed);
                    ui.head.store(l.head, std::memory_order_relaxed);
                    ui.sleeping.store(l.sleeping, std::memory_order_relaxed);
                }
                if (due[t])
                    ui.head.store(l.head, std::memory_order_relaxed);
                if (ui.pending.load(std::memory_order_relaxed) != x.pending)
                    ui.pending.store(x.pending, std::memory_order_relaxed);
            }
            float f = std::min(1., x.phase);
            bool retrigger = false;
            if (motion && f >= x.earlyAt) {
                x.earlyAt = 2.f;
                Line next = l;
                next.advance(x.nextNoise);
                const auto& src = source(t);
                auto s = sound(t, next.head, &src == &l ? next : src, true, &next);
                // Evaluate at the intended attack, even if a fill gate changes before
                // the grid boundary. A skipped early hit must not cut the preceding gate.
                if (s.timing < 0 && s.event.hit && !next.sleeping && !allows(t, next)) {
                    ui.why[next.head] = RuleMiss + playedRule(t, next.head);
                    x.earlyHead = next.head;
                    x.earlyBlocked = true;
                } else if (s.timing < 0 && s.event.hit && !next.sleeping) {
                    retrigger = ui.gate.load() && !x.noteEvent.tied;
                    x.earlyHead = next.head;
                    x.fillPending = false;
                    startEvent(s, s.timing);
                }
            }
            float notePhase = f - (x.earlyHead >= 0 && !x.earlyBlocked ? 1.f : 0.f);
            if (motion) {
                x.current = x.start + (x.end - x.start) * f * f * (3 - 2 * f);
                if (!x.chordWait && notePhase >= x.noteEvent.delay) {
                    if (x.fillPending) {
                        if (x.noteEvent.hit && !filling.load())
                            ui.why[l.head] = RuleMiss + OnFill;
                        x.noteEvent.hit &= filling.load();
                        x.fillPending = false;
                    }
                    // Sample FILL once at the attack, including shifted and delayed notes.
                    if (x.onset && x.noteEvent.hit && filling.load()) {
                        int style = val(FillStyle + t);
                        if (style == 4) {
                            ui.why[x.earlyHead >= 0 ? x.earlyHead : l.head] = BreakFill;
                            x.noteEvent.hit = false;
                        }
                        if (style > 0 && style < 4) {
                            x.noteEvent.tied = x.legato = false;
                            if (style == 3)
                                x.flamMs = 30;
                            else {
                                x.repeatCount = style == 1 ? 2 : 4;
                                x.uneven = style == 2;
                                x.flamMs = 0;
                                x.gateOverride = 40;
                                if (x.uneven) {
                                    Articulation rush;
                                    rush.spacing = 1;
                                    for (int i = 0; i <= x.repeatCount; i++)
                                        x.edges[i] = rush.boundary(i, x.repeatCount);
                                }
                            }
                        }
                    }
                    if (x.onset && x.noteEvent.hit)
                        ui.why[x.earlyHead >= 0 ? x.earlyHead : l.head] = audible ? Played : muteReason();
                    if (audible && x.noteEvent.hit) {
                        if (x.onset) {
                            x.onset = false;
                            x.glideFrom = x.pitch;
                            x.glidePos = x.hasPitch && x.glideMs ? 0.f : 1.f;
                            x.hasPitch = true;
                        }
                        x.pitch =
                            x.glidePos >= 1 ? x.next : x.glideFrom + (x.next - x.glideFrom) * x.glidePos;
                        if (x.glidePos < 1)
                            x.glidePos = std::min(1.f, x.glidePos + 1000.f * a.sampleTime / x.glideMs);
                        x.vel = x.velocity * .1f;
                        if (x.earlyHead < 0 || x.earlyBlocked)
                            x.previous = true;
                    }
                }
            }
            float local = x.pulsePhase((notePhase - x.noteEvent.delay) /
                                       std::max(.01f, 1.f - std::max(0.f, x.noteEvent.delay)));
            // Split only the first ratchet. Measure from the actual attack, including
            // any CHRD settling delay. Leave room for a distinct low and main gate.
            bool grace = false;
            if (x.flamMs && motion && !x.chordWait && audible && x.noteEvent.hit && local >= 0 && local < 1) {
                if (!x.mainStart) {
                    float increment = delta * rates[l.p[Rate]] *
                                      (x.uneven ? 1.f / x.edges[1] : x.repeatCount) /
                                      std::max(.01f, 1.f - std::max(0.f, x.noteEvent.delay));
                    float gap = std::min((1 - local) * .4f, increment * a.sampleRate * x.flamMs * .001f);
                    if (gap < 5 * increment)
                        x.flamMs = 0;
                    else {
                        x.graceStart = local;
                        x.mainStart = local + gap;
                        retrigger |= ui.gate.load();
                    }
                }
                if (local < x.mainStart) {
                    grace = true;
                    x.vel *= .4f;
                } else if (x.mainStart)
                    local = (local - x.mainStart) / (1 - x.mainStart);
            }
            float part = local - std::floor(local);
            bool high =
                local < 0 ? x.tieIn
                          : ((x.noteEvent.tied && (!x.legato || local >= x.repeatCount - 1)) ||
                             (local < x.repeatCount &&
                              part < std::min(.999f, (x.gateOverride ? x.gateOverride : l.p[Gate]) * .01f)));
            if (grace)
                high = local - x.graceStart < (x.mainStart - x.graceStart) * .45f;
            bool gate = !retrigger && run && audible &&
                        (freeze || (x.chordWait ? (x.noteEvent.hit && x.noteEvent.tied)
                                                : (x.noteEvent.hit && x.started && high)));
            if (ext && (!locked || elapsed >= period) && !freeze)
                gate = false;
            if (motion)
                recordHit(t, gate, x.pitch, x.vel);
            if (liveGate[t] != gate) {
                liveGate[t] = gate;
                ui.gate.store(gate, std::memory_order_relaxed);
            }
            float data[] = {x.pitch, gate ? float(l.p[drift::Level]) : 0.f, x.current - driftOffset,
                            run && !freeze && x.eos && f < .5f ? 10.f : 0.f, x.vel};
            const bool hub = ((t + 1) & groupMask) == 0;
            const int hubTrack = t | groupMask;
            const int ch = t & groupMask;
            for (int c = 0; c < 5; c++) {
                const int jackT = c == 4 ? VelOut + t : 4 * t + c;
                const int jackHub = c == 4 ? VelOut + hubTrack : 4 * hubTrack + c;
                if (!hub)
                    outputs[jackT].setVoltage(data[c]);
                outputs[jackHub].setVoltage(data[c], ch);
            }
            if (motion) {
                double advance = delta * rates[l.p[Rate]];
                if (ext && elapsed + a.sampleTime >= period - 1e-10)
                    x.phase = std::min(.999999, x.phase + advance);
                else
                    x.phase += advance;
            }
        }
    }
};
#include "panel.hpp"
void registerDrift(Plugin* p) {
    p->addModel(createModel<Drift, DriftWidget>("Drift"));
}
