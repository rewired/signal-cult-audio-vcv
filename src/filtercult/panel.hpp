using signalcult::rgb;
using signalcult::ink;
using signalcult::circle;
int accentIndex(FilterCult* m){
    return m?std::clamp(int(m->params[COLOR].getValue()),0,5):0;
}
int voiceAccentIndex(FilterCult* m,int ch){
    if(!ch)return accentIndex(m);
    // Order the other five accents by contrast with the selected base.
    static constexpr int order[6][5]={
        {4,1,5,3,2},{3,5,4,0,2},{5,1,3,0,4},
        {1,4,0,5,2},{0,1,5,3,2},{2,1,4,0,3}
    };
    return order[accentIndex(m)][(ch-1)%5];
}
using signalcult::paletteColor;
NVGcolor accent(FilterCult* m,bool glass=false){
    return paletteColor(accentIndex(m),glass);
}
void line(NVGcontext* g,float x,float y,float u,float v,NVGcolor c,float w=1){
    nvgBeginPath(g);nvgMoveTo(g,x,y);nvgLineTo(g,u,v);nvgStrokeColor(g,c);nvgStrokeWidth(g,w);nvgStroke(g);
}
void label(NVGcontext* g,float x,float y,std::string_view s,NVGcolor c,float sz=10,int align=NVG_ALIGN_CENTER,bool mono=false){
    static const std::string monoPath=asset::system("res/fonts/ShareTechMono-Regular.ttf");
    auto f=mono?APP->window->loadFont(monoPath):APP->window->uiFont;
    if(!f)return;
    nvgFontFaceId(g,f->handle);nvgFontSize(g,sz);nvgTextAlign(g,align|NVG_ALIGN_MIDDLE);
    nvgFillColor(g,c);nvgText(g,x,y,s.data(),s.data()+s.size());
}
constexpr float sweep=2.55f;
float angle(float v){return (v*2-1)*sweep;}
#include "browser.hpp"
struct BrowseButton:widget::OpaqueWidget {
    FilterCult* m=nullptr;
    bool hovered=false;
    int direction=0;
    BrowseButton(){box.size={72,21};}
    void onEnter(const EnterEvent&) override {hovered=true;}
    void onLeave(const LeaveEvent&) override {hovered=false;}
    void onButton(const ButtonEvent& e) override {
        if(e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS){
            e.consume(this);
            if(!direction)openBrowser(m);
            else if(m){
                int current=std::lround(m->params[TYPE].getValue());
                selectFilter(m,(current+direction+ModeCount)%ModeCount);
            }
        }else OpaqueWidget::onButton(e);
    }
    void drawLayer(const DrawArgs& args,int layer) override {
        if(layer!=1)return;
        auto g=args.vg;
        auto color=accent(m,true);
        nvgBeginPath(g);
        if(direction){
            nvgSave(g);nvgScale(g,22.f/18,22.f/18);
            if(hovered){
                nvgRoundedRect(g,0,0,18,18,3);
                nvgFillColor(g,nvgLerpRGBA(rgb(0x19191a),color,.24f));nvgFill(g);
                nvgBeginPath(g);
            }
            nvgMoveTo(g,9+3*direction,9);
            nvgLineTo(g,9-3*direction,4.5f);
            nvgLineTo(g,9-3*direction,13.5f);
            nvgClosePath(g);nvgFillColor(g,color);nvgFill(g);nvgRestore(g);
            return;
        }
        nvgRoundedRect(g,.5f,.5f,71,20,3);
        nvgFillColor(g,nvgLerpRGBA(rgb(0x19191a),color,hovered?.24f:.07f));
        nvgFill(g);
        nvgStrokeWidth(g,.75f);
        nvgStrokeColor(g,nvgLerpRGBA(rgb(0x383838),color,hovered?1.f:.55f));
        nvgStroke(g);
        label(g,36,10.5,"change type",color,11,NVG_ALIGN_CENTER,true);
    }
};
struct Dial:app::Knob {
    void onAction(const ActionEvent&) override {
        if(paramId==TYPE)openBrowser(static_cast<FilterCult*>(module));
    }
    Dial(){box.size={27,27}; minAngle=-sweep;maxAngle=sweep;}
    void draw(const DrawArgs& args) override {
        auto g=args.vg;
        float v=module?getParamQuantity()->getScaledValue():defaults[paramId]/(paramId==TYPE?ModeCount-1:1);
        circle(g,13.5,14.6,13,rgb(0,90));
        circle(g,13.5,13.5,13,rgb(0x101011));
        circle(g,13.5,13,11.9,rgb(0x555559));
        circle(g,13.5,13.8,11.3,rgb(0x29292c));
        line(g,13.5+4*sin(angle(v)),13.5-4*cos(angle(v)),13.5+11.8*sin(angle(v)),13.5-11.8*cos(angle(v)),rgb(0xfafaf8),2.1);
    }
};
struct Ring:app::Knob {
    // Hit-test the rendered sectors, including radially staggered points.
    struct Target {Vec center; float radius; int sector,parts,ch;};
    std::array<Target,16> targets{};
    int targetCount=0,lastHit=-1,doubleHit=-1;
    Ring(){box.size={44,44};forceLinear=true;}
    void onButton(const ButtonEvent& e) override {
        auto m=static_cast<FilterCult*>(module);
        if(m&&m->voices.load()>1&&e.action==GLFW_PRESS){
            int hit=-1;
            float best=100;
            for(int j=0;j<targetCount;j++){
                auto& t=targets[j];
                auto delta=e.pos.minus(t.center);
                float distance=delta.norm();
                if(distance>t.radius+1.5f||distance>=best)continue;
                double turn=(std::atan2(delta.y,delta.x)+M_PI_2)/(2*M_PI);
                int sector=int((turn-std::floor(turn))*t.parts);
                if(sector!=t.sector)continue;
                hit=t.ch;best=distance;
            }
            if(e.button==GLFW_MOUSE_BUTTON_LEFT){
                doubleHit=hit==lastHit?hit:-1;
                lastHit=hit;
            }
            if(hit>=0&&e.button==GLFW_MOUSE_BUTTON_RIGHT&&(e.mods&GLFW_MOD_CONTROL)){
                m->toggleVisibility(hit,e.mods&GLFW_MOD_ALT);
                e.consume(this);return;
            }
        }
        Knob::onButton(e);
    }
    void onDoubleClick(const DoubleClickEvent& e) override {
        auto m=static_cast<FilterCult*>(module);
        if(m&&m->voices.load()>1&&doubleHit>=0){
            m->visualSolo(doubleHit);
            e.consume(this);
        }else Knob::onDoubleClick(e);
    }
    void draw(const DrawArgs& args) override {
        auto m=static_cast<FilterCult*>(module);
        int i=paramId-COUNT;
        auto g=args.vg;
        targetCount=0;
        bool cv=m&&m->inputs[i].isConnected();
        bool pitch=m&&i==CUT&&m->inputs[NOTE].isConnected();
        auto col=accent(m);
        auto arc=[&](float lo,float hi,NVGcolor c){
            nvgBeginPath(g);nvgArc(g,22,22,18,angle(lo)-M_PI_2,angle(hi)-M_PI_2,NVG_CW);
            nvgStrokeWidth(g,3.3);nvgStrokeColor(g,c);nvgStroke(g);
        };
        arc(0,1,nvgLerpRGBA(rgb(settings::preferDarkPanels?0x303030:0x777777),col,cv?.14f:0));
        if(!cv&&!pitch)return;
        float span=i==TYPE?ModeCount-1:1;
        if(cv){
            float base=m->params[i].getValue()/span, depth=m->params[paramId].getValue();
            if(depth!=0)arc(std::max(0.f,base-fabsf(depth)),std::min(1.f,base+fabsf(depth)),nvgLerpRGBA(col,rgb(0),.18));
            label(g,22,38,depth<0?"-":"+",col,8);
        }
        int count=m->voices.load(std::memory_order_acquire);
        int selected=m->selected.load();
        bool sum=count>1&&selected<0;
        unsigned hidden=count>1?m->hidden.load():0;
        struct Point {float pos; int channel;};
        std::array<Point,16> dots;
        int n=0;
        for(int ch=0;ch<count;ch++){
            if(hidden&(1u<<ch))continue;
            if(sum?!m->view[ch].visible.load(std::memory_order_acquire):ch!=std::max(0,selected))continue;
            float v=m->view[ch].values[i].load(std::memory_order_relaxed);
            dots[n++]={angle((i==TYPE?roundf(v):v)/span),ch};
        }
        std::sort(dots.begin(),dots.begin()+n,[](const Point& a,const Point& b){
            return a.pos==b.pos?a.channel<b.channel:a.pos<b.pos;
        });
        // Keep equal values at the same angle. Stagger close neighbours radially.
        float previous=-10,offset=0;
        for(int first=0;first<n;){
            int end=first+1;
            float a=dots[first].pos;
            while(end<n&&dots[end].pos-a<.001f)++end;
            bool closePrev=a-previous<.27f;
            bool closeNext=end<n&&dots[end].pos-a<.27f;
            offset=closePrev?-offset:(closeNext?-1.8f:0.f);
            previous=a;
            float x=22+(18+offset)*sin(a),y=22-(18+offset)*cos(a);
            float radius=closePrev||closeNext?1.65f:(end-first>1?3.05f:2.1f);
            for(int j=first;j<end;j++)
                targets[targetCount++]={{x,y},radius,j-first,end-first,dots[j].channel};
            auto color=[&](int j){return paletteColor(voiceAccentIndex(m,dots[j].channel),true);};
            auto glow=color(first);
            glow.a=settings::preferDarkPanels?.23f:.13f;
            circle(g,x,y,radius+2.3f,glow);
            circle(g,x,y,radius+.55f,rgb(0x141414));
            if(end==first+1){
                circle(g,x,y,radius,color(first));
            }else{
                float step=2*M_PI/(end-first);
                for(int j=first;j<end;j++){
                    float start=-M_PI_2+(j-first)*step;
                    nvgBeginPath(g);nvgMoveTo(g,x,y);
                    nvgArc(g,x,y,radius,start,start+step,NVG_CW);
                    nvgClosePath(g);nvgFillColor(g,color(j));nvgFill(g);
                }
            }
            first=end;
        }
    }
};


