#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace oxo::s2 {

// An original four-pole OTA-style model with a saturating resonance return.
// The documented NJM2069 voice architecture informs the topology; the gain
// curve and saturation are tuned for this model.
class Njm2069Filter {
public:
    void Reset() {
        states_ = {};
        oscillating_ = false;
    }

    void SetCutoff(double hz, double sampleRate) {
        const double g = std::tan(std::numbers::pi * hz / sampleRate);
        poleGain_ = g / (1+g);
        const double squared = poleGain_*poleGain_;
        feedthrough_ = squared*squared;
    }

    static constexpr double kMaxStablePreviewResonance = 116;
    static constexpr int kTunedCutoff = 36;

    static double CutoffHz(double cutoff) {
        // At cutoff 36, MIDI note 48 is C3 even with the keyboard disconnected.
        return 130.8127826502993 * std::exp2((cutoff-kTunedCutoff)/kUnitsPerOctave);
    }

    static double KeyOffset(int note, int track) {
        return (note-48) * (kUnitsPerOctave/12.0) * (track/127.0);
    }

    static bool SelfOscillates(double resonance) { return LoopGain(resonance) > 4; }

    double Process(double input, double resonance, int drive) {
        const double feedback = LoopGain(resonance);
        const bool oscillating = feedback > 4;
        // Give the unstable mode a small excitation even when the mixer is muted.
        if (oscillating && !oscillating_) states_[3] += 1e-4;
        oscillating_ = oscillating;

        if (drive) {
            input *= 1 + drive/23.0;
            input /= 1 + 0.4*std::abs(input);
        }

        if (feedback > 0) {
            const double g = poleGain_;
            const double freeOutput = feedthrough_*input +
                (1-g)*(g*(g*(g*states_[0]+states_[1])+states_[2])+states_[3]);
            // Solve y + G^4 * feedback * y/(1+abs(y)) = freeOutput at this
            // sample. Using the current pole output keeps tuning at high cutoffs.
            const double magnitude = std::abs(freeOutput);
            const double b = 1+feedthrough_*feedback-magnitude;
            const double root = std::sqrt(b*b+4*magnitude);
            const double output = b < 0 ? (root-b)*0.5 : 2*magnitude/(root+b);
            input -= std::copysign(feedback*output/(1+output),freeOutput);
        }

        for (double &state : states_) {
            const double step = (input-state)*poleGain_;
            input = state+step;
            state = input+step;
        }
        // Partly compensate the bass loss from feedback while leaving its character audible.
        return input*(1+0.25*feedback);
    }

private:
    static constexpr double kUnitsPerOctave = 12.7;

    static double LoopGain(double resonance) {
        const double amount = std::clamp(resonance,0.0,127.0)/127.0;
        return 4.6*amount*amount;
    }

    std::array<double,4> states_{};
    double poleGain_ = 0, feedthrough_ = 0;
    bool oscillating_ = false;
};

} // namespace oxo::s2
