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
        constexpr double ratios[]{1.25, 0.8, 0.8, 1.25};
        constexpr double pi = std::numbers::pi;
        loopGain_ = 1;
        for (int i = 0; i < 4; ++i) {
            const double g = std::tan(pi * std::min(hz * ratios[i] / sampleRate, 0.43));
            gains_[i] = g / (1 + g);
            loopGain_ *= gains_[i];
        }
        coupling_ = 1 - std::exp(-2 * pi * 70 / sampleRate);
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
    double loopGain_ = 0, coupling_ = 0, outputLow_ = 0;
};

} // namespace oxo::s2
