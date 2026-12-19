#pragma once
#include <rack.hpp>
#include <mutex>
namespace plates {
using namespace rack;
struct Plate : Module {
    std::mutex guard;
    std::string name;
    int accent = -1;
    int size = 0;
    float angles[4];
    std::atomic<uint32_t> revision{1};
    Plate() {
        config(0, 0, 0, 0);
        for (auto& a : angles) a = random::uniform() * 1.5707963f;
    }
    json_t* dataToJson() override {
        std::lock_guard<std::mutex> lock(guard);
        auto* data = json_object();
        json_object_set_new(data, "name", json_string(name.c_str()));
        json_object_set_new(data, "accent", json_integer(accent));
        json_object_set_new(data, "size", json_integer(size));
        auto* screws = json_array();
        for (float a : angles) json_array_append_new(screws, json_real(a));
        json_object_set_new(data, "screws", screws);
        return data;
    }
    void dataFromJson(json_t* data) override {
        {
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
        revision.fetch_add(1, std::memory_order_release);
    }
};
inline NVGcolor rgb(int c) { return nvgRGB(c >> 16, c >> 8, c); }
inline Plate* findPlate(int64_t id) {
    return id >= 0 ? dynamic_cast<Plate*>(APP->engine->getModule(id)) : nullptr;
}
struct PlateAction : history::ModuleAction {
    enum class Prop { Name, Accent, Size };
    Prop prop = Prop::Name;
    std::string beforeName, afterName;
    int beforeInt = 0, afterInt = 0;
    void apply(bool useAfter) {
        if (auto* p = findPlate(moduleId)) {
            {
                std::lock_guard<std::mutex> lock(p->guard);
                if (prop == Prop::Name) p->name = useAfter ? afterName : beforeName;
                else if (prop == Prop::Accent) p->accent = useAfter ? afterInt : beforeInt;
                else p->size = useAfter ? afterInt : beforeInt;
            }
            p->revision.fetch_add(1, std::memory_order_release);
        }
    }
    void undo() override { apply(false); }
    void redo() override { apply(true); }
};
inline void commitPlateName(Plate* p, const std::string& before, const std::string& after) {
    if (!p || before == after || !APP || !APP->history) return;
    auto* act = new PlateAction;
    act->name = "rename plate";
    act->moduleId = p->id;
    act->prop = PlateAction::Prop::Name;
    act->beforeName = before;
    act->afterName = after;
    APP->history->push(act);
}
inline void commitPlateInt(Plate* p, PlateAction::Prop prop, const std::string& label, int before, int after) {
    if (!p || before == after || !APP || !APP->history) return;
    auto* act = new PlateAction;
    act->name = label;
    act->moduleId = p->id;
    act->prop = prop;
    act->beforeInt = before;
    act->afterInt = after;
    APP->history->push(act);
}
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
        float screwAngles[4]={0.f, .3f, .6f, .9f};
        int plateAccent=-1;
        int plateSize=0;
        std::string text="FELT PIANO";
        if(plate) {
            std::lock_guard<std::mutex> lock(plate->guard);
            for(int i=0;i<4;i++) screwAngles[i]=plate->angles[i];
            plateAccent=plate->accent;
            plateSize=plate->size;
            text=plate->name;
        }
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
            nvgRotate(vg,screwAngles[i]);
            nvgBeginPath(vg); nvgMoveTo(vg,-3.6,0); nvgLineTo(vg,3.6,0);
            nvgMoveTo(vg,0,-3.6); nvgLineTo(vg,0,3.6);
            nvgStrokeWidth(vg,1.3); nvgStrokeColor(vg,rgb(0x1a1a1b)); nvgStroke(vg);
            nvgRestore(vg);
        }
        int accent=plateAccent>=0 ? plateAccent : (dark?0x007062:0x20e6c1);
        const float cx=30;
        const float top=46;
        const float bottom=351;
        const float inset=16;
        fill(6,top,60-12,bottom-top,5,dark?0xf3f3f0:0x242425);
        for(float y : {top+inset,bottom-inset}) fill(cx-12,y-1.5,24,3,0,accent);
        static const std::string fontPath=asset::plugin(pluginInstance,"res/brand/Oxanium-SemiBold.ttf");
        auto font=APP->window->loadFont(fontPath);
        if(!font) return;
        nvgSave(vg);
        nvgFontFaceId(vg,font->handle);
        nvgTextAlign(vg,NVG_ALIGN_CENTER|NVG_ALIGN_MIDDLE);
        nvgFillColor(vg,rgb(dark?0xefefed:0x252525));
        nvgFontSize(vg,10); nvgText(vg,cx,368,"plate",nullptr);
        for(char& c:text) if(c>='a' && c<='z') c-=32;
        nvgTranslate(vg,cx,(top+bottom)/2);
        nvgRotate(vg,-1.5707963f);
        nvgFillColor(vg,rgb(dark?0x252525:0xefefed));
        float size=plateSize ? plateSize : 26;
        nvgFontSize(vg,size);
        nvgTextLetterSpacing(vg,size*.045f);
        float available=bottom-top-2*inset-16;
        float width=nvgTextBounds(vg,0,0,text.c_str(),nullptr,nullptr);
        if(width>available) nvgScale(vg,available/width,available/width);
        nvgText(vg,0,0,text.c_str(),nullptr);
        nvgRestore(vg);
    }
};
struct FaceBuffer : widget::FramebufferWidget {
    Plate* plate = nullptr;
    bool lastDark = false;
    uint32_t lastRevision = 0;
    void step() override {
        bool dark = settings::preferDarkPanels;
        uint32_t rev = plate ? plate->revision.load(std::memory_order_acquire) : 1;
        if (dark != lastDark || rev != lastRevision) {
            lastDark = dark;
            lastRevision = rev;
            setDirty();
        }
        FramebufferWidget::step();
    }
};
struct Field : ui::TextField {
    int64_t moduleId=-1;
    bool color;
    bool focus;
    bool initializing=true;
    bool edited=false;
    std::string initialName;
    int initialAccent=-1;
    Field(Plate* p,bool color=false,bool focus=false):moduleId(p?p->id:-1),color(color),focus(focus) {
        box.size.x=205;
        placeholder=color?"Custom #RRGGBB":"Row name";
        std::string initialText;
        bool hasPlate=false;
        if(p) {
            std::lock_guard<std::mutex> lock(p->guard);
            if(!color) {
                initialName=p->name;
                initialText=p->name;
            } else {
                initialAccent=p->accent;
                initialText=p->accent<0?"":string::f("#%06X",p->accent);
            }
            hasPlate=true;
        }
        if(hasPlate) setText(initialText);
        initializing=false;
        selectAll();
    }
    ~Field() override { finishEdit(); }
    void finishEdit() {
        if(!edited) return;
        edited=false;
        if(auto* p=findPlate(moduleId)) {
            if(!color) {
                std::string afterName;
                {
                    std::lock_guard<std::mutex> lock(p->guard);
                    afterName=p->name;
                }
                commitPlateName(p, initialName, afterName);
            } else {
                int afterAccent=-1;
                {
                    std::lock_guard<std::mutex> lock(p->guard);
                    afterAccent=p->accent;
                }
                commitPlateInt(p, PlateAction::Prop::Accent, "change plate accent", initialAccent, afterAccent);
            }
        }
    }
    void chooseAccent(int colorValue) {
        // Finalize typed text before the preset records its own history entry.
        finishEdit();
        if(auto* p=findPlate(moduleId)) {
            int before;
            {
                std::lock_guard<std::mutex> lock(p->guard);
                before=p->accent;
                p->accent=colorValue;
            }
            p->revision.fetch_add(1, std::memory_order_release);
            commitPlateInt(p, PlateAction::Prop::Accent, "change plate accent", before, colorValue);
            initialAccent=colorValue;
            initializing=true;
            setText(colorValue<0?"":string::f("#%06X",colorValue));
            initializing=false;
        }
    }
    void step() override {
        TextField::step();
        if(focus) { APP->event->setSelectedWidget(this); focus=false; }
    }
    void onChange(const ChangeEvent& e) override {
        TextField::onChange(e);
        if(initializing) return;
        auto* p=findPlate(moduleId);
        if(!p) return;
        bool changed=false;
        {
            std::lock_guard<std::mutex> lock(p->guard);
            if(!color) {
                p->name=text;
                changed=true;
            } else if(text.empty()) {
                p->accent=-1;
                changed=true;
            } else {
                auto hex=text.substr(text.size() && text[0]=='#'?1:0);
                if(hex.size()==6 && hex.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos) {
                    p->accent=std::stoi(hex,nullptr,16);
                    changed=true;
                }
            }
        }
        if(changed) {
            edited=true;
            p->revision.fetch_add(1, std::memory_order_release);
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
        auto* fb=new FaceBuffer;
        fb->plate=m;
        face=new Face(m);
        fb->addChild(face);
        addChild(fb);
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
        int64_t id=p->id;
        menu->addChild(new ui::MenuSeparator);
        menu->addChild(createMenuLabel("Row name"));
        menu->addChild(new Field(p));
        menu->addChild(createSubmenuItem("Font size","",[id](ui::Menu* sub){
            for(int size:{0,12,16,20,24,28,32})
                sub->addChild(createCheckMenuItem(size?std::to_string(size):"Auto","",
                    [id,size]{
                        auto* m=findPlate(id);
                        if(!m) return false;
                        std::lock_guard<std::mutex> lock(m->guard);
                        return m->size==size;
                    },
                    [id,size]{
                        if(auto* m=findPlate(id)){
                            int before=0;
                            {
                                std::lock_guard<std::mutex> lock(m->guard);
                                before=m->size;
                                m->size=size;
                            }
                            m->revision.fetch_add(1, std::memory_order_release);
                            commitPlateInt(m, PlateAction::Prop::Size, "change plate size", before, size);
                        }
                    }));
        }));
        menu->addChild(createMenuItem("Select row","",[id]{
            auto* r=APP->scene->rack;
            auto* self=r->getModule(id);
            if(!self) return;
            auto modules=r->getModules();
            float end=std::numeric_limits<float>::max();
            for(auto* w:modules) {
                if(std::abs(w->box.pos.y-self->box.pos.y)<1.f && w->box.pos.x>self->box.pos.x &&
                   w->model && w->model->slug=="Plate" && w->model->plugin &&
                   (w->model->plugin->slug=="SignalCultAudio" || w->model->plugin->slug=="SignalCultVideo"))
                    end=std::min(end,w->box.pos.x);
            }
            r->deselectAll();
            for(auto* w:modules)
                if(std::abs(w->box.pos.y-self->box.pos.y)<1.f && w->box.pos.x>=self->box.pos.x && w->box.pos.x<end)
                    r->select(w);
        }));
        menu->addChild(createSubmenuItem("Jump to","",[](ui::Menu* sub){
            auto modules=APP->scene->rack->getModules();
            std::sort(modules.begin(),modules.end(),[](ModuleWidget* a,ModuleWidget* b){
                return std::abs(a->box.pos.y-b->box.pos.y)<1.f?a->box.pos.x<b->box.pos.x:a->box.pos.y<b->box.pos.y;
            });
            for(auto* w:modules) {
                if(!w->module || !w->model || w->model->slug!="Plate" || !w->model->plugin) continue;
                auto slug=w->model->plugin->slug;
                if(slug!="SignalCultAudio" && slug!="SignalCultVideo") continue;
                auto* data=w->module->dataToJson();
                auto* label=json_string_value(json_object_get(data,"name"));
                std::string name=label && *label?label:"Untitled";
                json_decref(data);
                auto targetId=w->module->id;
                sub->addChild(createMenuItem(name,slug=="SignalCultVideo"?"Video":"Audio",[targetId]{
                    if(auto* target=APP->scene->rack->getModule(targetId)){
                        auto* scroll=APP->scene->rackScroll;
                        auto view=scroll->box.size.div(scroll->getZoom());
                        scroll->setGridOffset(target->box.pos.minus(app::RACK_OFFSET).minus(Vec(15,(view.y-380)/2)).div(app::RACK_GRID_SIZE));
                    }
                }));
            }
        }));
        menu->addChild(createSubmenuItem("Accent","",[id](ui::Menu* sub){
            auto* m=findPlate(id);
            if(!m) return;
            auto* field=new Field(m,true);
            const int colors[]={-1,0x20e6c1,0xe5334b,0x6491ff,0xffb18a,0xffd714,0x57d9ef,0xadadaf};
            const char* names[]={"Default","Turquoise","Red","Blue","Peach","Yellow","Cyan","Grey"};
            for(int i=0;i<8;i++){
                int color=colors[i];
                sub->addChild(createCheckMenuItem(names[i],"",
                    [id,color]{
                        auto* m=findPlate(id);
                        if(!m) return false;
                        std::lock_guard<std::mutex> lock(m->guard);
                        return m->accent==color;
                    },
                    [field,color]{ field->chooseAccent(color); }));
            }
            sub->addChild(field);
        }));
    }
};
}
