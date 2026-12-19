#pragma once

#include "FilterModes.hpp"
#include "Jh2040.hpp"
#include "AcidFilter.hpp"
#include "Njm2069Filter.hpp"
#include "VowelXY.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace oxo::s2 {

// The new models share a topology-preserving state variable integrator.
// The measured Classic filters use their original structures in Filter.hpp.
class FilterModel {
public:
    void Prepare(double sampleRate) {
        sampleRate_ = sampleRate;
        cutoff_ = -1000;
        bankShape_ = -1;
        combShape_ = -1;
        dualShape_ = -1;
        dualHz_ = -1;
        vowelShape_ = -1;
        vowelHz_ = -1;
        precWidth_ = -1;
        precHz_ = -1;
        gateCached_ = -1;
        diffuseDamp_ = -1;
        brightAlpha_ = 1.0 - std::pow(1.0 - 0.12, 48000.0 / sampleRate);
        vowelXY_.Prepare(sampleRate);
        delay_.resize(size_t(std::ceil(sampleRate / 12)) + 3);
        Reset();
    }

    void Reset() {
        svf_ = {};
        poles_ = {};
        write_ = valid_ = 0;
        feedback_ = low_ = phase_ = held_ = gate_ = 0;
        jh2040_.Reset();
        acid_.Reset();
        njm2069_.Reset();
        vowelXY_.Reset();
    }

    void Select(int mode) {
        if (mode == mode_) return;
        cutoff_ = -1000;
        mode_ = mode;
        Reset();
    }

    static double Drive(double x, int amount) {
        if (!amount) return x;
        const double gain = 1 + amount / 15.875;
        return Soft(x * gain) * (0.75 + 0.25 / gain);
    }

    double Process(double x, double cutoff, const FilterSlotSettings &p, bool noteHeld) {
        if (mode_ == kVowelXY) return vowelXY_.Process(Drive(x, p.drive), cutoff, p);
        if (cutoff != cutoff_) {
            cutoff_ = cutoff;
            const double maximum = sampleRate_ * 0.43;
            hz_ = mode_ == kNjm2069Low24 ? std::clamp(Njm2069Filter::CutoffHz(cutoff),1.0,maximum) :
                std::min(maximum,18 * std::exp2(std::clamp(cutoff, 0.0, 127.0) / 12.7));
            if (mode_ == kJh2040) jh2040_.SetCutoff(hz_, sampleRate_);
            else if (mode_ == kAcidDiode) acid_.SetCutoff(hz_, sampleRate_);
            else if (mode_ == kNjm2069Low24) njm2069_.SetCutoff(hz_, sampleRate_);
            else {
                g_ = G(hz_);
                gAlpha_ = g_ / (1 + g_);
            }
        }
        const double resonance = p.resonance / 127.0, shape = p.shape / 127.0, detail = p.detail / 127.0;
        if (mode_ == kAcidDiode) return acid_.Process(x, resonance, p.drive);
        if (mode_ == kNjm2069Low24) return njm2069_.Process(x, p.resonance, p.drive);
        if (mode_ == kJh2040)
            return jh2040_.Process(x * (1 + p.drive / 15.875), resonance);
        if (mode_ < kFeedbackAsymmetric || mode_ > kFeedbackBright)
            x = Drive(x, p.drive);

        if (mode_ <= kModernNotch48) return Modern(x, resonance);
        if (mode_ <= kDualCut) return Bank(x, resonance, shape, detail);
        switch (mode_) {
        case kPhaseNotches: case kPhaseDiffuse:
            return Phase(x, resonance, shape, detail);
        case kVowel:
            return Vowel(x, resonance, shape, detail);
        case kPrecisionLow: case kPrecisionHigh: case kPrecisionBand: case kPrecisionNotch:
            return Precision(x, resonance, shape);
        case kDiffusionResonator:
            return Diffuse(x, resonance, shape, detail);
        case kSampleHold:
            return SampleHold(x, p.shape, detail);
        case kCombLow: case kCombHigh: case kCombBand: case kCombFeedForward:
            return Comb(x, resonance, shape, detail);
        case kTransistorLadder:
            return Ladder(x, resonance, 4);
        case kAnalogCascade12: case kAnalogCascade24:
            return Ladder(x, resonance, mode_ == kAnalogCascade12 ? 2 : 4);
        case kDrivenLow: case kDrivenHigh: {
            const auto y = svf_[0].Run(Soft(1.3 * x), g_, Damping(resonance, 0.28));
            return mode_ == kDrivenLow ? y.low : (x - PoleAlpha(x, gAlpha_, poles_[0]) + 0.6 * y.band);
        }
        case kVariableMorph: case kVariableBand: {
            const double d = Damping(resonance, 0.23);
            const auto y = svf_[0].Run(x, g_, d);
            if (mode_ == kVariableBand) return y.band * d;
            const double notch = y.low + y.high;
            return shape < 0.5 ? std::lerp(y.low, notch, 2 * shape) : std::lerp(notch, y.high, 2 * shape - 1);
        }
        case kGateLow: case kGateAmp: case kGateCombined:
            return Gate(x, shape, noteHeld);
        default:
            return FeedbackDrive(x, resonance, p.drive);
        }
    }

private:
    Jh2040 jh2040_;
    AcidFilter acid_;
    Njm2069Filter njm2069_;
    VowelXY vowelXY_;

