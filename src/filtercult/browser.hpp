#pragma once

std::string cutoffText(float hz,bool notes){
    if(!std::isfinite(hz)||hz<=0.f)hz=18.f;
    if(!notes)return hz>=1000?string::f("%.2f kHz",hz/1000):string::f("%.1f Hz",hz);
    static const char* names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    double pitch=69+12*std::log2(hz/440.);
    int midi=std::lround(pitch), cents=std::lround(100*(pitch-midi));
    int note=((midi%12)+12)%12;
    int oct=int(std::floor(midi/12.0))-1;
    return string::f("%s%d  %+d ct",names[note],oct,cents);
}

struct UnitsButton:widget::OpaqueWidget {
    FilterCult* m=nullptr;
    bool hover=false;
    UnitsButton(){box.size={110,22};}
    void onEnter(const EnterEvent&) override {hover=true;}
    void onLeave(const LeaveEvent&) override {hover=false;}
    void onButton(const ButtonEvent& e) override {
        if(m&&e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS){
            m->notes=!m->notes.load();
            e.consume(this);
        }else OpaqueWidget::onButton(e);
    }
    void drawLayer(const DrawArgs& args,int layer) override {
        if(layer==1&&hover)line(args.vg,15,21,105,21,accent(m,true),.8);
    }
};

#include "display.hpp"

// Grouping is independent of the stored TYPE indices and CV order.
struct Family {const char* title; std::vector<int> modes;};
const Family families[]={
    {"Classic",{kClassicLow12,kClassicLow24,kClassicHigh12,kClassicBand12,kClassicDiode}},
    {"Modern lowpass",{kModernLow6,kModernLow12,kModernLow24,kModernLow36,kModernLow48}},
    {"Modern highpass",{
        kModernHigh6,kModernHigh12,kModernHigh24,kModernHigh36,kModernHigh48}},
    {"Modern bandpass",{kModernBand12,kModernBand24,kModernBand36,kModernBand48}},
    {"Modern notch",{
        kModernNotch12,kModernNotch24,kModernNotch36,kModernNotch48}},
    {"Banks & dual cut",{kPeakBank,kBandBank,kNotchBank,kDualCut}},
    {"Phase & diffusion",{kPhaseNotches,kPhaseDiffuse,kDiffusionResonator}},
    {"Vowels",{kVowel,kVowelXY}},
    {"Precision",{kPrecisionLow,kPrecisionHigh,kPrecisionBand,kPrecisionNotch}},
    {"Feedback drive",{kFeedbackAsymmetric,kFeedbackHard,kFeedbackSoft,kFeedbackTape,kFeedbackBright}},
    {"Comb & sampling",{kCombLow,kCombHigh,kCombBand,kCombFeedForward,kSampleHold}},
    {"Analog",{kTransistorLadder,kAnalogCascade12,kAnalogCascade24,kJh2040,kAcidDiode,kNjm2069Low24}},
    {"Driven & variable",{kDrivenLow,kDrivenHigh,kVariableMorph,kVariableBand}},
    {"Gates",{kGateLow,kGateAmp,kGateCombined}},
    {"Circuit styles",{K35,Wasp,Steiner}},
    {"Resonators",{Dispersive,Modal,Pluck}},
    {"Experimental",{ShiftFeedback,Freeze,DynamicNotch,Chaos,Fractal,Sideband}}
};

