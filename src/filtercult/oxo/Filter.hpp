#pragma once

// Synth1 filter section, identified from the original's complex transfer
// functions (tools/s1ref/measure_filter.py + fit_*.py):
//
//  LP12 / HP12 / BP12 (types 0, 2, 3): Chamberlin state-variable filter run
//    TWICE per sample with the input held. f = 2 sin(pi fc / (2 fs)),
//    fc = 16.7 Hz * 2^(c / 12.624) (c clamped at 125), damping d = 1 - r,
//    input gain g = 1 - 0.7 r (r = res / 127). Fits within ~0.1-0.3 dB.
//  LP24 (type 1): 4 bilinear one-pole stages, global feedback through a one-
//    sample delay, k = (0.0297 res - 0.076) * comp[cutoff], no input gain
//    compensation (passband = 1 / (1 + k), Moog-like). An AGC rides the
//    feedback (in-loop, bounds the self-oscillation).
//  Both are followed by the same OUTPUT LIMITER (Limit): a level-riding gain
//    on an |y| follower, soft knee (tools/s1ref/measure_filter_limiter.py).
//  LPDL (type 4): fitted linear diode ladder (see SetDiode) with a measured
//    input saturator (its drive falls with resonance) and a saturating
//    feedback (bounds the resonance: the peak drops 15 dB from small to full
//    level, self-oscillation stays nearly sinusoidal).
//
// Cutoff is driven in KNOB units (fractional, modulation adds to the knob);
// signals are normalized (oscillator full scale = 1).

#include "MeasuredTables.hpp"
#include "Simd.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <mutex>
#include <vector>

namespace oxo::s2 {

// Coefficients vs cutoff knob (1/32 knob steps, linear interpolation), one
// set per sample rate shared by every voice: keeps per-sample cutoff
// modulation free of transcendental calls.
class FilterTables {
public:
    static constexpr int kSteps = 32;
    static constexpr int kSize = 127 * kSteps + 2;

    static std::shared_ptr<const FilterTables> ForSampleRate(double sr) {
        static std::mutex mutex;
        static std::vector<std::weak_ptr<const FilterTables>> cache;
        std::lock_guard<std::mutex> lock(mutex);
        std::shared_ptr<const FilterTables> found;
        for (auto it = cache.begin(); it != cache.end(); ) {
            if (auto t = it->lock()) {
                if (t->sampleRate_ == sr) found = std::move(t);
                ++it;
            } else {
                it = cache.erase(it);
            }
        }
        if (found) return found;
        auto t = std::shared_ptr<const FilterTables>(new FilterTables(sr));
        cache.push_back(t);
        return t;
    }

    // SVF f (cutoff clamped at 125), ladder one-pole a and feedback comp.
    double SvfF(double knob) const { return At(svfF_, knob); }
    // the output limiter's gain for its envelope e (> 0), (1 + (e / T)^k)^(-p / k)
    static constexpr double kLimitMax = 64.0, kLimitSteps = 32.0;
    struct LimitCell { double gain, slope; };
    double LimitGain(double e) const { return LimitGain(limit_.data(), e); }
    static OXO_INLINE double LimitGain(const LimitCell *limit, double e) {
        if (!limit || !std::isfinite(e) || e <= 0.0) return 1.0;
        const double x = std::min(e, kLimitMax) * kLimitSteps;
        const int i = std::clamp(int(x), 0, int(kLimitMax * kLimitSteps));
        const auto &cell = limit[i];
        return cell.gain + cell.slope * (x - i);
    }
    const LimitCell *LimitTable() const { return limit_.data(); }
    const double *SvfTable() const { return svfF_.data(); }
    const double *LadderATable() const { return ladderA_.data(); }
    const double *CompTable() const { return comp_.data(); }
    static OXO_INLINE double At(const double *table, double knob) {
        if (!table) return 0.0;
        const double safe = std::isfinite(knob) ? std::clamp(knob, 0.0, 127.0) : 0.0;
        const double x = safe * kSteps;
        const int i = std::clamp(int(x), 0, kSize - 2);
        const double t = x - i;
        return table[i] + (table[i + 1] - table[i]) * t;
    }
    void Ladder(double knob, double &ladderA, double &ladderComp) const {
        ladderA = At(ladderA_, knob);
        ladderComp = At(comp_, knob);
    }

private:
    static double At(const std::vector<double> &table, double knob) { return At(table.data(), knob); }

