#pragma once
#include <rack.hpp>

namespace signalcult {
inline NVGcolor rgb(int c,int a=255){return nvgRGBA(c>>16,c>>8,c,a);}
inline NVGcolor ink(){return rgb(rack::settings::preferDarkPanels?0xefefed:0x252525);}
inline NVGcolor paletteColor(int index,bool glass){
    static constexpr int palette[][2]={{0xff5b53,0xac2524},{0xffd714,0x7c5c00},{0x47d56b,0x117237},{0x6491ff,0x264dbc},{0x20e6c1,0x007062},{0xe36cf4,0x902e9f}};
    index=rack::math::clamp(index,0,5);
    return rgb(palette[index][!glass&&!rack::settings::preferDarkPanels]);
}
inline void circle(NVGcontext* g,float x,float y,float r,NVGcolor c){
    nvgBeginPath(g);nvgCircle(g,x,y,r);nvgFillColor(g,c);nvgFill(g);
}
}