    struct Responses { double low, band, high; };
    struct Svf {
        // Trapezoidal integrators, stable even with audio-rate cutoff changes.
        double s1 = 0, s2 = 0;
        Responses Run(double x, double g, double d) {
            const double band = (s1 + g * (x - s2)) / (1 + g * (g + d));
            const double low = s2 + g * band;
            s1 = 2 * band - s1;
            s2 = 2 * low - s2;
            return {low, band, x - d * band - low};
        }
    };
    static double Soft(double x) { return x / (1 + std::abs(x)); }
    static double Damping(double resonance, double minimum = 0.18) {
        return std::lerp(1.414213562373095, minimum, resonance);
    }
    double G(double hz) const {
        return std::tan(3.141592653589793 * std::clamp(hz / sampleRate_, 0.00001, 0.43));
    }
    static double PoleAlpha(double x, double alpha, double &state) {
        const double v = (x - state) * alpha;
        const double out = state + v;
        state = out + v;
        return out;
    }
    static double Pole(double x, double g, double &state) {
        return PoleAlpha(x, g / (1 + g), state);
    }

    double Modern(double x, double resonance) {
        if (mode_ == kModernLow6 || mode_ == kModernHigh6) {
            const double y = PoleAlpha(x, gAlpha_, poles_[0]);
            return mode_ == kModernLow6 ? y : x - y;
        }
        const bool low = mode_ <= kModernLow48, high = !low && mode_ <= kModernHigh48;
        const bool band = mode_ >= kModernBand12 && mode_ <= kModernBand48;
        const int first = low ? kModernLow12 : high ? kModernHigh12 : band ? kModernBand12 : kModernNotch12;
        const int stages = mode_ - first + 1;
        static constexpr double damping[4][4] = {
            {1.41421356}, {1.84775907, 0.76536687}, {1.93185165, 1.41421356, 0.51763809},
            {1.96157056, 1.66293922, 1.11114047, 0.39018064}
        };
        for (int i = 0; i < stages; ++i) {
            const double d = i == stages - 1 ? std::lerp(damping[stages - 1][i], 0.14, resonance)
                                             : damping[stages - 1][i];
            const auto y = svf_[i].Run(x, g_, d);
            x = low ? y.low : high ? y.high : band ? d * y.band : y.low + y.high;
        }
        return x;
    }