    explicit FilterTables(double sr)
        : sampleRate_(sr), svfF_(kSize), ladderA_(kSize), comp_(kSize), limit_(size_t(kLimitMax * kLimitSteps) + 2) {
        // (fitted, measure_filter_limiter.py) knee T, exponent p, sharpness k
        static constexpr double kT = 1.038, kP = 0.856, kK = 11.54;
        for (size_t i = 0; i < limit_.size(); ++i)
            limit_[i].gain = std::pow(1.0 + std::pow(i / kLimitSteps / kT, kK), -kP / kK);
        for (size_t i = 0; i + 1 < limit_.size(); ++i)
            limit_[i].slope = limit_[i + 1].gain - limit_[i].gain;
        for (int k = 0; k < kSize; ++k) {
            const double knob = std::min(double(k) / kSteps, 127.0);
            const double hz = 16.7 * std::exp2(std::min(knob, 125.0) / 12.624);
            svfF_[k] = std::min(1.20, 2.0 * std::sin(M_PI * std::min(hz, sr * 0.45) / (2.0 * sr)));
            const int i = std::min(int(knob), 126);
            const double t = knob - i;
            const double lhz = std::exp(std::log(tables::kLadderCutoffHz[i]) * (1 - t) +
                                        std::log(tables::kLadderCutoffHz[i + 1]) * t);
            const double g = std::tan(M_PI * std::min(lhz, sr * 0.49) / sr);
            ladderA_[k] = g / (1 + g);
            comp_[k] = tables::kLadderFeedbackComp[i] * (1 - t) + tables::kLadderFeedbackComp[i + 1] * t;
        }
    }

    double sampleRate_;
    std::vector<double> svfF_, ladderA_, comp_;
    std::vector<LimitCell> limit_;
};

class VoiceFilter {
public:
    void Prepare(double sampleRate) {
        sampleRate_ = sampleRate;
        tables_ = FilterTables::ForSampleRate(sampleRate);
        limitTable_ = tables_->LimitTable(), svfTable_ = tables_->SvfTable();
        ladderATable_ = tables_->LadderATable(), compTable_ = tables_->CompTable();
        svfCell_ = ladderCell_ = -2;
        LeaveDiodeInterpolation();
        attack_[0] = 1.0 - std::exp(-1.0 / (0.0012 * sampleRate));
        release_[0] = 1.0 - std::exp(-1.0 / (0.2017 * sampleRate));
        attack_[1] = 1.0 - std::exp(-1.0 / (0.003714 * sampleRate));
        release_[1] = 1.0 - std::exp(-1.0 / (0.00689 * sampleRate));
    }

    void Reset() {
        svfCell_ = ladderCell_ = -2;
        low_ = band_ = 0;
        for (double &s : stage_) s = 0;
        fb_ = 0;
        envelope_[0] = envelope_[1] = 0;
        ladderGain_ = 1;
        for (double &s : diode_) s = 0;
        diodeX_ = 0;
        LeaveDiodeInterpolation();
    }

    // The three filter structures: the voice loop is compiled per kind
    // (Set<Kind> + Process<Kind>, no dispatch per sample).
    enum Kind { kSvf, kLadder, kDiode };
    static constexpr Kind KindOf(int type) { return type == 4 ? kDiode : type == 1 ? kLadder : kSvf; }

    // type 0..4, cutoff in knob units (may be fractional / out of range), res 0..127.
    OXO_INLINE void SetParams(int type, double cutoffKnob, int res) {
        if (type == 4) return SetDiode(cutoffKnob, res);
        if (type == 1) return SetLadder(cutoffKnob, res);
        SetSvf(type, cutoffKnob, res);
    }
    // Continuous resonance from LFOs or automation. Fixed resonance still
    // uses the integer entry point.
    OXO_INLINE void SetModulatedResonance(int type, double cutoffKnob, double res) {
        if (type == 4) return InterpolateDiode(cutoffKnob, res);
        if (type == 1) return SetLadder(cutoffKnob, res);
        SetSvfRes(type, res);
        SetSvfCutoff(cutoffKnob);
    }
    OXO_INLINE double Process(double x) { return type_ == 4 ? ProcessDiode(x) : type_ == 1 ? ProcessLadder(x) : ProcessSvf(x); }

