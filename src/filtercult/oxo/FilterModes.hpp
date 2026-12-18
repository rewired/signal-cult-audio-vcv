#pragma once

#include <array>
#include <optional>

namespace oxo::s2 {

struct FilterCutoffSources {
    std::array<std::optional<double>,2> sequencers{};
    std::optional<double> lfo{};
};

// Nominal cutoff in knob units at each stage of the note-driven modulation.
struct FilterMotionSample {
    double base = 0, tracked = 0, envelope = 0;
    bool active = false;
    double cutoff = 0;
    FilterCutoffSources sources{};
};

// Stored in patches. Append new modes so the existing indices stay valid.
enum FilterMode : int {
    kClassicLow12, kClassicLow24, kClassicHigh12, kClassicBand12, kClassicDiode,
    kModernLow6, kModernLow12, kModernLow24, kModernLow36, kModernLow48,
    kModernHigh6, kModernHigh12, kModernHigh24, kModernHigh36, kModernHigh48,
    kModernBand12, kModernBand24, kModernBand36, kModernBand48,
    kModernNotch12, kModernNotch24, kModernNotch36, kModernNotch48,
    kPeakBank, kBandBank, kNotchBank, kDualCut,
    kPhaseNotches, kVowel, kPrecisionLow, kPrecisionHigh, kPrecisionBand, kPrecisionNotch,
    kPhaseDiffuse, kDiffusionResonator,
    kFeedbackAsymmetric, kFeedbackHard, kFeedbackSoft, kFeedbackTape, kFeedbackBright,
    kSampleHold, kCombLow, kCombHigh, kCombBand, kCombFeedForward,
    kTransistorLadder, kDrivenLow, kDrivenHigh, kAnalogCascade12, kAnalogCascade24,
    kVariableMorph, kVariableBand, kGateLow, kGateAmp, kGateCombined,
    kJh2040, kAcidDiode, kNjm2069Low24,
    kVowelXY,
    kFilterModeCount
};

inline constexpr const wchar_t *kFilterModeNames[] = {
    L"LP12 Classic", L"LP24 Classic", L"HP12 Classic", L"BP12 Classic", L"LPDL Classic",
    L"Modern LP 6", L"Modern LP 12", L"Modern LP 24", L"Modern LP 36", L"Modern LP 48",
    L"Modern HP 6", L"Modern HP 12", L"Modern HP 24", L"Modern HP 36", L"Modern HP 48",
    L"Modern BP 12", L"Modern BP 24", L"Modern BP 36", L"Modern BP 48",
    L"Modern Notch 12", L"Modern Notch 24", L"Modern Notch 36", L"Modern Notch 48",
    L"Peak Bank", L"Bandpass Bank", L"Notch Bank", L"Dual Cut",
    L"Phase Notches", L"Vowel Formant", L"Precision LP", L"Precision HP", L"Precision BP", L"Precision Notch",
    L"Phase Diffusion", L"Diffusion Resonator",
    L"Feedback Drive / Asymmetric", L"Feedback Drive / Hard", L"Feedback Drive / Soft",
    L"Feedback Drive / Tape", L"Feedback Drive / Bright",
    L"Sample & Hold", L"Damped Comb / Lowpass", L"Damped Comb / Highpass", L"Damped Comb / Bandpass",
    L"Feedforward Comb", L"Transistor Ladder 24", L"Driven LP 12", L"Driven HP 6",
    L"Analog Cascade 12", L"Analog Cascade 24", L"Variable LP / Notch / HP", L"Variable BP",
    L"Lowpass Gate", L"Envelope Gate", L"Combined Gate", L"JH2040 LP 24", L"Acid Diode LP", L"NJM2069 LP 24", L"Vowel XY"
};
static_assert(sizeof(kFilterModeNames) / sizeof(*kFilterModeNames) == kFilterModeCount);

inline constexpr bool IsGateFilter(int mode) {
    return mode >= kGateLow && mode <= kGateCombined;
}

struct FilterExtras { const wchar_t *shape = nullptr, *detail = nullptr; };

inline constexpr FilterExtras FilterExtraLabels(int mode) {
    switch (mode) {
    case kPeakBank: case kBandBank: case kNotchBank: return {L"Bands", L"Spread"};
    case kDualCut: return {L"Width", nullptr};
    case kPhaseNotches: return {L"Stages", L"Wet"};
    case kVowel: return {L"Vowel", L"Brightness"};
    case kPrecisionBand: case kPrecisionNotch: return {L"Width", nullptr};
    case kPhaseDiffuse: return {L"Stages", L"Wet"};
    case kDiffusionResonator: return {L"Damping", L"Wet"};
    case kSampleHold: return {L"Pre / Post Filter", L"Jitter"};
    case kCombLow: case kCombHigh: case kCombBand: return {L"Damping", L"Wet"};
    case kCombFeedForward: return {nullptr, L"Wet"};
    case kVariableMorph: return {L"LP / Notch / HP", nullptr};
    case kGateLow: case kGateAmp: case kGateCombined: return {L"Decay", nullptr};
    default: return {};
    }
}

struct FilterSlotSettings {
    int mode = kClassicLow24;
    int cutoff = 76;
    double resonance = 16;
    int drive = 0, shape = 64, detail = 64;
    int envelope = 64, keyTrack = 64;
};

enum SignalDestination { kRouteChain, kRouteMaster, kRouteBusA, kRouteBusB, kRouteFilter2, kRouteFilter1 };
inline constexpr const char *kSignalDestinationNames[]{"Filter Chain","Master","Bus A","Bus B","Filter 2","Filter 1"};

struct VoiceRouting {
    int osc1 = kRouteChain, osc2 = kRouteChain, filter1 = kRouteChain, filter2 = kRouteChain;
    int sub = kRouteChain;
    int osc3 = kRouteChain;
    bool Active() const { return osc1 || osc2 || filter1 || filter2 || sub || osc3; }
    bool Feeds(int bus) const { return osc1==bus || osc2==bus || filter1==bus || filter2==bus || sub==bus || osc3==bus; }
};

struct VoiceFilterSettings {
    // -1 follows the five-position switch on the main panel.
    FilterSlotSettings first{-1}, second{};
    bool enabled = false;
    double routing = 0; // 0 = series, 1 = parallel
    double balance = 0.5;
    bool bacillus = false;
    int interstageDrive = 0;
    int subRouting = 0;
    VoiceRouting outputs{};
};

} // namespace oxo::s2
