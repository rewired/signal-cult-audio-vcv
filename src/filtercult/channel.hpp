#pragma once
#include "oxo/Filter.hpp"
#include "exotic.hpp"

namespace cult {
using namespace oxo::s2;
enum Control { TYPE, CUT, RES, DRIVE, SHAPE, DETAIL, MIX, COUNT };
struct Setting {
    FilterSlotSettings p;
    double cutoff = 76, mix = 1;
    bool held = true, patched = false;
};

struct Channel {
    VoiceFilter classic;
    FilterModel other;
    Exotic exotic;
    int mode = -1;
    Channel() { prepare(48000); }
    void prepare(double rate) {
        classic.Prepare(rate);
        other.Prepare(rate);
        exotic.prepare(rate);
        reset();
    }
    void reset() {
        classic.Reset();
        other.Reset();
        exotic.reset();
        mode = -1;
    }
    double tick(double x, const Setting& s) {
        const auto& p = s.p;
        if (mode != p.mode) {
            mode = p.mode;
            classic.Reset();
            if(mode>=kFilterModeCount){exotic.reset();other.Reset();}
            else other.Select(mode);
        }
        double y;
        if(mode>=kFilterModeCount){
            y=exotic.tick(x,s.cutoff,p,s.held,s.patched);
        } else if (mode <= kClassicDiode) {
#ifdef _WIN32
            classic.SetModulatedResonance(mode, s.cutoff, p.resonance);
#else
            classic.SetParams(mode, s.cutoff, std::lround(p.resonance));
#endif
            y = classic.Process(FilterModel::Drive(x, p.drive));
        } else {
            y = other.Process(x, s.cutoff, p, s.held);
        }
        if (!std::isfinite(y)) {
            reset();
            y = 0;
        }
        return x + s.mix * (y - x);
    }
};
}