    // LP12 / HP12 / BP12 (type 0 / 2 / 3)
    OXO_INLINE void SetSvf(int type, double cutoffKnob, int res) {
        SetSvfRes(type, res);
        SetSvfCutoff(cutoffKnob);
    }
    // the same in two steps (the voice sets type / res once per chunk)
    // The cutoff's table cell (FilterTables::At's point i, same arithmetic,
    // bit for bit) is re-read only when the cutoff leaves it: a moving cutoff
    // (filter env, LFO) mostly stays in one for many samples.
    OXO_INLINE void SetSvfCutoff(double cutoffKnob) {
        if (!svfTable_) return;
        const double safe = std::isfinite(cutoffKnob) ? std::clamp(cutoffKnob, 0.0, 127.0) : 0.0;
        const double x = safe * FilterTables::kSteps;
        if (!(x >= svfCell_ && x < svfCell_ + 1.0)) {
            const int i = std::clamp(int(x), 0, FilterTables::kSize - 2);
            svfCell_ = i, svfBase_ = svfTable_[i], svfSlope_ = svfTable_[i + 1] - svfTable_[i];
        }
        svfF_ = svfBase_ + svfSlope_ * (x - svfCell_);
    }
    template<class Resonance>
    OXO_INLINE void SetSvfRes(int type, Resonance res) {
        type_ = type;
        const double safeRes = std::isfinite(double(res)) ? std::clamp(double(res), 0.0, 127.0) : 0.0;
        if (safeRes != svfRes_) {
            const double r = safeRes / 127.0;
            svfRes_ = safeRes;
            svfD_ = std::max(1.0 - r, 0.0);
            svfG_ = 1.0 - 0.7 * r;
        }
    }
    // LP24
    template<class Resonance>
    OXO_INLINE void SetLadder(double cutoffKnob, Resonance res) {
        type_ = 1;
        if (!ladderATable_ || !compTable_) return;
        const double safe = std::isfinite(cutoffKnob) ? std::clamp(cutoffKnob, 0.0, 127.0) : 0.0;
        const double safeRes = std::isfinite(double(res)) ? std::clamp(double(res), 0.0, 127.0) : 0.0;
        const double x = safe * FilterTables::kSteps;
        if (!(x >= ladderCell_ && x < ladderCell_ + 1.0)) {
            const int i = std::clamp(int(x), 0, FilterTables::kSize - 2);
            ladderCell_ = i, ladderABase_ = ladderATable_[i], ladderASlope_ = ladderATable_[i + 1] - ladderATable_[i];
            compBase_ = compTable_[i], compSlope_ = compTable_[i + 1] - compTable_[i];
        }
        const double t = x - ladderCell_, comp = compBase_ + compSlope_ * t;
        ladderA_ = ladderABase_ + ladderASlope_ * t;
        ladderK_ = std::max(0.0, 0.0297 * safeRes - 0.076) * comp;
    }
    // LPDL
    void SetDiode(double cutoffKnob, int res) {
        LeaveDiodeInterpolation();
        type_ = 4;
        SetDiodeCoefficients(cutoffKnob, res);
    }