    double Bank(double x, double resonance, double shape, double detail) {
        if (mode_ == kDualCut) {
            if (shape != dualShape_ || hz_ != dualHz_) {
                dualShape_ = shape;
                dualHz_ = hz_;
                const double ratio = std::exp2(0.15 + 2.85 * shape);
                dualLowG_ = G(hz_ / ratio);
                dualHighG_ = G(hz_ * ratio);
            }
            const double d = Damping(resonance, 0.35);
            const double high = svf_[0].Run(x, dualLowG_, d).high;
            return svf_[1].Run(high, dualHighG_, d).low;
        }
        // Shape and detail set the band layout. Cutoff moves the whole bank
        // without changing those ratios, including during audio-rate modulation.
        const bool layoutChanged = shape != bankShape_ || detail != bankDetail_;
        if (layoutChanged) {
            bankShape_ = shape;
            bankDetail_ = detail;
            bankBands_ = 1 + int(4 * shape + 0.5);
            bankNormalisation_ = std::sqrt(double(bankBands_));
            for (int i = 0; i < bankBands_; ++i)
                bankRatios_[i] = std::exp2((i - (bankBands_ - 1) * 0.5) * (0.09 + 1.35 * detail));
        }
        if (layoutChanged || hz_ != bankHz_) {
            bankHz_ = hz_;
            for (int i = 0; i < bankBands_; ++i) bankG_[i] = G(hz_ * bankRatios_[i]);
        }
        const double d = Damping(resonance, 0.13);
        double sum = 0;
        for (int i = 0; i < bankBands_; ++i) {
            const double band = d * svf_[i].Run(x, bankG_[i], d).band;
            if (mode_ == kNotchBank) x -= (0.3 + 0.7 * resonance) * band;
            else sum += band;
        }
        if (mode_ == kNotchBank) return x;
        if (mode_ == kPeakBank) return x + (0.4 + 2.1 * resonance) * sum / bankNormalisation_;
        return sum / bankNormalisation_;
    }

    double Phase(double x, double resonance, double shape, double detail) {
        const bool diffuse = mode_ == kPhaseDiffuse;
        const int count = diffuse ? 4 + 4 * int(2 * shape + 0.5) : 2 + 2 * int(5 * shape + 0.5);
        double y = x + 0.8 * resonance * Soft(feedback_);
        if (diffuse) {
            for (int i = 0; i < count; ++i) {
                const double g = std::clamp(g_ * (0.46 + 0.17 * i), 0.00001, 4.45);
                y = 2 * Pole(y, g, poles_[i]) - y;
            }
        } else {
            for (int i = 0; i < count; ++i)
                y = 2 * PoleAlpha(y, gAlpha_, poles_[i]) - y;
        }
        feedback_ = y;
        return std::lerp(x, y, detail);
    }

    double Vowel(double x, double resonance, double shape, double brightness) {
        static constexpr double hz[5][3] = {
            {800, 1150, 2900}, {470, 1850, 2600}, {285, 2200, 3100}, {490, 850, 2750}, {310, 650, 2300}
        };
        if (shape != vowelShape_ || hz_ != vowelHz_) {
            vowelShape_ = shape;
            vowelHz_ = hz_;
            const double vowel = std::isfinite(shape) ? std::clamp(shape, 0.0, 1.0) * 4.0 : 0.0;
            const int index = std::clamp(int(vowel), 0, 3);
            const double frac = vowel - index;
            const double shift = std::clamp(hz_ / 720, 0.25, 4.0);
            for (int i = 0; i < 3; ++i) {
                const double center = std::lerp(hz[index][i], hz[index + 1][i], frac);
                vowelG_[i] = G(center * shift);
            }
        }
        const double d = std::lerp(0.44, 0.11, resonance);
        double out = 0;
        for (int i = 0; i < 3; ++i) {
            const double gain = i == 0 ? 0.85 : i == 1 ? 0.36 + 0.34 * brightness : 0.12 + 0.45 * brightness;
            out += gain * d * svf_[i].Run(x, vowelG_[i], d).band;
        }
        return out;
    }

