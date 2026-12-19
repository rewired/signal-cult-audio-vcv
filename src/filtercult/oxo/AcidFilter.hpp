#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace oxo::s2 {

// Four unequal poles with zero-delay feedback. The slower inner stages
// spread the poles, and AC coupling gives the resonant sweep its bass loss.
class AcidFilter {
public:
    void Reset() {
        poles_ = {};
        outputLow_ = 0;
    }

    void SetCutoff(double hz, double sampleRate) {
        constexpr double pi = std::numbers::pi;
        const double gHi = std::tan(pi * std::min(hz * 1.25 / sampleRate, 0.43));
        const double gLo = std::tan(pi * std::min(hz * 0.8 / sampleRate, 0.43));
        const double aHi = gHi / (1 + gHi);
        const double aLo = gLo / (1 + gLo);
        gains_ = {aHi, aLo, aLo, aHi};
        loopGain_ = (aHi * aLo) * (aHi * aLo);
        if (sampleRate != lastSampleRate_) {
            lastSampleRate_ = sampleRate;
            coupling_ = 1 - std::exp(-2 * pi * 70 / sampleRate);
        }
    }

    double Process(double input, double resonance, int drive) {
        // The open-loop cascade is y = loopGain_ * input + history.
        // Its critical feedback gain is about 4.2 for the two pole rates.
        const double feedback = 4.15 * resonance * resonance;
        double history = 0;
        for (int i = 0; i < 4; ++i)
            history = gains_[i] * history + (1 - gains_[i]) * poles_[i];
        const double u = input * (1 + drive / 22.0);
        const double shaped = u / (1 + 0.38 * std::abs(u));
        double out = (shaped - feedback * history) / (1 + feedback * loopGain_);
        for (int i = 0; i < 4; ++i) {
            const double delta = gains_[i] * (out - poles_[i]);
            out = poles_[i] + delta;
            poles_[i] = out + delta;
        }
        outputLow_ += coupling_ * (out - outputLow_);
        return 1.25 * (out - outputLow_);
    }

private:
    std::array<double, 4> poles_{}, gains_{};
    double loopGain_ = 0, coupling_ = 0, outputLow_ = 0, lastSampleRate_ = 0;
};

} // namespace oxo::s2
