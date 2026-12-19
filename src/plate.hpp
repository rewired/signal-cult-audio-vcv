#pragma once
#include <rack.hpp>
#include <mutex>
namespace {
namespace plates {
using namespace rack;
struct Plate : Module {
    std::mutex guard;
    std::string name;
    int accent = -1;
    int size = 0;
    float angles[4];
    Plate() {
        config(0, 0, 0, 0);
        for (auto& a : angles) a = random::uniform() * 1.5707963f;
    }
    json_t* dataToJson() override {
        std::lock_guard<std::mutex> lock(guard);
        auto* data = json_pack("{s:s,s:i,s:i}", "name", name.c_str(), "accent", accent,
                               "size", size);
        auto* screws = json_array();
        for (float a : angles) json_array_append_new(screws, json_real(a));
        json_object_set_new(data, "screws", screws);
        return data;
    }
    void dataFromJson(json_t* data) override {
        std::lock_guard<std::mutex> lock(guard);
        auto* text = json_string_value(json_object_get(data, "name"));
        name = text ? text : "";
        auto* color = json_object_get(data, "accent");
        accent = json_is_integer(color) ? math::clamp(int(json_integer_value(color)), -1, 0xffffff) : -1;
        size = math::clamp(int(json_integer_value(json_object_get(data,"size"))), 0, 32);
        auto* screws = json_object_get(data, "screws");
        if (json_array_size(screws)==4)
            for (int i=0;i<4;i++) angles[i]=json_number_value(json_array_get(screws,i));
    }
};
inline NVGcolor rgb(int c) { return nvgRGB(c >> 16, c >> 8, c); }
struct Face : widget::TransparentWidget {
    Plate* plate;
    std::shared_ptr<window::Svg> logos[2];
    explicit Face(Plate* p) : plate(p) {
        box.size = Vec(60,380);
        for (int i=0;i<2;++i)
            logos[i]=window::Svg::load(asset::plugin(pluginInstance, i ? "res/brand/signal-cult-dark.svg" : "res/brand/signal-cult-light.svg"));
    }
    void draw(const DrawArgs& args) override {
        auto* vg=args.vg;
        bool dark=settings::preferDarkPanels;
        auto fill=[&](float x,float y,float w,float h,float r,int color) {
            nvgBeginPath(vg); nvgRoundedRect(vg,x,y,w,h,r);
            nvgFillColor(vg,rgb(color)); nvgFill(vg);
        };
        auto* mark=logos[dark].get();
        if(mark) {
            nvgSave(vg);
            float side=30.f;
            nvgTranslate(vg,(60-side)/2,6);
            float scale=side/mark->getSize().y;
            nvgScale(vg,scale,scale); mark->draw(vg); nvgRestore(vg);
        }
        for(int i=0;i<4;i++) {
            nvgSave(vg); nvgTranslate(vg,i%2?60-7.5:7.5,i>1?372.5:7.5);
            for(int j=0;j<3;j++) {
                nvgBeginPath(vg); nvgCircle(vg,0,j==0?0:j==1?-.4:.4,j==0?6:j==1?5.3:4.7);
                nvgFillColor(vg,rgb(j==0?0x101010:j==1?0x969698:0x666669)); nvgFill(vg);
            }
            nvgRotate(vg,plate?plate->angles[i]:i*.3f);
            nvgBeginPath(vg); nvgMoveTo(vg,-3.6,0); nvgLineTo(vg,3.6,0);
            nvgMoveTo(vg,0,-3.6); nvgLineTo(vg,0,3.6);
            nvgStrokeWidth(vg,1.3); nvgStrokeColor(vg,rgb(0x1a1a1b)); nvgStroke(vg);
            nvgRestore(vg);
        }
        int accent=plate && plate->accent>=0 ? plate->accent : (dark?0x007062:0x20e6c1);
        const float cx=30;
        const float top=46;
        const float bottom=351;
        const bool horizontal=bottom-top<120;
        const float inset=16;
        fill(6,top,60-12,bottom-top,5,dark?0xf3f3f0:0x242425);
        for(float y : {top+inset,bottom-inset}) fill(cx-12,y-1.5,24,3,0,accent);
        auto font=APP->window->loadFont(asset::plugin(pluginInstance,"res/brand/Oxanium-SemiBold.ttf"));
        if(!font) return;
        nvgSave(vg);
        nvgFontFaceId(vg,font->handle);
        nvgTextAlign(vg,NVG_ALIGN_CENTER|NVG_ALIGN_MIDDLE);
        nvgFillColor(vg,rgb(dark?0xefefed:0x252525));
        nvgFontSize(vg,10); nvgText(vg,cx,368,"plate",nullptr);
        std::string text=plate ? plate->name : "FELT PIANO";
        for(char& c:text) if(c>='a' && c<='z') c-=32;
        nvgTranslate(vg,cx,(top+bottom)/2);
        if(!horizontal) nvgRotate(vg,-1.5707963f);
        nvgFillColor(vg,rgb(dark?0x252525:0xefefed));
        float size=plate && plate->size ? plate->size : 26;
        nvgFontSize(vg,size);
        nvgTextLetterSpacing(vg,size*.045f);
        float available=horizontal?60-22:bottom-top-2*inset-16;
        float width=nvgTextBounds(vg,0,0,text.c_str(),nullptr,nullptr);
        if(width>available) nvgScale(vg,available/width,available/width);
        nvgText(vg,0,0,text.c_str(),nullptr);
        nvgRestore(vg);
    }
};
struct Field : ui::TextField {
    Plate* p;
    bool color;
    bool focus;
    Field(Plate* p,bool color=false,bool focus=false):p(p),color(color),focus(focus) {
        box.size.x=205;
        placeholder=color?"Custom #RRGGBB":"Row name";
        setText(color ? (p->accent<0?"":string::f("#%06X",p->accent)) : p->name);
        selectAll();
    }
    void step() override {
        TextField::step();
        if(focus) { APP->event->setSelectedWidget(this); focus=false; }
    }
    void onChange(const ChangeEvent& e) override {
        TextField::onChange(e);
        std::lock_guard<std::mutex> lock(p->guard);
        if(!color) p->name=text;
        else {
            auto hex=text.substr(text.size() && text[0]=='#'?1:0);
            if(hex.size()==6 && hex.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos)
                p->accent=std::stoi(hex,nullptr,16);
        }
    }
    void onAction(const ActionEvent& e) override {
        if(auto* overlay=getAncestorOfType<ui::MenuOverlay>()) overlay->requestDelete();
    }
};
struct Panel : ModuleWidget {
    Face* face;
    explicit Panel(Plate* m) {
        setModule(m);
        setPanel(createPanel(asset::plugin(pluginInstance,"res/Plate.svg"),asset::plugin(pluginInstance,"res/Plate-dark.svg")));
        face=new Face(m);
        addChild(face);
    }
    void onDoubleClick(const DoubleClickEvent& e) override {
        if(!face->plate) return;
        auto* menu=createMenu();
        menu->addChild(new Field(face->plate,false,true));
        e.consume(this);
    }
    void appendContextMenu(ui::Menu* menu) override {
        auto* p=face->plate;
        if(!p) return;
        menu->addChild(new ui::MenuSeparator);
        menu->addChild(createMenuLabel("Row name"));
        menu->addChild(new Field(p));
        menu->addChild(createSubmenuItem("Font size","",[p](ui::Menu* sub){
            for(int size:{0,12,16,20,24,28,32})
                sub->addChild(createCheckMenuItem(size?std::to_string(size):"Auto","",
                    [=]{return p->size==size;},[=]{std::lock_guard<std::mutex> lock(p->guard); p->size=size;}));
        }));
        menu->addChild(createMenuItem("Select row","",[this]{
            auto* r=APP->scene->rack;
            auto modules=r->getModules();
            float end=std::numeric_limits<float>::max();
            for(auto* w:modules)
                if(w->box.pos.y==box.pos.y && w->box.pos.x>box.pos.x && w->model->slug=="Plate")
                    end=std::min(end,w->box.pos.x);
            r->deselectAll();
            for(auto* w:modules)
                if(w->box.pos.y==box.pos.y && w->box.pos.x>=box.pos.x && w->box.pos.x<end) r->select(w);
        }));
        menu->addChild(createSubmenuItem("Jump to","",[](ui::Menu* sub){
            auto modules=APP->scene->rack->getModules();
            std::sort(modules.begin(),modules.end(),[](ModuleWidget* a,ModuleWidget* b){
                return a->box.pos.y==b->box.pos.y?a->box.pos.x<b->box.pos.x:a->box.pos.y<b->box.pos.y;
            });
            for(auto* w:modules) {
                if(w->model->slug!="Plate") continue;
                auto slug=w->model->plugin->slug;
                if(slug!="SignalCultAudio" && slug!="SignalCultVideo") continue;
                auto* data=w->module->dataToJson();
                auto* label=json_string_value(json_object_get(data,"name"));
                std::string name=label && *label?label:"Untitled";
                json_decref(data);
                auto id=w->module->id;
                sub->addChild(createMenuItem(name,slug=="SignalCultVideo"?"Video":"Audio",[id]{
                    if(auto* target=APP->scene->rack->getModule(id)){
                        auto* scroll=APP->scene->rackScroll;
                        auto view=scroll->box.size.div(scroll->getZoom());
                        scroll->setGridOffset(target->box.pos.minus(app::RACK_OFFSET).minus(Vec(15,(view.y-380)/2)).div(app::RACK_GRID_SIZE));
                    }
                }));
            }
        }));
        menu->addChild(createSubmenuItem("Accent","",[p](ui::Menu* sub){
            const int colors[]={-1,0x20e6c1,0xe5334b,0x6491ff,0xffb18a,0xffd714,0x57d9ef,0xadadaf};
            const char* names[]={"Default","Turquoise","Red","Blue","Peach","Yellow","Cyan","Grey"};
            for(int i=0;i<8;i++){
                int color=colors[i];
                sub->addChild(createCheckMenuItem(names[i],"",[=]{return p->accent==color;},[=]{std::lock_guard<std::mutex> lock(p->guard); p->accent=color;}));
            }
            sub->addChild(new Field(p,true));
        }));
    }
};
}
}