void selectFilter(FilterCult* m,int mode){
    if(!m)return;
    auto q=m->getParamQuantity(TYPE);
    if(q->getValue()==mode)return;
    auto change=new history::ParamChange;
    change->name="select filter";
    change->moduleId=m->id;change->paramId=TYPE;
    change->oldValue=q->getValue();change->newValue=mode;
    q->setValue(mode);
    APP->history->push(change);
}
struct FilterBrowser:widget::OpaqueWidget {
    static constexpr int count=std::size(families);
    static constexpr float width=446,height=394,split=166,top=55,row=19.5;
    int64_t id;
    int group=0;
    bool useDefaults=false;
    Display reference;
    Vec origin,mouse{-1,-1};
    float scale=1;
    FilterCult* target(){
        auto m=APP->engine->getModule(id);
        return dynamic_cast<FilterCult*>(m);
    }
    int indexOf(int family,int mode){
        const auto& modes=families[family].modes;
        auto found=std::find(modes.begin(),modes.end(),mode);
        return found==modes.end()?-1:int(found-modes.begin());
    }
    explicit FilterBrowser(FilterCult* m):id(m->id){
        for(int i=0;i<count;i++)if(indexOf(i,std::lround(m->params[TYPE].getValue()))>=0)group=i;
    }
    void step() override {
        auto w=APP->scene->rack->getModule(id);
        if(!w||!target()){requestDelete();return;}
        box.size=parent->box.size;
        scale=std::clamp(std::min((box.size.x-16)/width,(box.size.y-16)/height),.1f,1.f);
        Vec p=w->getAbsoluteOffset({0,0}),end=w->getAbsoluteOffset(w->box.size);
        float right=box.size.x-end.x, left=p.x;
        float x=right>=width*scale+16||right>=left?end.x+8:left-8-width*scale;
        origin.x=std::clamp(x,8.f,std::max(8.f,box.size.x-width*scale-8));
        origin.y=std::clamp(p.y,8.f,std::max(8.f,box.size.y-height*scale-8));
        OpaqueWidget::step();
    }
    void select(int idx){
        selectFilter(target(),families[group].modes.at(idx));
    }
    Vec localPos(Vec p){return p.minus(origin).div(scale);}
    bool passThrough(Vec pos){
        auto p=localPos(pos);
        if(p.x>=0&&p.x<width&&p.y>=0&&p.y<height)return false;
        auto w=APP->scene->rack->getModule(id);
        if(!w)return false;
        auto a=w->getAbsoluteOffset({0,0}),b=w->getAbsoluteOffset(w->box.size);
        auto local=pos.minus(a).div(w->getAbsoluteZoom());
        if(local.x>=189&&local.x<=261&&local.y>=51&&local.y<=73)return false;
        return pos.x>=a.x&&pos.y>=a.y+42*w->getAbsoluteZoom()&&pos.x<b.x&&pos.y<b.y;
    }
    void onHover(const HoverEvent& e) override {
        mouse=localPos(e.pos);
        if(!passThrough(e.pos))e.consume(this);
    }
    void onButton(const ButtonEvent& e) override {
        if(passThrough(e.pos)){
            auto w=APP->scene->rack->getModule(id);
            Vec pos=e.pos.minus(w->getAbsoluteOffset({0,0})).div(w->getAbsoluteZoom());
            if(pos.minus({103,282}).norm()>14)return;
        }
        e.consume(this);
        if(e.action!=GLFW_PRESS)return;
        auto p=localPos(e.pos);
        if(p.x<0||p.y<0||p.x>=width||p.y>=height||(p.x>width-36&&p.y<36)){
            requestDelete();return;
        }
        if(e.button!=GLFW_MOUSE_BUTTON_LEFT||p.y<top)return;
        if(p.x>=split+14&&p.x<width-14&&p.y>=197&&p.y<221){
            useDefaults=p.x>=(split+width)/2;
            return;
        }
        int idx=int((p.y-top)/row);
        if(p.x<split){if(idx<count)group=idx;}
        else if(idx<int(families[group].modes.size()))select(idx);
    }
    void onHoverKey(const HoverKeyEvent& e) override {
        auto m=target();
        if(!m)return;
        if(e.key==GLFW_KEY_ESCAPE){requestDelete();e.consume(this);return;}
        if(e.key!=GLFW_KEY_UP&&e.key!=GLFW_KEY_DOWN&&e.key!=GLFW_KEY_LEFT&&e.key!=GLFW_KEY_RIGHT){
            OpaqueWidget::onHoverKey(e);return;
        }
        e.consume(this);
        if(e.action==GLFW_RELEASE)return;
        if(e.key==GLFW_KEY_LEFT||e.key==GLFW_KEY_RIGHT)
            group=(group+count+(e.key==GLFW_KEY_LEFT?-1:1))%count;
        else {
            int idx=indexOf(group,std::lround(m->params[TYPE].getValue()));
            int n=families[group].modes.size();
            select(idx<0?(e.key==GLFW_KEY_UP?n-1:0):(idx+n+(e.key==GLFW_KEY_UP?-1:1))%n);
        }
    }
    void draw(const DrawArgs& args) override {
        auto m=target();
        if(!m)return;
        auto g=args.vg;
        int mode=std::lround(m->params[TYPE].getValue());
        int live=std::lround(m->shown(TYPE));
        auto hot=accent(m,true),fg=rgb(0xeeeeec),dim=rgb(0xa6a6a9),edge=rgb(0x424245);
        auto rect=[&](float x,float y,float w,float h,NVGcolor c,float radius=0.f){
            nvgBeginPath(g);nvgRoundedRect(g,x,y,w,h,radius);nvgFillColor(g,c);nvgFill(g);
        };
        nvgSave(g);
        nvgTranslate(g,origin.x,origin.y);nvgScale(g,scale,scale);
        rect(-3,1,width+6,height+6,rgb(0,70),9);
        rect(-1,-1,width+2,height+2,edge,7);
        rect(0,0,width,height,rgb(0x19191b),6);
        rect(1,1,width-2,33,rgb(0x252527),5);
        label(g,14,17,"FILTER CULT",fg,12,NVG_ALIGN_LEFT);
        label(g,split+14,17,"Filter browser",dim,12,NVG_ALIGN_LEFT);
        auto close=mouse.x>width-36&&mouse.x<width&&mouse.y>0&&mouse.y<36?hot:fg;
        line(g,width-23,12,width-13,22,close,1.5);
        line(g,width-23,22,width-13,12,close,1.5);
        label(g,14,45,"GROUP",dim,10,NVG_ALIGN_LEFT,true);
        label(g,split+14,45,"FILTER",dim,10,NVG_ALIGN_LEFT,true);
        line(g,split,34,split,height-1,edge);
        auto drawRow=[&](float x,float w,int i,bool active){
            float y=top+row*i;
            bool over=mouse.x>=x&&mouse.x<x+w&&mouse.y>=y&&mouse.y<y+row;
            if(active||over)rect(x+5,y+1,w-10,row-2,active?nvgLerpRGBA(rgb(0x1d1d1f),hot,.18):rgb(0x303033),4);
            if(active)rect(x+5,y+5,2,row-10,hot,1);
            return y+row*.5f;
        };
        for(int i=0;i<count;i++){
            float y=drawRow(0,split,i,i==group);
            label(g,14,y,families[i].title,i==group?hot:fg,12,NVG_ALIGN_LEFT);
            label(g,split-14,y,std::to_string(families[i].modes.size()),dim,11,NVG_ALIGN_RIGHT,true);
        }
        const auto& modes=families[group].modes;
        for(int i=0;i<int(modes.size());i++){
            int k=modes[i];
            float y=drawRow(split,width-split,i,k==mode);
            label(g,split+14,y,string::f("%02d",k+1),dim,11,NVG_ALIGN_LEFT,true);
            label(g,split+40,y,modeName(k),k==mode?hot:fg,12,NVG_ALIGN_LEFT);
            if(k==live)circle(g,width-17,y,3,hot);
        }
        float mid=(split+width)*.5f;
        rect(split+14,197,width-split-28,24,rgb(0x101011),5);
        for(int i=0;i<2;i++){
            float x=i?mid:split+14;
            bool active=useDefaults==bool(i);
            if(active)rect(x+1,198,mid-split-16,22,nvgLerpRGBA(rgb(0x202021),hot,.22),4);
            label(g,x+(mid-split-14)*.5f,209,i?"Default":"Current",active?hot:fg,12);
        }
        auto w=APP->scene->rack->getModule(id);
        auto d=w?w->getFirstDescendantOfType<Display>():nullptr;
        if(useDefaults){
            float v[COUNT];
            std::copy_n(defaults,COUNT,v);
            v[TYPE]=live;
            reference.update(v,true);
            d=&reference;
        }
        if(d){
            float x=split+14,y=226,h=84,b=width-x-14;
            rect(x,y,b,h,rgb(0x10100e),4);
            for(int j=1;j<=3;j++)line(g,x,y+j*h/4,x+b,y+j*h/4,rgb(0x313132),.6);
            for(int f:{20,100,1000,10000,20000}){
                float xx=x+b*log10f(f/20.f)/3;
                line(g,xx,y,xx,y+h,rgb(0x313132),.6);
                label(g,xx,319,f>=1000?std::to_string(f/1000)+"k":std::to_string(f),dim,9,NVG_ALIGN_CENTER,true);
            }
            if(!useDefaults)d->drawVoices(g,x,y+3,b,h-6);
            if(!d->summed){
                nvgBeginPath(g);
                for(int j=0;j<=Display::W;j++){
                    float value=y+h-3-d->traces[2+d->front][j]*(h-6)/104;
                    if(j)nvgLineTo(g,x+b*j/Display::W,value);else nvgMoveTo(g,x,value);
                }
                nvgStrokeWidth(g,1.5);nvgStrokeColor(g,useDefaults?hot:d->voiceColor(d->front));nvgStroke(g);
            }
        }
        line(g,split+14,330,width-14,330,edge);
        label(g,split+14,349,"TYPE",dim,10,NVG_ALIGN_LEFT,true);
        label(g,split+56,349,modeName(mode),fg,12,NVG_ALIGN_LEFT);
        circle(g,split+17,371,3,hot);
        label(g,split+26,371,"LIVE",dim,10,NVG_ALIGN_LEFT,true);
        label(g,split+56,371,modeName(live),hot,12,NVG_ALIGN_LEFT);
        nvgRestore(g);
    }
};

void openBrowser(FilterCult* m){
    if(!m)return;
    for(auto* child:APP->scene->children){
        if(auto* existing=dynamic_cast<FilterBrowser*>(child)){
            if(existing->id==m->id)return;
        }
    }
    APP->scene->addChild(new FilterBrowser(m));
}
