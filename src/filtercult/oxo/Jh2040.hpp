#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace oxo::s2 {

// Reduced model of Haible's 1998 four-pole VCF. Ideal mirrors and followers
// leave four capacitor states and the two AC couplings of the resonance pair.
class Jh2040 {
public:
    void Reset() {
        pole_ = {};
        outputHistory_ = {};
        inputLow_ = outputLow_ = previousInput_ = 0;
        write_ = 0;
    }

    void SetCutoff(double hz, double sampleRate) {
        const double dt = 1 / (kOversample * sampleRate);
        step_ = std::tan(std::numbers::pi * hz * dt);
        if (sampleRate != lastSampleRate_) {
            lastSampleRate_ = sampleRate;
            inputCoupling_ = dt / (2 * 0.51 + dt);    // (50 k + 1 k) * 10 uF
            outputCoupling_ = dt / (2 * 0.21 + dt);   // (20 k + 1 k) * 10 uF
        }
    }

    double Process(double input, double resonance) {
        const double loopGain = 4.8 * std::clamp(resonance, 0.0, 1.0);
        for (int i = 1; i <= kOversample; ++i) {
            const double x = std::lerp(previousInput_, input, (i - 0.5) / kOversample);
            outputHistory_[write_] = Tick(x, loopGain);
            write_ = (write_ + 1) & 15;
        }
        previousInput_ = input;

        // Symmetric 15-tap lowpass at the internal rate, before decimation.
        static constexpr double taps[] = {
            -0.00308947566521504, -0.00658113194643147, -0.00952982563794451, 0.00439041232028533,
             0.0528224778826479, 0.132098264403736, 0.209187742567483, 0.241403072150878
        };
        double sum = taps[7] * outputHistory_[(write_ - 8) & 15];
        for (int i = 0; i < 7; ++i)
            sum += taps[i] * (outputHistory_[(write_ - 1 - i) & 15] + outputHistory_[(write_ - 15 + i) & 15]);
        return sum;
    }

private:
    static constexpr int kOversample = 4;
    // One engine unit is 2.5 V. The OTA sees the 10 k / 10 k / 200 ohm
    // summing node. The resonance pair sees the 20 k / 1 k output divider.
    static constexpr double kThermal = 0.02585;
    static constexpr double kOtaScale = 2.5 / (52 * 2 * kThermal);
    static constexpr double kResScale = 2.5 / (21 * 2 * kThermal);
    static constexpr double kResInputRatio = 21.0 / 51;

    static double Pair(double x) {
        // Odd Padé approximation of tanh over the useful differential range.
        // Clamp at 4.96 so Pair(x) stays strictly <= 1.0 and 1 - Pair(x)^2 >= 0.
        x = std::isfinite(x) ? std::clamp(x, -4.96, 4.96) : 0.0;
        const double x2 = x * x;
        return x * (135135 + x2 * (17325 + x2 * (378 + x2))) /
            (135135 + x2 * (62370 + x2 * (3150 + x2 * 28)));
    }

    double Tick(double input, double loopGain) {
        const double inputHigh = (1 - inputCoupling_) * (input - inputLow_);
        inputLow_ += 2 * inputCoupling_ * (input - inputLow_);
        auto middle = pole_;
        for (int iteration = 0; iteration < 8; ++iteration) {
            const double outputHigh = (1 - outputCoupling_) * (middle[3] - outputLow_);
            const double res = Pair(kResScale * (outputHigh - kResInputRatio * inputHigh));
            double incoming = input - loopGain * res / kResScale;
            const double loopSlope = loopGain * std::max(0.0, 1 - res * res) * (1 - outputCoupling_);
            std::array<double, 4> correction{}, feedback{};
            double carry = 0;
            double slope = -loopSlope;
            for (int i = 0; i < 4; ++i) {
                const double current = Pair(kOtaScale * (incoming - middle[i]));
                const double rate = step_ * std::max(0.0, 1 - current * current);
                const double residual = pole_[i] + step_ * current / kOtaScale - middle[i];
                const double inv = 1.0 / (1.0 + rate);
                correction[i] = carry = (residual + rate * carry) * inv;
                feedback[i] = slope = rate * slope * inv;
                incoming = middle[i];
            }
            // The linearized cascade is triangular apart from the return
            // from pole four. Close that loop before correcting each pole.
            const double last = correction[3] / (1 - feedback[3]);
            double largest = 0;
            for (int i = 0; i < 4; ++i) {
                const double delta = correction[i] + feedback[i] * last;
                middle[i] += delta;
                largest = std::max(largest, std::abs(delta));
            }
            if (largest < 1e-6) break;
        }
        for (int i = 0; i < 4; ++i) pole_[i] = 2 * middle[i] - pole_[i];
        outputLow_ += 2 * outputCoupling_ * (middle[3] - outputLow_);
        return middle[3];
    }

    std::array<double, 4> pole_{};
    std::array<double, 16> outputHistory_{};
    double inputLow_ = 0, outputLow_ = 0, previousInput_ = 0;
    double step_ = 0, inputCoupling_ = 0, outputCoupling_ = 0, lastSampleRate_ = 0;
    int write_ = 0;
};

} // namespace oxo::s2