    double Precision(double x, double resonance, double width) {
        const double d = Damping(resonance, 0.42);
        if (mode_ == kPrecisionLow || mode_ == kPrecisionHigh) {
            for (int i = 0; i < 4; ++i) {
                const auto y = svf_[i].Run(x, g_, i == 3 ? d : 1.41421356);
                x = mode_ == kPrecisionLow ? y.low : y.high;
            }
            return x;
        }
        if (width != precWidth_ || hz_ != precHz_) {
            precWidth_ = width;
            precHz_ = hz_;
            const double spread = std::exp2(0.025 + 1.3 * width);
            precLowG_ = G(hz_ / spread);
            precHighG_ = G(hz_ * spread);
        }
        if (mode_ == kPrecisionNotch) {
            const auto a = svf_[0].Run(x, precLowG_, d);
            const auto b = svf_[1].Run(a.low + a.high, precHighG_, d);
            return b.low + b.high;
        }
        for (int i = 0; i < 4; i += 2) {
            x = svf_[i].Run(x, precLowG_, d).high;
            x = svf_[i + 1].Run(x, precHighG_, d).low;
        }
        return x;
    }

    double Read(double samples) const {
        if (delay_.size() < 4) return 0.0;
        const double distance = std::isfinite(samples) ? std::clamp(samples, 1.0, double(delay_.size() - 2)) : 1.0;
        const size_t lag = size_t(distance);
        const auto tap = [&](size_t offset) {
            if (offset > valid_) return 0.0;
            // The clamped lag and its interpolation tap can wrap at most once.
            const size_t index = write_ >= offset ? write_ - offset : write_ + delay_.size() - offset;
            return double(delay_[index]);
        };
        return std::lerp(tap(lag), tap(lag + 1), distance - lag);
    }
    void Write(double x) {
        if (delay_.empty()) return;
        delay_[write_] = float(x);
        if (++write_ == delay_.size()) write_ = 0;
        if (valid_ < delay_.size()) ++valid_;
    }

    double Comb(double x, double resonance, double shape, double wet) {
        const double echo = Read(sampleRate_ / hz_);
        if (mode_ == kCombFeedForward) {
            Write(x);
            return (x + wet * (2 * resonance - 1) * echo) / (1 + wet);
        }
        if (shape != combShape_) {
            combShape_ = shape;
            combG_ = G(std::min(sampleRate_ * 0.4, 160 * std::exp2(7 * shape)));
            combAlpha_ = combG_ / (1 + combG_);
        }
        const double low = PoleAlpha(echo, combAlpha_, poles_[0]);
        const double filtered = mode_ == kCombLow ? low : mode_ == kCombHigh ? echo - low
            : 0.85 * svf_[0].Run(echo, combG_, 1).band;
        Write(x + (0.1 + 0.84 * resonance) * Soft(filtered));
        return std::lerp(x, 0.5 * (x + echo), wet);
    }

    double Diffuse(double x, double resonance, double damping, double wet) {
        const double time = sampleRate_ / std::clamp(hz_, 90.0, 2400.0);
        const double taps = (Read(time) + Read(1.43 * time) - Read(2.17 * time) + Read(3.11 * time)) * 0.36;
        if (damping != diffuseDamp_) {
            diffuseDamp_ = damping;
            const double c48 = 0.025 + 0.58 * (1 - damping);
            diffuseAlpha_ = 1.0 - std::pow(1.0 - c48, 48000.0 / sampleRate_);
        }
        low_ += diffuseAlpha_ * (taps - low_);
        Write(x + resonance * 0.79 * Soft(low_));
        return std::lerp(x, Soft(1.75 * (taps + 0.25 * x)), wet);
    }