    double ProcessDiode(double x) { return Diode(x); }
    OXO_INLINE double ProcessLadder(double x) {
        // The AGC rides the FEEDBACK here (in-loop): it bounds the
        // self-oscillation, the output limiter takes it to the measured
        // ~1.72 FS at res 127 (cutoff 56..96, less above)
        double u = x - ladderK_ * ladderGain_ * fb_;
        for (double &s : stage_) {
            const double v = (u - s) * ladderA_;
            const double y = v + s;
            s = y + v;
            u = y;
        }
        fb_ = u;
        const double a = std::fabs(u);
#if OXO_SIMD_SSE2 && !defined(OXO_FILTER_LINEAR)
        // Both followers see the same magnitude, with independent time constants.
        const auto level = _mm_set1_pd(a), env = _mm_loadu_pd(envelope_);
        const auto rising = _mm_cmpgt_pd(level, env);
        const auto coeff = _mm_or_pd(_mm_and_pd(rising, _mm_loadu_pd(attack_)),
                                     _mm_andnot_pd(rising, _mm_loadu_pd(release_)));
        _mm_storeu_pd(envelope_, _mm_add_pd(env, _mm_mul_pd(coeff, _mm_sub_pd(level, env))));
        const double agc = envelope_[0];
        ladderGain_ = agc > kLadderAgcThreshold ? std::pow(kLadderAgcThreshold / agc, kAgcExponent) : 1.0;
        return ApplyLimit(u);
#else
        double &agc = envelope_[0];
        agc += (a > agc ? attack_[0] : release_[0]) * (a - agc);
#ifndef OXO_FILTER_LINEAR
        ladderGain_ = agc > kLadderAgcThreshold ? std::pow(kLadderAgcThreshold / agc, kAgcExponent) : 1.0;
#endif
        return Limit(u);
#endif
    }
    OXO_INLINE double ProcessSvf(double x) {
        const double in = svfG_ * x;
        double high = 0;
        for (int i = 0; i < 2; ++i) {
            low_ += svfF_ * band_;
            high = in - low_ - svfD_ * band_;
            band_ += svfF_ * high;
        }
        return Limit(type_ == 0 ? low_ : type_ == 2 ? high : band_);
    }

private:
    // (measured, measure_filter_limiter.py) the SVF's and the ladder's output
    // limiter: a gain on a follower of |y| (3.7 ms up, 6.9 ms down), soft knee
    // (FilterTables::LimitGain). It works on the filter's output, before the
    // saturation and the amp (filtered quietly, it does not act). Below
    // kLimitFloor its gain is 1 to 1e-6
    OXO_INLINE double Limit(double y) {
#ifdef OXO_FILTER_LINEAR // measurement builds (measure_filter_limiter.py)
        return y;
#else
        const double a = std::fabs(y), d = a - envelope_[1];
        envelope_[1] = Follow(envelope_[1], a, d, attack_[1], release_[1]);
        return ApplyLimit(y);
#endif
    }
    OXO_INLINE double ApplyLimit(double y) const {
        const double env = envelope_[1];
        return env > kLimitFloor ? y * FilterTables::LimitGain(limitTable_, env) : y;
    }
    static constexpr double kLimitFloor = 0.39;
    // env + (a > env ? up : down) * (a - env), selected as a VALUE: picking
    // the coefficient made the compiler load it by the comparison's result,
    // a load in the per-sample chain (same result, bit for bit)
    static OXO_INLINE double Follow(double env, double a, double d, double up, double down) {
        const double rise = env + up * d, fall = env + down * d;
        return a > env ? rise : fall;
    }

    // LPDL (fitted, tools/s1ref/fit_lpdl.py): linear 303-style diode ladder,
    // dy1 = w(-2 y1 + y2 + u), dy2 = w(y1 - 2 y2 + y3), dy3 = w(y2 - 2 y3 +
    // y4), dy4 = w(y3 - y4), u = x - k (y4 - z), dz = 2 pi 100 (y4 - z) (the
    // feedback is high-passed: resonance keeps the bass), out = g (y3 + y4) / 2;
    // w / k / g tabulated per res x cutoff, trapezoidal integration.
    // The feedback saturation (gain G <= 1 on k) is applied as the explicit
    // extra input w k (1 - G) f from the state before the step, so the
    // linear (G = 1) solve stays implicit and precomputed.
    struct DiodeLogCell { double base, delta; };
    static inline const auto kDiodeLogW = [] {
        std::array<DiodeLogCell, 9 * 31> cells{};
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 31; ++c) {
                const double a = std::log(double(tables::kLpdlW[r * 32 + c]));
                const double b = std::log(double(tables::kLpdlW[r * 32 + c + 1]));
                cells[r * 31 + c] = {a, b - a};
            }
        return cells;
    }();

