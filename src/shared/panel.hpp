#pragma once
#include <sc/ui.hpp>

namespace signalcult {
inline NVGcolor rgb(int c, int a = 255) {
    return sc::rgbHex(c, static_cast<unsigned char>(a));
}
inline NVGcolor ink() { return sc::surfacePalette().panelInk; }
inline NVGcolor paletteColor(int index, bool glass) {
    const size_t idx = static_cast<size_t>(rack::math::clamp(index, 0, 5));
    return sc::accentColor(idx, glass || rack::settings::preferDarkPanels);
}
inline void circle(NVGcontext* g, float x, float y, float r, NVGcolor c) {
    nvgBeginPath(g);
    nvgCircle(g, x, y, r);
    nvgFillColor(g, c);
    nvgFill(g);
}
} // namespace signalcult