struct Print:widget::TransparentWidget {
    FilterCult* m=nullptr;
    std::shared_ptr<window::Svg> light=window::Svg::load(asset::plugin(pluginInstance,"res/brand/signal-cult-light.svg"));
    std::shared_ptr<window::Svg> dark=window::Svg::load(asset::plugin(pluginInstance,"res/brand/signal-cult-dark.svg"));
    void draw(const DrawArgs& args) override {
        auto g=args.vg;
        for(int i=0;i<4;i++){
            nvgSave(g);nvgTranslate(g,i%2?442.5:7.5,i>1?372.5:7.5);
            circle(g,0,0,6,rgb(0x101010));circle(g,0,-.4,5.3,rgb(0x969698));circle(g,0,.4,4.7,rgb(0x666669));
            nvgRotate(g,(m?m->angles[i]:i*17)*.0174533f);
            line(g,-3.6,0,3.6,0,rgb(0x1a1a1b),1.3);line(g,0,-3.6,0,3.6,rgb(0x1a1a1b),1.3);nvgRestore(g);
        }
        auto mark=settings::preferDarkPanels?dark:light;
        if(mark){
            nvgSave(g);nvgTranslate(g,20,6);float scale=30/mark->getSize().y;nvgScale(g,scale,scale);
            mark->draw(g);nvgRestore(g);
        }
        auto font=APP->window->loadFont(asset::plugin(pluginInstance,"res/brand/Oxanium-SemiBold.ttf"));
        nvgSave(g);
        nvgFontFaceId(g,(font?font:APP->window->uiFont)->handle);nvgFontSize(g,15);nvgTextLetterSpacing(g,.8);
        nvgTextAlign(g,NVG_ALIGN_LEFT|NVG_ALIGN_MIDDLE);nvgFillColor(g,ink());nvgText(g,56,22,"filter cult",nullptr);
        nvgTextLetterSpacing(g,1.1);label(g,225,368,"SIGNAL CULT AUDIO",ink(),8);
        nvgRestore(g);
        label(g,25,260,"NOTE",ink(),9);
        label(g,25,315,"GATE",ink(),9);
        for(int j=0;j<2;j++){
            label(g,60,260+j*55,j?"IN R":"IN L",ink(),9);
            label(g,424,260+j*55,j?"OUT R":"OUT L",settings::preferDarkPanels?rgb(0x252525):rgb(0xefefed),9);
        }
        int mode=m?std::lround(m->shown(TYPE)):7;
        for(int i=0;i<COUNT;i++){
            float x=103+i*46;
            const char* names[]={"TYPE","CUTOFF","RES","DRIVE","SHAPE","DETAIL","MIX"};
            bool aux=i==SHAPE||i==DETAIL;
            auto s=aux?extra(mode,i):"";
            auto c=ink();
            if(aux&&s.empty())c.a=.5;
            label(g,x,256,names[i],c,10);
            if(s=="Pre / Post Filter"||s=="LP / Notch / HP"){
                label(g,x,309,s=="Pre / Post Filter"?"Pre / Post":"LP / Notch",c,8.5);
                label(g,x,318,s=="Pre / Post Filter"?"Filter":"/ HP",c,8.5);
            }else label(g,x,314,i==CUT?"1 V/OCT":aux?(s.empty()?"-":s):names[i],c,s.size()>8?8:9);
        }
    }
};
struct FilterWidget:ModuleWidget {
    FilterWidget(FilterCult* m){
        setModule(m);
        setPanel(createPanel(asset::plugin(pluginInstance,"res/FilterCult.svg"),asset::plugin(pluginInstance,"res/FilterCult-dark.svg")));
        auto print=new Print;print->m=m;print->box.size=box.size;addChild(print);
        auto browse=createWidgetCentered<BrowseButton>({225,62});browse->m=m;addChild(browse);
        for(int dir:{-1,1}){
            auto arrow=createWidget<BrowseButton>({214.f+49*dir,51});
            arrow->box.size={22,22};arrow->direction=dir;arrow->m=m;addChild(arrow);
        }
        auto display=new Display;display->m=m;display->box.pos={10,46};display->box.size={430,201};addChild(display);
        for(int ch=0;ch<16;ch++){
            auto dot=new VoiceDot;dot->display=display;dot->ch=ch;addChild(dot);
        }
        auto sum=createWidgetCentered<SumButton>({108,86});sum->m=m;addChild(sum);
        auto curve=createWidget<CurveDrag>({20,101});curve->display=display;addChild(curve);
        auto units=createWidget<UnitsButton>({325,49});units->m=m;addChild(units);
        for(int i=0;i<COUNT;i++){
            float x=103+i*46;
            addParam(createParamCentered<Ring>({x,282},m,COUNT+i));
            auto dial=createParamCentered<Dial>({x,282},m,i);
            if(i==TYPE){dial->snap=true;dial->smooth=false;}
            addParam(dial);
            addInput(createInputCentered<PJ301MPort>({x,337},m,i));
        }
        addInput(createInputCentered<PJ301MPort>({25,282},m,NOTE));
        addInput(createInputCentered<PJ301MPort>({25,337},m,GATE));
        for(int i=0;i<2;i++){
            addInput(createInputCentered<PJ301MPort>({60,282.f+55*i},m,LEFT+i));
            addOutput(createOutputCentered<PJ301MPort>({424,282.f+55*i},m,i));
        }
    }
    void appendContextMenu(Menu* menu) override {
        auto m=static_cast<FilterCult*>(module);
        if(!m)return;
        int64_t modId=m->id;
        menu->addChild(new MenuSeparator);
        for(int id:{int(TYPE),COLOR}){
            auto q=static_cast<engine::SwitchQuantity*>(m->getParamQuantity(id));
            menu->addChild(createIndexSubmenuItem(q->name,q->labels,
                [modId,id](){
                    auto* mod=APP->engine->getModule(modId);
                    return mod?size_t(mod->getParamQuantity(id)->getValue()):0;
                },
                [modId,id](size_t i){
                    auto* mod=dynamic_cast<FilterCult*>(APP->engine->getModule(modId));
                    if(!mod)return;
                    if(id==TYPE){selectFilter(mod,int(i));return;}
                    auto* pq=mod->getParamQuantity(id);
                    float before=pq->getValue();
                    if(before==float(i))return;
                    auto* h=new history::ParamChange;
                    h->name="change accent color";
                    h->moduleId=modId;h->paramId=id;
                    h->oldValue=before;h->newValue=float(i);
                    pq->setValue(float(i));
                    APP->history->push(h);
                }));
        }
    }
};