    struct DiodeCoefficients {
        double feedback = -1, input = kLpdlInputRef, output = (1.0 / kLpdlInputRef) * 0.5, step = 0;
        double n[5][5] = {}, inverse[5][5] = {};
    };

    void LeaveDiodeInterpolation() {
        if (diodeModLow_ < 0) return;
        diodeModLow_ = -1;
        diodeModRes_ = -1;
        diodeW_ = -1; // The active coefficients are blended, so force the next integer solve.
        diodeCut_ = -1e9;
    }

    void InterpolateDiode(double cutoffKnob, double res) {
        type_ = 4;
        cutoffKnob = std::isfinite(cutoffKnob) ? std::clamp(cutoffKnob, 0.0, 127.0) : 0.0;
        res = std::isfinite(res) ? std::clamp(res, 0.0, 127.0) : 0.0;
        const bool sameCutoff = diodeModLow_ >= 0 && std::fabs(cutoffKnob - diodeModCutoff_) < 0.125;
        if (sameCutoff && res == diodeModRes_)
            return;
        const int low = std::clamp(int(res), 0, 126);
        if (!sameCutoff || low != diodeModLow_) {
            if (!sameCutoff) diodeModCutoff_ = cutoffKnob;
            const auto solve = [&](int index) {
                diodeW_ = -1;
                diodeCut_ = -1e9;
                SetDiodeCoefficients(diodeModCutoff_, index);
                return diodeCoeffs_;
            };
            // Reuse the shared endpoint when the modulation crosses into the next interval.
            if (sameCutoff && low == diodeModLow_ + 1) {
                diodeEndpoints_[0] = diodeEndpoints_[1];
                diodeEndpoints_[1] = solve(low + 1);
            } else if (sameCutoff && low == diodeModLow_ - 1) {
                diodeEndpoints_[1] = diodeEndpoints_[0];
                diodeEndpoints_[0] = solve(low);
            } else {
                diodeEndpoints_[0] = solve(low);
                diodeEndpoints_[1] = solve(low + 1);
            }
            diodeModLow_ = low;
        }
        diodeModRes_ = res;
        const auto& a = diodeEndpoints_[0];
        const auto& b = diodeEndpoints_[1];
        const double t = res - low;
        const auto mix = [t](double x, double y) { return x + (y - x) * t; };
        diodeCoeffs_.feedback = mix(a.feedback, b.feedback);
        diodeCoeffs_.input = mix(a.input, b.input);
        diodeCoeffs_.output = mix(a.output, b.output);
        diodeCoeffs_.step = mix(a.step, b.step);
        for (int col = 0; col < 5; ++col)
            for (int row = 0; row < 5; ++row) {
                diodeCoeffs_.n[col][row] = mix(a.n[col][row], b.n[col][row]);
                diodeCoeffs_.inverse[col][row] = mix(a.inverse[col][row], b.inverse[col][row]);
            }
    }