    double FeedbackDrive(double x, double resonance, int drive) {
        const double gain = 1 + drive / 10.0;
        double fb = feedback_ * gain;
        switch (mode_) {
        case kFeedbackAsymmetric: fb = Soft(fb * (fb < 0 ? 0.52 : 1.4)); break;
        case kFeedbackHard: fb = std::clamp(fb, -0.55, 0.55); break;
        case kFeedbackTape: fb = std::tanh(fb); break;
        case kFeedbackBright:
            low_ += brightAlpha_ * (fb - low_);
            fb = Soft(2 * fb - low_);
            break;
        default: fb = Soft(fb); break;
        }
        const auto y = svf_[0].Run(x + resonance * 0.8 * fb, g_, Damping(resonance, 0.39));
        feedback_ = y.band;
        return y.low;
    }

    double SampleHold(double x, int filters, double jitter) {
        const double rate = std::min(0.97, hz_ * 2 / sampleRate_);
        if (filters >= 32 && filters < 96) x = PoleAlpha(x, gAlpha_, poles_[0]); // pre, then both
        phase_ += rate;
        if (phase_ >= 1) {
            held_ = x;
            rng_ = rng_ * 1664525u + 1013904223u;
            phase_ -= 1 + jitter * 0.53 * (double(rng_ >> 8) / 8388608.0 - 1);
        }
        return filters >= 64 ? PoleAlpha(held_, gAlpha_, poles_[1]) : held_;
    }

    double Ladder(double x, double resonance, int count) {
        const double g = gAlpha_;
        double state = 0, gain = 1;
        for (int i = 0; i < count; ++i) {
            state = g * state + (1 - g) * poles_[i];
            gain *= g;
        }
        const double fb = resonance * (count == 2 ? 1.8 : 3.85);
        double y = (x - fb * state) / (1 + fb * gain);
        if (mode_ == kTransistorLadder) y = 1.25 * Soft(y);
        for (int i = 0; i < count; ++i) y = PoleAlpha(y, g, poles_[i]);
        return y * (1 + 0.38 * fb);
    }

    double Gate(double x, double time, bool noteHeld) {
        const double target = noteHeld ? std::clamp(hz_ / 13500, 0.0, 1.0) : 0.0;
        // Faster opening and deliberately asymmetric release.
        const double seconds = target > gate_ ? 0.0018 : 0.012 + 0.64 * time * time;
        gate_ += (target - gate_) / (1 + seconds * sampleRate_);
        if (mode_ == kGateAmp) return x * gate_;
        if (std::abs(gate_ - gateCached_) > 1e-6) {
            gateCached_ = gate_;
            const double gg = G(16 + gate_ * 16500);
            gateAlpha_ = gg / (1 + gg);
        }
        const double filtered = PoleAlpha(x, gateAlpha_, poles_[0]);
        return mode_ == kGateCombined ? filtered * gate_ : filtered;
    }

    int mode_ = -1;
    double sampleRate_ = 44100, cutoff_ = -1000, hz_ = 0, g_ = 0, gAlpha_ = 0;
    double combShape_ = -1, combG_ = 0, combAlpha_ = 0;
    double dualShape_ = -1, dualHz_ = -1, dualLowG_ = 0, dualHighG_ = 0;
    double vowelShape_ = -1, vowelHz_ = -1;
    std::array<double, 3> vowelG_{};
    double precWidth_ = -1, precHz_ = -1, precLowG_ = 0, precHighG_ = 0;
    double gateCached_ = -1, gateAlpha_ = 0;
    double diffuseDamp_ = -1, diffuseAlpha_ = 0.025, brightAlpha_ = 0.12;
    int bankBands_ = 0;
    double bankShape_ = -1, bankDetail_ = -1, bankHz_ = -1, bankNormalisation_ = 1;
    std::array<double, 5> bankRatios_{}, bankG_{};
    std::array<Svf, 5> svf_{};
    std::array<double, 12> poles_{};
    std::vector<float> delay_;
    size_t write_ = 0, valid_ = 0;
    double feedback_ = 0, low_ = 0, phase_ = 0, held_ = 0, gate_ = 0;
    uint32_t rng_ = 0x12345678;
};

} // namespace oxo::s2
