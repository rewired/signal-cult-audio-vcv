#pragma once

#include "FilterModes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace oxo::s2 {

// Pad coordinates and formant profiles share the same anchors. Frequencies and
// bandwidths are in Hz, and gains are peak amplitudes of the parallel bands.
struct VowelXYAnchor {
    wchar_t label;
    int x, y;
    std::array<double, 3> frequency, bandwidth, gain;
};

inline constexpr VowelXYAnchor kVowelXYAnchors[] = {
    {L'A', 64, 127, {790, 1290, 2540}, {90, 130, 180}, {.75, .44, .20}},
    {L'E',  0,  52, {445, 1980, 2680}, {75, 115, 195}, {.71, .60, .23}},
    {L'I',  0,   0, {285, 2290, 3050}, {60, 105, 175}, {.68, .63, .29}},
    {L'O',127,  58, {455,  880, 2520}, {70, 100, 170}, {.78, .47, .21}},
    {L'U',127,   0, {310,  680, 2350}, {65,  90, 160}, {.77, .49, .19}},
};

class VowelXY {
public:
    struct Band { double frequency = 0, damping = 0, gain = 0; };
    using Profile = std::array<Band, 3>;

    void Prepare(double sampleRate) {
        sampleRate_ = sampleRate;
        rampSamples_ = std::max(1, int(std::lround(.004 * sampleRate)));
        (void)Tables();
    }

    void Reset() {
        states_ = {};
        shape_ = -1;
        cutoff_ = -1000;
        remaining_ = 0;
    }

    static double Width(double resonance) {
        return std::lerp(1.8, .55, std::clamp(resonance / 127.0, 0., 1.));
    }

    static Profile Blend(int x, int y) {
        x = std::clamp(x, 0, 127);
        y = std::clamp(y, 0, 127);
        return Tables().profiles[y * 128 + x];
    }

    static Profile CalculateProfile(int x, int y, const std::array<std::array<double,3>,std::size(kVowelXYAnchors)>& logFrequency) {
        std::array<double, std::size(kVowelXYAnchors)> weights{};
        double total = 0;
        for (size_t i = 0; i < weights.size(); ++i) {
            const auto& a = kVowelXYAnchors[i];
            const double dx = x - a.x, dy = y - a.y;
            const double distance = dx * dx + dy * dy;
            if (distance == 0) {
                weights = {};
                weights[i] = total = 1;
                break;
            }
            weights[i] = 1 / (distance * distance);
            total += weights[i];
        }

        Profile bands{};
        for (size_t band = 0; band < bands.size(); ++band) {
            double logHz = 0, bandwidth = 0, gain = 0;
            for (size_t i = 0; i < weights.size(); ++i) {
                const auto& a = kVowelXYAnchors[i];
                const double weight = weights[i] / total;
                logHz += weight * logFrequency[i][band];
                bandwidth += weight * a.bandwidth[band];
                gain += weight * a.gain[band];
            }
            const double hz = std::exp(logHz);
            bands[band] = {hz, bandwidth / hz, gain};
        }
        return bands;
    }

    static double Shift(double cutoff) {
        // Shift 76 is neutral. Both ends of the control span two octaves.
        return Lookup(Tables().shift, std::clamp(cutoff, 0., 127.));
    }

    static double Warp(double frequency, double sampleRate) {
        const auto& table = Tables().warp;
        const double normalized = std::clamp(frequency / sampleRate, 0., .43);
        return Lookup(table, normalized * ((table.size() - 1) / .43));
    }

    double Process(double input, double cutoff, const FilterSlotSettings& settings) {
        bool changed = cutoff_ != cutoff;
        if (changed) {
            cutoff_ = cutoff;
            shift_ = Shift(cutoff);
        }

        if (shape_ != settings.shape || detail_ != settings.detail) {
            target_ = Blend(settings.shape, settings.detail);
            if (shape_ < 0) {
                profile_ = target_;
                changed = true;
            } else {
                remaining_ = rampSamples_;
                for (size_t i = 0; i < profile_.size(); ++i) {
                    const auto& a = profile_[i];
                    const auto& b = target_[i];
                    steps_[i] = {(b.frequency - a.frequency) / rampSamples_,
                                 (b.damping - a.damping) / rampSamples_,
                                 (b.gain - a.gain) / rampSamples_};
                }
            }
            shape_ = settings.shape;
            detail_ = settings.detail;
        }

        if (remaining_ > 0) {
            if (--remaining_ == 0) profile_ = target_;
            else for (size_t i = 0; i < profile_.size(); ++i) {
                profile_[i].frequency += steps_[i].frequency;
                profile_[i].damping += steps_[i].damping;
                profile_[i].gain += steps_[i].gain;
            }
            changed = true;
        }

        if (resonance_ != settings.resonance) {
            resonance_ = settings.resonance;
            width_ = Width(resonance_);
            changed = true;
        }
        double output = 0;
        for (size_t i = 0; i < states_.size(); ++i) {
            auto& state = states_[i];
            if (changed) {
                const auto& band = profile_[i];
                state.g = Warp(band.frequency * shift_, sampleRate_);
                const double damping = width_ * band.damping;
                state.norm = 1 / (1 + state.g * (state.g + damping));
                state.gain = band.gain * damping;
            }
            const double band = (state.s1 + state.g * (input - state.s2)) * state.norm;
            const double low = state.s2 + state.g * band;
            state.s1 = 2 * band - state.s1;
            state.s2 = 2 * low - state.s2;
            output += state.gain * band;
        }
        return output;
    }

private:
    struct TableData {
        std::array<Profile,128*128> profiles{};
        std::array<double, 128> shift{};
        std::array<double, 2049> warp{};

        TableData() {
            std::array<std::array<double,3>,std::size(kVowelXYAnchors)> logFrequency{};
            for (size_t i = 0; i < logFrequency.size(); ++i)
                for (size_t j = 0; j < logFrequency[i].size(); ++j)
                    logFrequency[i][j] = std::log(kVowelXYAnchors[i].frequency[j]);
            // Cache the same 7-bit pad profiles before rendering any audio.
            for (int y=0; y<128; ++y)
                for (int x=0; x<128; ++x)
                    profiles[y*128+x] = CalculateProfile(x,y,logFrequency);
            for (size_t i = 0; i < shift.size(); ++i) {
                const double fromNeutral = double(i) - 76;
                shift[i] = std::exp2(2 * fromNeutral / (fromNeutral < 0 ? 76 : 51));
            }
            for (size_t i = 0; i < warp.size(); ++i)
                warp[i] = std::tan(std::numbers::pi * .43 * i / (warp.size() - 1));
        }
    };

    static const TableData& Tables() {
        static const TableData tables;
        return tables;
    }

    template<size_t N>
    static double Lookup(const std::array<double, N>& table, double index) {
        const size_t lower = std::min(size_t(index), N - 2);
        return std::lerp(table[lower], table[lower + 1], index - lower);
    }

    struct State { double s1 = 0, s2 = 0, g = 0, norm = 0, gain = 0; };
    std::array<State, 3> states_{};
    Profile profile_{}, target_{}, steps_{};
    double sampleRate_ = 48000, cutoff_ = -1000, shift_ = 1, resonance_ = -1, width_ = 1;
    int shape_ = -1, detail_ = 0, rampSamples_ = 192, remaining_ = 0;
};

} // namespace oxo::s2