    void SetDiodeCoefficients(double cutoffKnob, int res) {
        // coefficients follow the cutoff in 1/8-knob steps (a 5x5 inversion each)
        if (res == diodeRes_ && std::fabs(cutoffKnob - diodeCut_) < 0.125) return;
        if (res != diodeRes_) {
            static constexpr int kRes[9] = {0, 16, 32, 48, 64, 80, 96, 112, 127};
            int ri = 0;
            while (ri < 7 && res > kRes[ri + 1]) ++ri;
            diodeResRow_ = ri;
            diodeResFraction_ = std::clamp(double(res - kRes[ri]) / (kRes[ri + 1] - kRes[ri]), 0.0, 1.0);
            diodeRes_ = res;
        }
        diodeCut_ = cutoffKnob;
        const int ri = diodeResRow_;
        const double rt = diodeResFraction_;
        const double c = (std::isfinite(cutoffKnob) ? std::clamp(cutoffKnob, 0.0, 127.0) : 0.0) / 4.0;
        const int ci = std::clamp(int(c), 0, 30);
        const double ct = c - ci; // > 1 above knob 124: extrapolates the last step
        const auto at = [&](const float *t) {
            auto row = [&](int r) {
                const double a = t[r * 32 + ci], b = t[r * 32 + ci + 1];
                return a + (b - a) * std::min(ct, 1.0);
            };
            const double a = row(ri), b = row(ri + 1);
            return a + (b - a) * rt;
        };
        const auto logRow = [&](int row) {
            const auto &cell = kDiodeLogW[row * 31 + ci];
            return std::exp(cell.base + cell.delta * ct);
        };
        const double w0 = logRow(ri), w1 = logRow(ri + 1);
        const double w = w0 + (w1 - w0) * rt, k = at(tables::kLpdlK);
        const double g = at(tables::kLpdlG);
        diodeCoeffs_.input = kLpdlInputRef / g;
        diodeCoeffs_.output = g / diodeCoeffs_.input * 0.5;
        if (w == diodeW_ && k == diodeCoeffs_.feedback) return;
        diodeW_ = w;
        diodeCoeffs_.feedback = k;
        const double h = 0.25 / sampleRate_, wh = 2 * M_PI * 100.0; // 2x oversampled (as the original)
        const double A[5][5] = {{-2 * w, w, 0, -k * w, k * w}, {w, -2 * w, w, 0, 0}, {0, w, -2 * w, w, 0},
                                {0, 0, w, -w, 0}, {0, 0, 0, wh, -wh}};
        // M = I - h A (inverted), N = I + h A; x' = M^-1 (N x + h B (u0 + u1)), B = w e1
        double M[5][10] = {};
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) {
                M[i][j] = (i == j) - h * A[i][j];
                diodeCoeffs_.n[j][i] = (i == j) + h * A[i][j];
            }
        for (int i = 0; i < 5; ++i) M[i][5 + i] = 1;
        for (int i = 0; i < 5; ++i) { // Gauss-Jordan, partial pivoting
            int piv = i;
            for (int r = i + 1; r < 5; ++r)
                if (std::fabs(M[r][i]) > std::fabs(M[piv][i])) piv = r;
            if (piv != i)
                for (int j = 0; j < 10; ++j) std::swap(M[i][j], M[piv][j]);
            const double p = 1.0 / M[i][i];
#if OXO_SIMD_SSE2
            const auto inverse = _mm_set1_pd(p);
            for (int j = 0; j < 10; j += 2)
                _mm_storeu_pd(M[i] + j, _mm_mul_pd(_mm_loadu_pd(M[i] + j), inverse));
#else
            for (double &v : M[i]) v *= p;
#endif
            for (int r = 0; r < 5; ++r)
                if (r != i && M[r][i] != 0) {
                    const double f = M[r][i];
#if OXO_SIMD_SSE2
                    const auto factor = _mm_set1_pd(f);
                    for (int j = 0; j < 10; j += 2) {
                        const auto delta = _mm_mul_pd(factor, _mm_loadu_pd(M[i] + j));
                        _mm_storeu_pd(M[r] + j, _mm_sub_pd(_mm_loadu_pd(M[r] + j), delta));
                    }
#else
                    for (int j = 0; j < 10; ++j) M[r][j] -= f * M[i][j];
#endif
                }
        }
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) diodeCoeffs_.inverse[j][i] = M[i][5 + j];
        diodeCoeffs_.step = h * w;
    }
    // tanh(x) / x, Lambert's continued fraction (|error| < 1e-5 below 4.97)
    static double TanhOverX(double x) {
        const double x2 = x * x;
        if (x2 > 24.7) return 1.0 / std::fabs(x);
        return (135135 + x2 * (17325 + x2 * (378 + x2))) / (135135 + x2 * (62370 + x2 * (3150 + 28 * x2)));
    }
    double Diode(double x) {
        // input attenuated with resonance (the output gain g grows with it),
        // then saturated; the output undoes the attenuation
        const double u = kLpdlDrive * diodeCoeffs_.input * x;
        const double xs = u * TanhOverX(u) / kLpdlDrive;
        const double mid = 0.5 * (diodeX_ + xs);
        // feedback saturation tanh(c k f) / c (f = y4 - z) = gain G on k,
        // from the state at the start of the sample
        const double kf = diodeCoeffs_.feedback * (diode_[3] - diode_[4]);
        const double deficit = kf * (1 - TanhOverX(kLpdlFeedbackSat * kf));
        DiodeStep(diodeX_ + deficit, mid + deficit);
        DiodeStep(mid + deficit, xs + deficit);
        diodeX_ = xs;
        return diodeCoeffs_.output * (diode_[2] + diode_[3]);
    }
    static OXO_INLINE void DiodeProduct(const double (&columns)[5][5], const double *input, double *output) {
#if OXO_SIMD_SSE2
        // Evaluate rows in parallel without changing the order of any sum.
        auto first = _mm_setzero_pd(), second = first;
        double fifth = 0;
        for (int j = 0; j < 5; ++j) {
            const auto x = _mm_set1_pd(input[j]);
            first = _mm_add_pd(first, _mm_mul_pd(_mm_loadu_pd(columns[j]), x));
            second = _mm_add_pd(second, _mm_mul_pd(_mm_loadu_pd(columns[j] + 2), x));
            fifth += columns[j][4] * input[j];
        }
        _mm_storeu_pd(output, first);
        _mm_storeu_pd(output + 2, second);
        output[4] = fifth;
#else
        for (int i = 0; i < 5; ++i) {
            output[i] = 0;
            for (int j = 0; j < 5; ++j) output[i] += columns[j][i] * input[j];
        }
#endif
    }
    void DiodeStep(double u0, double u1) {
        double v[5];
        DiodeProduct(diodeCoeffs_.n, diode_, v);
        v[0] += diodeCoeffs_.step * (u0 + u1);
        DiodeProduct(diodeCoeffs_.inverse, v, diode_);
        for (double &value : diode_) value = std::clamp(value, -50.0, 50.0);
    }

    // LPDL nonlinearity (measured, measure_lpdl_nl.py, 2026-10-29; peak /
    // h3 / compression vs level): input x * kLpdlInputRef / g through
    // tanh(kLpdlDrive u) / kLpdlDrive, feedback through tanh(c k f) / c
    static constexpr double kLpdlInputRef = 1.3, kLpdlDrive = 1.0, kLpdlFeedbackSat = 2.0;
    static constexpr double kAgcExponent = 0.883;
    // (fitted, measure_filter_limiter.py) the self-oscillation's level through
    // the output limiter: 1.72 FS at res 127, cutoff 56..96, as the original
    static constexpr double kLadderAgcThreshold = 5.5;

    double sampleRate_ = 44100;
    std::shared_ptr<const FilterTables> tables_;
    const FilterTables::LimitCell *limitTable_ = nullptr;
    const double *svfTable_ = nullptr; // tables_'s, read per sample
    const double *ladderATable_ = nullptr, *compTable_ = nullptr;
    double svfCell_ = -2, svfBase_ = 0, svfSlope_ = 0; // the cutoff's table cell (SetSvfCutoff)
    double ladderCell_ = -2, ladderABase_ = 0, ladderASlope_ = 0, compBase_ = 0, compSlope_ = 0;
    int type_ = 1;
    double svfF_ = 0.1, svfD_ = 1, svfG_ = 1;
    double svfRes_ = 0; // the res svfD_ / svfG_ hold
    double low_ = 0, band_ = 0;
    double ladderA_ = 0.5, ladderK_ = 0, ladderGain_ = 1;
    double stage_[4] = {0, 0, 0, 0};
    double fb_ = 0;
    double attack_[2] = {0.1, 0.1}, release_[2] = {0.001, 0.1};
    double envelope_[2] = {}; // Ladder feedback AGC, then output limiter
    double diode_[5] = {}, diodeX_ = 0, diodeW_ = -1, diodeCut_ = -1e9;
    int diodeRes_ = -1, diodeResRow_ = 0;
    double diodeResFraction_ = 0;
    DiodeCoefficients diodeCoeffs_;
    std::array<DiodeCoefficients,2> diodeEndpoints_;
    double diodeModCutoff_ = 0;
    double diodeModRes_ = -1;
    int diodeModLow_ = -1;
};

// (measured) filter saturation, after the filter: y = (1 + a) x / (1 + a |x|).
OXO_INLINE double Saturate(double x, double a) { return a > 0 ? (1 + a) * x / (1 + a * std::fabs(x)) : x; }

} // namespace oxo::s2
