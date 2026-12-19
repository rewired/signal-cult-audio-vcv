#include <engine/Engine.hpp>
#include <context.hpp>
#include <random.hpp>
#undef PRIVATE
#include "../../src/filtercult/plugin.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

static void checkCondition(bool passed, const char* expr, const char* path, int line) {
    if (passed)
        return;
    std::fprintf(stderr, "%s:%d: filtercult verification failed: %s\n", path, line, expr);
    std::exit(EXIT_FAILURE);
}

#define CHECK(expr) checkCondition(bool(expr), #expr, __FILE__, __LINE__)

// Verify cult::fastTanh accuracy, monotonicity, symmetry, and bounds.
static void testFastTanh() {
    CHECK(cult::fastTanh(0.0) == 0.0);
    double prev = -2.0;
    double maxErr = 0.0;
    for (int i = -600; i <= 600; ++i) {
        const double x = i * 0.01;
        const double approx = cult::fastTanh(x);
        const double ref = std::tanh(x);
        const double err = std::fabs(approx - ref);
        if (err > maxErr)
            maxErr = err;
        CHECK(std::isfinite(approx));
        CHECK(approx >= -1.0 && approx <= 1.0);
        CHECK(approx >= prev - 1e-9);
        CHECK(std::fabs(approx + cult::fastTanh(-x)) < 1e-12);
        prev = approx;
    }
    CHECK(maxErr < 1e-4);
    std::printf("FilterCult fastTanh OK (max abs err = %.7f)\n", maxErr);
}

// Verify mono-to-stereo cable connect transition across all 71 models without NaN/Inf/explosion.
static void testMonoToStereoTransition() {
    constexpr float sr = 48000.f;
    constexpr float dt = 1.f / sr;
    int64_t frame = 0;
    for (int model = 0; model < cult::ModeCount; ++model) {
        FilterCult fc;
        fc.params[TYPE].setValue(float(model));
        fc.params[CUT].setValue(0.55f);
        fc.params[RES].setValue(0.65f);
        fc.params[DRIVE].setValue(0.35f);
        fc.params[MIX].setValue(1.f);
        cult::Channel leftRef, rightRef;
        float values[cult::COUNT];
        for (int i=0; i<cult::COUNT; ++i) values[i]=fc.params[i].getValue();
        const auto setting=FilterCult::setting(values,true,fc.tuning);
        auto reference = [&](cult::Channel& channel, float input) {
            const double wet=5.*channel.tick(input*.2,setting);
            CHECK(channel.mode == model); // non-finite DSP resets the channel
            CHECK(std::isfinite(wet) && std::abs(wet)<12.);
            return float(wet);
        };
        fc.inputs[LEFT].channels = 1;
        fc.inputs[RIGHT].channels = 0;
        fc.outputs[0].channels = 1;
        fc.outputs[1].channels = 1;

        // 512 samples mono (RIGHT disconnected) -> L and R must match bit-identically.
        for (int s = 0; s < 512; ++s) {
            const float x = 3.f * std::sin(2.f * 3.14159265f * 220.f * s * dt);
            fc.inputs[LEFT].setVoltage(x, 0);
            fc.process({sr, dt, frame++});
            const float l = fc.outputs[0].getVoltage(0);
            const float r = fc.outputs[1].getVoltage(0);
            CHECK(std::isfinite(l) && std::isfinite(r));
            CHECK(l == r);
            CHECK(std::fabs(l-reference(leftRef,x)) < 1e-5f);
        }

        // Connect RIGHT mid-stream with orthogonal frequency and verify clean finite transition.
        fc.inputs[RIGHT].channels = 1;
        double rightEnergy=0., difference=0.;
        for (int s = 0; s < 4096; ++s) {
            const float xl = 3.f * std::sin(2.f * 3.14159265f * 220.f * s * dt);
            const float xr = 3.f * std::sin(2.f * 3.14159265f * 587.f * s * dt);
            fc.inputs[LEFT].setVoltage(xl, 0);
            fc.inputs[RIGHT].setVoltage(xr, 0);
            fc.process({sr, dt, frame++});
            const float l = fc.outputs[0].getVoltage(0);
            const float r = fc.outputs[1].getVoltage(0);
            CHECK(std::isfinite(l) && std::isfinite(r));
            CHECK(std::fabs(l-reference(leftRef,xl)) < 1e-5f);
            CHECK(std::fabs(r-reference(rightRef,xr)) < 1e-5f);
            rightEnergy += r*r;
            difference += (l-r)*(l-r);
        }
        CHECK(rightEnergy>1e-8 && difference>1e-8);
    }
    std::printf("FilterCult mono->stereo transition across all %d models OK\n", cult::ModeCount);
}

// Verify SpectralFreeze polyphonic transient capture & rapid model switching stability.
static void testPolyFreezeAndModelSwitching() {
    constexpr float sr = 48000.f;
    constexpr float dt = 1.f / sr;
    FilterCult fc;
    fc.inputs[LEFT].channels = 4;
    fc.outputs[0].channels = 4;
    fc.outputs[1].channels = 4;
    fc.params[TYPE].setValue(float(cult::Freeze));
    fc.params[CUT].setValue(0.6f);
    fc.params[RES].setValue(0.8f);
    fc.params[SHAPE].setValue(0.0f);

    int64_t frame = 0;
    double frozenEnergy[4]{};
    for (int s = 0; s < 4096; ++s) {
        const float env = s < 1536 ? 1.f : 0.f;
        for (int ch = 0; ch < 4; ++ch) {
            const float freq = 220.f * (1.f + 0.25f * ch);
            fc.inputs[LEFT].setVoltage(env * 4.f * std::sin(2.f * 3.14159265f * freq * s * dt), ch);
        }
        if (s == 1024)
            fc.params[SHAPE].setValue(1.0f); // engage freeze
        fc.process({sr, dt, frame++});
        for (int ch = 0; ch < 4; ++ch) {
            const float out = fc.outputs[0].getVoltage(ch);
            CHECK(std::isfinite(out) && std::fabs(out) < 50.f);
            if (s >= 2560)
                frozenEnergy[ch] += out * out;
        }
    }
    for (int ch = 0; ch < 4; ++ch)
        CHECK(frozenEnergy[ch] > 1.0); // all 4 voices sustained frozen spectrum

    // Rapid model switching at high resonance across 44.1 / 48 / 96 kHz.
    for (float rate : {44100.f, 48000.f, 96000.f}) {
        fc.params[RES].setValue(0.95f);
        fc.params[DRIVE].setValue(0.7f);
        for (int m = 0; m < cult::ModeCount; ++m) {
            fc.params[TYPE].setValue(float(m));
            for (int s = 0; s < 32; ++s) {
                const float x = (s == 0 ? 5.f : 0.5f * std::sin(0.1f * s));
                for (int ch = 0; ch < 4; ++ch)
                    fc.inputs[LEFT].setVoltage(x, ch);
                fc.process({rate, 1.f / rate, frame++});
                for (int ch = 0; ch < 4; ++ch) {
                    const float out = fc.outputs[0].getVoltage(ch);
                    CHECK(std::isfinite(out) && std::fabs(out) < 50.f);
                }
            }
        }
    }
    std::printf("FilterCult poly freeze & rapid model switching (44.1/48/96 kHz) OK\n");
}

int main() {
    rack::random::init();
    testFastTanh();
    testMonoToStereoTransition();
    testPolyFreezeAndModelSwitching();
    return 0;
}
