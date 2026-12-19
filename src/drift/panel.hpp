#pragma once
#include <cstring>
namespace panel {
constexpr float headerLabelSize = 8.5f;
constexpr float parameterLabelSize = 9.5f;
using signalcult::circle;
using signalcult::ink;
using signalcult::rgb;
inline Drift* findDrift(int64_t id) {
    return id >= 0 ? dynamic_cast<Drift*>(APP->engine->getModule(id)) : nullptr;
}
NVGcolor accent(Drift* m, bool glass = false) {
    return signalcult::paletteColor(m ? m->val(Color) : 4, glass);
}
void rect(NVGcontext* g, float x, float y, float w, float h, NVGcolor c, float r = 0) {
    nvgBeginPath(g);
    nvgRoundedRect(g, x, y, w, h, r);
    nvgFillColor(g, c);
    nvgFill(g);
}
void label(NVGcontext* g, float x, float y, std::string_view s, NVGcolor color, float size = 11,
           int align = NVG_ALIGN_CENTER, bool mono = false) {
    static const std::string monoPath = asset::system("res/fonts/ShareTechMono-Regular.ttf");
    auto f = mono ? APP->window->loadFont(monoPath) : APP->window->uiFont;
    if (!f)
        return;
    nvgFontFaceId(g, f->handle);
    nvgFontSize(g, size);
    nvgTextAlign(g, align | NVG_ALIGN_MIDDLE);
    nvgFillColor(g, color);
    nvgText(g, x, y, s.data(), s.data() + s.size());
}
struct Field : app::Knob {
    int control = -1;
    std::string title;
    Field() {
        smooth = false;
        forceLinear = true;
    }
    void step() override {
        if (module && control >= 0)
            paramId = trackParamId(static_cast<Drift*>(module)->val(Selected), control);
        Knob::step();
    }
    void onAction(const ActionEvent&) override {
        if (!module)
            return;
        std::vector<std::string> options;
        if (control == Rate)
            options.assign(ratios, ratios + 29);
        if (control == Direction)
            options.assign(walks, walks + 15);
        if (paramId == Root)
            options.assign(keys, keys + 12);
        if (paramId == Scale)
            options.assign(modes, modes + 14);
        if (control == Follow || paramId == Target) {
            options.push_back(control == Follow ? "Off" : "Poly");
            for (int i = 1; i <= 8; i++)
                options.push_back("Track " + std::to_string(i));
        }
        if (options.empty())
            return;
        auto menu = createMenu();
        auto m = static_cast<Drift*>(module);
        int64_t id = m->id;
        int param = paramId;
        int sel = m->val(Selected);
        for (int i = 0; i < int(options.size()); i++)
            menu->addChild(createCheckMenuItem(
                options[i], "",
                [id, param, i]() {
                    auto* d = findDrift(id);
                    return d && d->val(param) == i;
                },
                [id, param, i]() {
                    auto* d = findDrift(id);
                    if (!d)
                        return;
                    auto h = new history::ParamChange;
                    h->name = "change setting";
                    h->moduleId = d->id;
                    h->paramId = param;
                    h->oldValue = d->val(param);
                    h->newValue = i;
                    d->params[param].setValue(i);
                    APP->history->push(h);
                },
                control == Follow && i == sel + 1));
    }
    void draw(const DrawArgs& args) override {
        auto g = args.vg;
        auto m = static_cast<Drift*>(module);
        int t = m ? m->val(Selected) : 0;
        int x = m                   ? m->val(paramId)
                : control >= 0      ? spec[control].initial
                : paramId == Bpm    ? 120
                : paramId == Target ? 1
                                    : 0;
        std::string s = std::to_string(x);
        if (control == Direction)
            s = walks[x];
        if (control == Rate)
            s = ratios[x];
        if (control == Follow)
            s = x ? "TRACK " + s : "Off";
        if (control == Seed) {
            if (!m)
                s = "73";
            else if (m->view[t].pending >= 0)
                s = ">" + std::to_string(m->view[t].pending.load());
        }
        if (paramId == Root)
            s = keys[m ? m->liveRoot.load() : x];
        if (paramId == Weight && m)
            s = std::to_string(m->liveWeight.load());
        if (control == Humanize && m)
            s = std::to_string(m->view[t].humanize.load());
        if (control == Octave && m)
            s = std::to_string(m->view[t].oct.load());
        if (paramId == Scale)
            s = modes[x];
        if (paramId == Target && !x)
            s = "Poly";
        if (paramId == Bpm && m && m->patched(0))
            s = "EXT";
        float w = box.size.x;
        if (control >= 0) {
            label(g, 9, 10, title, ink(), parameterLabelSize, NVG_ALIGN_LEFT);
            label(g, 7, 25, s, accent(m), (control == Seed && s.size() > 6) || s.size() > 8 ? 11 : 13,
                  NVG_ALIGN_LEFT, true);
        } else {
            rect(g, 0, 1, w, 18, rgb(0x10100e), 3);
            if (paramId == Bpm && s != "EXT") {
                label(g, 15, 10, "BPM", accent(m, true), 10, NVG_ALIGN_CENTER, true);
                static const std::string dsegPath = asset::system("res/fonts/DSEG7ClassicMini-Regular.ttf");
                auto font = APP->window->loadFont(dsegPath);
                if (font) {
                    nvgFontFaceId(g, font->handle);
                    nvgFontSize(g, 15);
                    nvgText(g, 44, 10, s.c_str(), nullptr);
                }
            } else
                label(g, w / 2, 10, title + s, accent(m, true), 12, NVG_ALIGN_CENTER, true);
        }
    }
};
struct RegisterField : app::Knob {
    bool upper = false;
    RegisterField() {
        smooth = false;
        forceLinear = true;
    }
    void step() override {
        if (module)
            paramId = (upper ? RangeHigh : RangeLow) + static_cast<Drift*>(module)->val(Selected);
        Knob::step();
    }
    void draw(const DrawArgs& args) override {
        auto m = static_cast<Drift*>(module);
        auto g = args.vg;
        int t = m ? m->val(Selected) : 0;
        int lo = m ? m->val(RangeLow + t) : -120, hi = m ? m->val(RangeHigh + t) : 120;
        bool open = upper ? hi == 120 : lo == -120;
        label(g, 21, 9, upper ? "HIGH" : "LOW", ink(), headerLabelSize);
        rect(g, 0, 16, 42, 19, rgb(0x10100e), 3);
        auto color = lo > hi ? rgb(0xff5b53) : open ? rgb(0xb9b9ba) : accent(m, true);
        label(g, 21, 25, open ? "Open" : registerName(upper ? hi : lo), color, 12, NVG_ALIGN_CENTER, true);
    }
};
struct Dial : app::Knob {
    int c = 0;
    bool depth = false;
    Dial() {
        smooth = false;
        box.size = {32, 32};
    }
    void step() override {
        if (module)
            paramId = trackParamId(static_cast<Drift*>(module)->val(Selected), c + (depth ? Count : 0));
        Knob::step();
    }
    void onHover(const HoverEvent& e) override {
        if (module && !APP->event->getDraggedWidget()) {
            depth = e.pos.minus(Vec(16, 16)).norm() > 10;
            paramId = trackParamId(static_cast<Drift*>(module)->val(Selected), c + (depth ? Count : 0));
        }
        Knob::onHover(e);
    }
    void onButton(const ButtonEvent& e) override {
        if (module && e.action == GLFW_PRESS) {
            depth = e.pos.minus(Vec(16, 16)).norm() > 10;
            paramId = trackParamId(static_cast<Drift*>(module)->val(Selected), c + (depth ? Count : 0));
        }
        Knob::onButton(e);
    }
    void onDragEnd(const DragEndEvent& e) override {
        Knob::onDragEnd(e);
        depth = false;
    }
    void onLeave(const LeaveEvent& e) override {
        Knob::onLeave(e);
        if (!APP->event->getDraggedWidget())
            depth = false;
    }
    void draw(const DrawArgs& args) override {
        auto g = args.vg;
        auto m = static_cast<Drift*>(module);
        int t = m ? m->val(Selected) : 0;
        bool active = m && m->patched(5 + c) && (!m->val(Target) || m->val(Target) == t + 1);
        auto s = spec[c];
        int x = m ? m->val(trackParamId(t, c)) : s.initial;
        int d = m ? m->val(trackParamId(t, Count + c)) : 100;
        int live = active ? m->view[t].live[c].load() : x;
        float base = float(x - s.lo) / (s.hi - s.lo);
        auto angle = [](float u) { return -4.08f + clamp(u, 0.f, 1.f) * 5.02f; };
        auto arc = [&](float a, float b, NVGcolor col) {
            if (b - a < .001f)
                return;
            nvgBeginPath(g);
            nvgArc(g, 16, 16, 13, angle(a), angle(b), NVG_CW);
            nvgStrokeColor(g, col);
            nvgStrokeWidth(g, 3);
            nvgStroke(g);
        };
        auto color = accent(m);
        arc(0, 1,
            nvgLerpRGBA(rgb(settings::preferDarkPanels ? 0x303030 : 0x777777), color, active ? .14f : 0));
        if (active || depth) {
            float amount = d * .01f;
            float lo = s.lo < 0 ? -std::abs(amount) * .5f : std::min(amount, 0.f);
            float hi = s.lo < 0 ? std::abs(amount) * .5f : std::max(amount, 0.f);
            arc(std::max(0.f, base + lo), std::min(1.f, base + hi), nvgLerpRGBA(color, rgb(0), .18f));
        }
        circle(g, 16, 16, 10, rgb(0x080808));
        circle(g, 16, 15.5, 9, rgb(0x414143));
        nvgSave(g);
        nvgTranslate(g, 16, 16);
        nvgRotate(g, angle(base));
        rect(g, 1, -1, 8, 2, rgb(0xffffff), 1);
        nvgRestore(g);
        if (active) {
            float a = angle(float(live - s.lo) / (s.hi - s.lo)), u = 16 + 13 * cosf(a), v = 16 + 13 * sinf(a);
            circle(g, u, v, 5, nvgTransRGBA(color, settings::preferDarkPanels ? 65 : 32));
            circle(g, u, v, 2.7, rgb(0x10100e));
            circle(g, u, v, 2, nvgLerpRGBA(accent(m, true), rgb(0xffffff), .32f));
        }
        label(g, 34, 10, panelNames[c], ink(), parameterLabelSize, NVG_ALIGN_LEFT);
        label(g, 34, 23, depth ? "CV " + std::to_string(d) : std::to_string(live),
              active || depth ? color : ink(), 11, NVG_ALIGN_LEFT, true);
    }
};
#include "editor.hpp"
struct Lane : widget::OpaqueWidget {
    Drift* m = nullptr;
    int t = 0;
    void onButton(const ButtonEvent& e) override {
        if (m && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
            int i = e.pos.x >= 213 ? Solo : e.pos.x >= 193 ? trackParamId(t, Mute) : Selected;
            if (i == Selected && m->val(Selected) == t) {
                setValue(m, Page, 1);
                e.consume(this);
                return;
            }
            int x = i == Solo ? (m->val(i) == t + 1 ? 0 : t + 1) : i == Selected ? t : !m->val(i);
            auto h = new history::ParamChange;
            h->name = "edit lane";
            h->moduleId = m->id;
            h->paramId = i;
            h->oldValue = m->val(i);
            h->newValue = x;
            m->params[i].setValue(x);
            APP->history->push(h);
            e.consume(this);
        } else
            OpaqueWidget::onButton(e);
    }
    void draw(const DrawArgs& args) override {
        if (m && m->val(Page) > 0)
            return;
        auto g = args.vg;
        auto col = accent(m, true);
        auto white = rgb(0xf3f3f0);
        bool focus = m ? m->val(Selected) == t : t == 0;
        bool muted = m && m->val(trackParamId(t, Mute)), solo = m && m->val(Solo) == t + 1;
        bool dim = muted || (m && (m->view[t].sleeping || (m->val(Solo) && !solo)));
        if (focus) {
            rect(g, 1, 1, 235, 36, nvgTransRGBA(col, 29), 4);
            rect(g, 1, 5, 3, 28, col, 1);
        }
        if (t)
            rect(g, 7, 0, 223, .5, rgb(0x363638));
        label(g, 15, 17, std::to_string(t + 1), focus ? col : white, 15, NVG_ALIGN_CENTER, true);
        int follow = m ? m->val(trackParamId(t, Follow)) : 0;
        if (m && m->val(extra(t, Protect)))
            rect(g, 10, 5, 10, 2, col);
        if (follow)
            label(g, 15, 29, "<" + std::to_string(follow), col, 9, NVG_ALIGN_CENTER, true);
        int n = std::clamp(m ? m->view[t].n.load() : 16, 1, 64), head = m ? m->view[t].head.load() : t + 2;
        int job = m ? m->val(Ensemble + t) : 0;
        if (job)
            label(g, 46, 9, jobs[job], dim ? rgb(0x909095) : white, 9, NVG_ALIGN_CENTER, true);
        float dx = (job ? 125.f : 163.f) / n;
        for (int j = 0; j < n; j++) {
            int semi = m ? m->view[t].notes[j].load() : int(mix(j + t * 101) % 25) - 12;
            float x = (job ? 64 : 26) + j * dx, w = dx * .8f;
            if (m && Cell::unpack(m->pattern[t].cell[j]).pitch)
                rect(g, x, 32, w, 2, white);
            if (j == head)
                rect(g, x, 4, w, 30, nvgTransRGBA(col, 64), 1);
            float y = semi == 999 ? 29 : 19 - std::tanh(semi / 15.f) * 14;
            auto color = j == head ? white : nvgTransRGBA(col, dim ? 43 : focus ? 240 : 162);
            rect(g, x, y, w, semi == 999 ? 1 : 3, color, 1);
            if (semi != 999)
                rect(g, x, y + 3, w, std::max(0.f, 30 - y), nvgTransRGBA(col, dim ? 10 : 38));
        }
        for (int j = 0; j < 2; j++) {
            bool on = j ? solo : muted;
            circle(g, 203 + j * 20, 19, 8.5, on ? col : rgb(0x303032));
            label(g, 203 + j * 20, 19, j ? "S" : "M", on ? rgb(0x10100e) : white, 10);
        }
        if (m && m->view[t].pending >= 0)
            circle(g, 22, 6, 2, col);
        if ((m && m->view[t].gate) || (!m && t % 2 == 0))
            circle(g, 232, 19, 2, col);
    }
};
struct KeyButton : app::Switch {
    std::string name;
    void draw(const DrawArgs& args) override {
        auto m = static_cast<Drift*>(module);
        auto g = args.vg;
        bool on = m ? m->val(paramId) : paramId == Run;
        if (m && paramId == FillButton)
            on = m->filling;
        if (m && paramId == Hold)
            on = m->frozen;
        if (m && paramId == Roll)
            on = m->view[m->val(Selected)].pending >= 0;
        circle(g, 10, 10, 10, rgb(0x080808));
        circle(g, 10, 10, 8.5, on ? accent(m, true) : rgb(0x48484a));
        circle(g, 10, 10, 5.5, on ? accent(m, true) : rgb(0x343436));
        label(g, 10, paramId == Roll ? -4 : 29, name, ink(), headerLabelSize);
    }
};
// Keep physical grouping independent of port IDs for patch compatibility.
struct InputPlace {
    int id;
    float x, y;
    const char* label;
};
constexpr InputPlace inputPlaces[] = {
    {FillIn, 36, 15, "FILL IN"}, {0, 21, 82, "CLK IN"},        {1, 51, 82, "RST"},
    {3, 21, 125, "HOLD"},        {2, 51, 125, "ALL"},          {RootIn, 21, 198, "ROOT"},
    {ChordIn, 51, 198, "CHRD"},  {4, 21, 271, "SEED"},         {WeightIn, 51, 271, "WT"},
    {OctaveIn, 21, 314, "OCT"},  {HumanizeIn, 51, 314, "HMNZ"}};
// Position is independent of the IDs stored in patches and automation.
struct ButtonPlace {
    int id;
    float x, y;
    const char* label;
    bool momentary;
};
constexpr ButtonPlace buttons[] = {{Run, 187, 15, "RUN", false},   {Reset, 238, 15, "RST", true},
                                   {Hold, 289, 15, "HOLD", false}, {FillButton, 340, 15, "FILL", true},
                                   {All, 412, 15, "ALL", true},    {Roll, 520, 71, "ROLL", true}};
constexpr float outputX(int i) {
    return 595.f + 32 * i;
}
constexpr float clockOutX = 560.f;
struct Print : widget::TransparentWidget {
    std::shared_ptr<window::Svg> light =
        window::Svg::load(asset::plugin(pluginInstance, "res/brand/signal-cult-light.svg"));
    std::shared_ptr<window::Svg> dark =
        window::Svg::load(asset::plugin(pluginInstance, "res/brand/signal-cult-dark.svg"));
    void drawBrand(NVGcontext* g, NVGcolor color) {
        auto mark = settings::preferDarkPanels ? dark : light;
        auto logo = [&](float x, float y, float height) {
            if (!mark)
                return;
            float scale = height / mark->getSize().y;
            nvgSave(g);
            nvgTranslate(g, x, y - height / 2);
            nvgScale(g, scale, scale);
            mark->draw(g);
            nvgRestore(g);
        };
        nvgSave(g);
        logo(76, 21, 30);
        static const std::string oxaniumPath = asset::plugin(pluginInstance, "res/brand/Oxanium-SemiBold.ttf");
        auto font = APP->window->loadFont(oxaniumPath);
        nvgFontFaceId(g, (font ? font : APP->window->uiFont)->handle);
        nvgFontSize(g, 12.2f);
        nvgTextLetterSpacing(g, .8f);
        nvgTextAlign(g, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
        nvgFillColor(g, color);
        nvgText(g, 111, 25.3f, "drift", nullptr);
        logo(589, 368, 16);
        static const std::string nunitoPath = asset::system("res/fonts/Nunito-Bold.ttf");
        font = APP->window->loadFont(nunitoPath);
        nvgFontFaceId(g, (font ? font : APP->window->uiFont)->handle);
        nvgFontSize(g, 8);
        nvgTextLetterSpacing(g, 1.1f);
        nvgTextAlign(g, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        nvgFillColor(g, ink());
        nvgText(g, 607, 368, "SIGNAL CULT AUDIO", nullptr);
        nvgRestore(g);
    }
    Drift* m = nullptr;
    void draw(const DrawArgs& args) override {
        auto g = args.vg;
        for (int i = 0; i < 4; i++) {
            nvgSave(g);
            nvgTranslate(g, i % 2 ? box.size.x - 7.5 : 7.5, i > 1 ? 372.5 : 7.5);
            circle(g, 0, 0, 6, rgb(0x101010));
            circle(g, 0, -.4, 5.3, rgb(0x969698));
            circle(g, 0, .4, 4.7, rgb(0x666669));
            nvgRotate(g, (m ? m->angles[i] : i * 17) * .0174533f);
            rect(g, -3.6, -.65, 7.2, 1.3, rgb(0x1a1a1b));
            rect(g, -.65, -3.6, 1.3, 7.2, rgb(0x1a1a1b));
            nvgRestore(g);
        }
        auto color = accent(m);
        drawBrand(g, color);
        label(g, 36, 57, "SYNC", ink(), headerLabelSize);
        label(g, 36, 173, "KEY", ink(), headerLabelSize);
        label(g, 36, 246, "CV", ink(), headerLabelSize);
        for (auto p : inputPlaces) {
            const char* names[] = {"WT", "NRG", "TNS", "MTF", "SCN"};
            label(g, p.x, p.y + 19, m && p.id == WeightIn ? names[m->val(MacroInput)] : p.label, ink(),
                  headerLabelSize);
        }
        auto outInk = rgb(settings::preferDarkPanels ? 0x252525 : 0xefefed);
        label(g, clockOutX, 34, "CLK OUT", outInk, headerLabelSize);
        rect(g, 578, 9, .65, 336, nvgTransRGBA(outInk, 55));
        for (int t = 0; t < 8; t++) {
            label(g, clockOutX, 66 + 38 * t, string::f("%02d", t + 1), outInk, 11, NVG_ALIGN_CENTER, true);
            rect(g, 547, 47 + 38 * t, 190, .6, nvgTransRGBA(outInk, 40));
        }
        const char* outs[] = {"V/OCT", "GATE", "DRIFT", "EOS", "VEL"};
        for (int i = 0; i < 5; i++) {
            nvgSave(g);
            nvgTranslate(g, outputX(i) - 6, 37);
            nvgRotate(g, nvgDegToRad(-45.f));
            label(g, 0, 0, outs[i], outInk, headerLabelSize, NVG_ALIGN_LEFT);
            nvgRestore(g);
        }
        label(g, 659, 10,
              m && m->val(Poly) ? "OUTPUTS  /  x" + std::to_string(1 << m->val(Poly)) : "OUTPUTS  /  MONO",
              outInk, headerLabelSize);
    }
};
struct PrintBuffer : widget::FramebufferWidget {
    Drift* m = nullptr;
    bool lastDark = false;
    int lastColor = -1, lastPoly = -1, lastMacro = -1;
    void step() override {
        bool dark = settings::preferDarkPanels;
        int color = m ? m->val(Color) : 4;
        int poly = m ? m->val(Poly) : 0;
        int macro = m ? m->val(MacroInput) : 0;
        if (dark != lastDark || color != lastColor || poly != lastPoly || macro != lastMacro) {
            lastDark = dark;
            lastColor = color;
            lastPoly = poly;
            lastMacro = macro;
            setDirty();
        }
        FramebufferWidget::step();
    }
};
} // namespace panel
struct DriftWidget : ModuleWidget {
    DriftWidget(Drift* m) {
        setModule(m);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/Drift.svg"),
                             asset::plugin(pluginInstance, "res/Drift-dark.svg")));
        auto fb = new panel::PrintBuffer;
        fb->m = m;
        auto print = new panel::Print;
        print->m = m;
        print->box.size = box.size;
        fb->addChild(print);
        addChild(fb);
        for (int i = 0; i < 2; i++) {
            auto bound = createParam<panel::RegisterField>({449.f + 44 * i, 2}, m, i ? RangeHigh : RangeLow);
            bound->upper = i;
            bound->box.size = {42, 37};
            addParam(bound);
        }
        for (auto p : panel::inputPlaces)
            addInput(createInputCentered<PJ301MPort>({p.x, p.y}, m, p.id));
        for (auto p : panel::buttons) {
            auto b = createParam<panel::KeyButton>({p.x - 10, p.y - 10}, m, p.id);
            b->box.size = {20, 20};
            b->momentary = p.momentary;
            b->name = p.label;
            addParam(b);
        }
        addOutput(createOutputCentered<PJ301MPort>({panel::clockOutX, 17}, m, 32));
        for (int t = 0; t < 8; t++) {
            float y = 66 + 38 * t;
            addInput(createInputCentered<PJ301MPort>({91, y}, m, 5 + t));
            auto dial = createParamCentered<panel::Dial>({122, y}, m, trackParamId(0, t));
            dial->c = t;
            addParam(dial);
            auto lane = new panel::Lane;
            lane->m = m;
            lane->t = t;
            lane->box = Rect(207, y - 19, 237, 38);
            addChild(lane);
            auto field = createParam<panel::Field>({449, y - 18}, m, trackParamId(0, Seed + t));
            field->box.size = {t == 0 ? 56.f : 86.f, 36};
            field->control = Seed + t;
            field->title = panelNames[Seed + t];
            addParam(field);
            for (int c = 0; c < 5; c++)
                addOutput(createOutputCentered<PJ301MPort>({panel::outputX(c), y}, m,
                                                           c == 4 ? VelOut + t : t * 4 + c));
        }
        auto field = [&](int i, float x, float w, std::string title) {
            auto f = createParam<panel::Field>({x + 60, 358}, m, i);
            f->title = title;
            f->box.size = {w, 20};
            addParam(f);
        };
        field(Target, 17, 60, "CV ");
        field(Bpm, 81, 66, "BPM ");
        field(Root, 151, 28, "");
        field(Scale, 183, 83, "");
        field(Weight, 270, 53, "WT ");
        auto tabs = new panel::Tabs;
        tabs->m = m;
        tabs->box = Rect(388, 358, 192, 20);
        addChild(tabs);
        auto editor = new panel::Editor;
        editor->m = m;
        editor->box = Rect(207, 47, 237, 304);
        editor->setVisible(false);
        addChild(editor);
    }
    void appendContextMenu(Menu* menu) override {
        auto m = static_cast<Drift*>(module);
        if (!m)
            return;
        int64_t modId = m->id;
        auto choice = [&](int i, std::string name, std::vector<std::string> labels) {
            menu->addChild(createIndexSubmenuItem(
                name, labels,
                [modId, i]() {
                    auto* d = panel::findDrift(modId);
                    return d ? d->val(i) : 0;
                },
                [modId, i, name](size_t x) {
                    auto* d = panel::findDrift(modId);
                    if (!d)
                        return;
                    int before = d->val(i);
                    if (before == int(x))
                        return;
                    auto h = new history::ParamChange;
                    h->name = "change " + name;
                    h->moduleId = d->id;
                    h->paramId = i;
                    h->oldValue = before;
                    h->newValue = x;
                    d->params[i].setValue(x);
                    APP->history->push(h);
                }));
        };
        menu->addChild(new MenuSeparator);
        menu->addChild(createMenuItem("Open visual manual", "",
                                      [url = m->model->getManualUrl()] { rack::system::openBrowser(url); }));
        menu->addChild(new MenuSeparator);
        choice(Color, "Accent color", {"Red", "Yellow", "Green", "Blue", "Turquoise", "Purple"});
        choice(Poly, "Output grouping", {"Mono", "Pairs", "Groups of four", "All on 8"});
        choice(Bipolar, "Drift range", {"0 to 10 V", "-5 to 5 V"});
        choice(StopClock, "Clock during freeze", {"Run", "Stop"});
        choice(VoiceLeading, "Chord voice leading", {"Direct", "Smooth"});
        choice(ChordTiming, "Chord input timing", {"Note", "Beat", "Bar"});
        choice(Scale, "Scale", {modes, modes + 14});
        int t = m->val(Selected);
        menu->addChild(
            createMenuLabel("Track " + std::to_string(t + 1) + " / " + jobs[m->val(Ensemble + t)]));
        auto pick = [modId](Menu* sub, int id, std::string name, std::vector<std::string> items) {
            sub->addChild(createIndexSubmenuItem(
                name, items,
                [modId, id]() {
                    auto* d = panel::findDrift(modId);
                    return d ? d->val(id) : 0;
                },
                [modId, id](size_t i) {
                    if (auto* d = panel::findDrift(modId))
                        panel::setValue(d, id, int(i));
                }));
        };
        auto slider = [modId](Menu* sub, int id) {
            auto* d = panel::findDrift(modId);
            if (!d)
                return;
            auto s = new ui::Slider;
            s->quantity = d->getParamQuantity(id);
            s->box.size.x = 290;
            sub->addChild(s);
        };
        menu->addChild(createSubmenuItem("Start from", "", [modId, t](Menu* sub) {
            auto* dm = panel::findDrift(modId);
            if (!dm)
                return;
            sub->addChild(createMenuLabel("Keeps written steps. Undo with Ctrl+Z."));
            bool locked = dm->val(extra(t, Protect));
            auto start = [=](std::string title, int job, int rate, int gate, int air, int memory, int arp) {
                sub->addChild(createMenuItem(
                    title, "",
                    [modId, t, job, rate, gate, air, memory, arp]() {
                        auto* d = panel::findDrift(modId);
                        if (!d)
                            return;
                        auto h = new history::ComplexAction;
                        h->name = "set Drift starting point";
                        auto change = [&](int id, int value) {
                            auto c = new history::ParamChange;
                            c->moduleId = d->id;
                            c->paramId = id;
                            c->oldValue = d->val(id);
                            c->newValue = value;
                            h->push(c);
                            d->params[id].setValue(value);
                        };
                        change(Ensemble + t, job);
                        change(trackParamId(t, Rate), rate);
                        change(trackParamId(t, Gate), gate);
                        change(Breath + t, air);
                        change(Memory + t, memory);
                        change(ArpMode + t, arp);
                        change(Dialogue + t, 0);
                        change(Journey + t, 0);
                        change(Colour + t, 0);
                        APP->history->push(h);
                    },
                    locked));
            };
            start("Steady bass", 1, 17, 60, 0, 0, 0);
            start("Returning lead", 2, 17, 72, 20, 65, 0);
            start("Sparse counter melody", 3, 17, 48, 55, 0, 0);
            start("Slow pad", 4, 11, 96, 0, 0, 0);
            start("Climbing arp", 5, 20, 40, 0, 0, 8);
            start("Syncopated pulse", 6, 19, 32, 28, 0, 0);
            start("Airy ornaments", 7, 20, 24, 44, 30, 0);
        }));
        menu->addChild(createSubmenuItem("Ensemble", jobs[m->val(Ensemble + t)], [modId, t, pick, slider](Menu* sub) {
            auto* dm = panel::findDrift(modId);
            if (!dm)
                return;
            sub->addChild(createMenuLabel("Role shapes generated notes. Free restores them."));
            pick(sub, Ensemble + t, "Role", {jobs, jobs + 8});
            sub->addChild(createSubmenuItem("Arp pattern", arpNames[dm->val(ArpMode + t)], [modId, t](Menu* arp) {
                auto* d = panel::findDrift(modId);
                if (!d)
                    return;
                arp->addChild(createMenuLabel("Choose Arp as the track role to hear these"));
                int curArp = d->val(ArpMode + t);
                int seed = d->val(trackParamId(t, Seed));
                for (int i = 0; i < 16; i++) {
                    if (i == 0 || i == 5 || i == 10)
                        arp->addChild(createMenuLabel(i == 0   ? "Directions"
                                                      : i == 5 ? "Anchors & climbs"
                                                               : "Alternating notes"));
                    std::string path;
                    for (int j = 0; j < 8; j++)
                        path += char('1' + arpIndex(i, j, 4, seed));
                    arp->addChild(
                        createMenuItem(std::string(curArp == i ? "* " : "") + arpNames[i], path,
                                       [modId, t, i]() {
                                           if (auto* x = panel::findDrift(modId))
                                               panel::setValue(x, ArpMode + t, i);
                                       }));
                }
            }));
            slider(sub, ArpSpan + t);
            slider(sub, ArpOffset + t);
            sub->addChild(new ui::MenuSeparator);
            sub->addChild(createMenuLabel("Breath leaves gaps near phrase endings"));
            slider(sub, Breath + t);
            sub->addChild(createMenuLabel("Memory recalls notes from four bars ago"));
            slider(sub, Memory + t);
            pick(sub, Colour + t, "Borrow", {colours, colours + 6});
            pick(sub, Journey + t, "Journey", {journeys, journeys + 8});
            sub->addChild(createMenuLabel("Conversation listens to the last bar of Follow"));
            pick(sub, trackParamId(t, Follow), "Follow", {"Off", "1", "2", "3", "4", "5", "6", "7", "8"});
            pick(sub, Dialogue + t, "Conversation", {dialogues, dialogues + 6});
        }));
        menu->addChild(createSubmenuItem("Melody & harmony", "", [t, pick, slider](Menu* sub) {
            pick(sub, Landing + t, "Land on", {"Off", "Root", "Third", "Rest"});
            pick(sub, PhraseAt + t, "Phrase length", {"2 steps", "4 steps", "8 steps", "16 steps"});
            pick(sub, SpaceFrom + t, "Leave space for",
                 {"Off", "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6", "Track 7",
                  "Track 8"});
            slider(sub, SpaceDepth + t);
            sub->addChild(new ui::MenuSeparator);
            pick(sub, music(t, Contour), "Contour", {contours, contours + 5});
            slider(sub, music(t, Gravity));
            slider(sub, music(t, Tension));
            pick(sub, RoleAt + t, "Chord voice", {roles, roles + 7});
            slider(sub, music(t, VoiceShift));
            slider(sub, music(t, Spacing));
            sub->addChild(createMenuLabel("Relate uses the source set in Follow"));
            pick(sub, trackParamId(t, Follow), "Follow", {"Off", "1", "2", "3", "4", "5", "6", "7", "8"});
            pick(sub, music(t, Relation), "Relate", {relations, relations + 5});
            slider(sub, music(t, Interaction));
        }));
        menu->addChild(createSubmenuItem("Motif & evolution", "", [modId, t, pick, slider](Menu* sub) {
            auto* dm = panel::findDrift(modId);
            if (!dm)
                return;
            int n = dm->motifs[t].length;
            sub->addChild(createMenuItem(n ? "Replace motif" : "Remember current phrase",
                                         string::f("%d steps", n), [modId, t]() {
                                             if (auto* d = panel::findDrift(modId))
                                                 d->send(SaveIdea, t);
                                         }));
            pick(sub, music(t, Idea), "Transform", {transformations, transformations + 7});
            slider(sub, music(t, Fragment));
            slider(sub, music(t, TransposeIdea));
            for (int i = Distance; i <= ReturnAfter; i++)
                slider(sub, music(t, i));
            sub->addChild(createMenuLabel("Store a BANK scene to keep a variation"));
            sub->addChild(createMenuItem(
                "Pin this version over current steps", "",
                [modId, t]() {
                    if (auto* d = panel::findDrift(modId))
                        d->send(PrintIdea, t);
                },
                dm->val(extra(t, Protect))));
            sub->addChild(createMenuItem(
                "Clear motif", "",
                [modId, t]() {
                    if (auto* d = panel::findDrift(modId))
                        d->send(EraseIdea, t);
                },
                !n));
        }));
        menu->addChild(createSubmenuItem("Capture", "", [modId, t, pick, slider](Menu* sub) {
            auto* dm = panel::findDrift(modId);
            if (!dm)
                return;
            auto& a = dm->takes[t];
            if (a.undo) {
                sub->addChild(createMenuItem(
                    "Undo Keep Take", "",
                    [modId, t]() {
                        if (auto* d = panel::findDrift(modId))
                            d->send(TakeAction, t, UndoTake);
                    },
                    dm->val(extra(t, Protect))));
                sub->addChild(createMenuItem("Forget undo point", "", [modId, t]() {
                    if (auto* d = panel::findDrift(modId))
                        d->send(TakeAction, t, Discard);
                }));
            } else if (!a.ready) {
                sub->addChild(createMenuItem(
                    "Keep Take", "Last 2 bars > EDIT",
                    [modId, t]() {
                        if (auto* d = panel::findDrift(modId)) {
                            panel::setValue(d, Page, 1);
                            d->send(TakeAction, t, Grab);
                        }
                    },
                    dm->recordedBars < 2));
                for (int i = 0; i < 3; i++) {
                    int end = dm->finds[t][i].end, back = dm->barNumber - end;
                    if (end < 2 || back < 0 || back > 62 || end > 8000000)
                        continue;
                    sub->addChild(createMenuItem(i == 0   ? "Motif return"
                                                 : i == 1 ? "Rhythm change"
                                                          : "Root landing",
                                                 string::f("Bars %d-%d", end - 1, end), [modId, t, end]() {
                                                     if (auto* d = panel::findDrift(modId)) {
                                                         panel::setValue(d, Page, 1);
                                                         d->send(TakeAction, t, 6 + end);
                                                     }
                                                 }));
                }
            } else
                sub->addChild(createMenuItem("Compare take in EDIT", "", [modId]() {
                    if (auto* d = panel::findDrift(modId))
                        panel::setValue(d, Page, 1);
                }));
            sub->addChild(new ui::MenuSeparator);
            pick(sub, RecordExternal, "Record", {"Drift outputs", "CHRD pitch + FILL IN gate"});
            sub->addChild(createMenuLabel(string::f("%d complete bars / 64", dm->recordedBars.load())));
            slider(sub, CaptureBack);
            slider(sub, CaptureBars);
            sub->addChild(createMenuLabel("Store a BANK scene first to keep the original"));
            sub->addChild(createMenuItem(
                "Replace track with captured bars", "",
                [modId, t]() {
                    if (auto* d = panel::findDrift(modId))
                        d->send(RecallBars, t);
                },
                a.ready || dm->val(extra(t, Protect))));
        }));
        menu->addChild(createSubmenuItem("Arrangement", "", [modId, pick, slider](Menu* sub) {
            auto* dm = panel::findDrift(modId);
            if (!dm)
                return;
            slider(sub, LoopFrom);
            slider(sub, LoopThrough);
            pick(sub, Ending, "End of chain", {"Keep playing", "Stop transport"});
            sub->addChild(createMenuItem("Exit loop into outro", "", [modId]() {
                if (auto* d = panel::findDrift(modId))
                    d->send(FinishLoop, 0);
            }));
            for (int i = 0; i < 8; i++) {
                sub->addChild(createSubmenuItem(
                    "Part " + std::to_string(i + 1), partNames[dm->val(TitleAt + i)],
                    [modId, i, pick, slider](Menu* part) {
                        pick(part, TitleAt + i, "Part name", {partNames, partNames + 12});
                        pick(part, SceneName + i, "BANK " + std::to_string(i + 1) + " name",
                             {partNames, partNames + 12});
                        slider(part, RepeatsAt + i);
                        slider(part, JumpAt + i);
                        pick(part, TransitionAt + i, "Transition", {transitions, transitions + 4});
                        part->addChild(createMenuItem("Jump on next bar", "", [modId, i]() {
                            if (auto* d = panel::findDrift(modId)) {
                                panel::setValue(d, FormOn, 1);
                                d->send(QueuePart, i);
                            }
                        }));
                    }));
            }
        }));
        menu->addChild(createSubmenuItem("CV & link", "", [t, pick, slider](Menu* sub) {
            pick(sub, MacroInput, "WT input", {macros, macros + 5});
            slider(sub, music(t, Energy));
            pick(sub, WideSeed, "Seed CV", {"0-999", "0-999999"});
            pick(sub, LinkLeft, "Transport & scenes", {"Independent", "Follow Drift on left"});
        }));
        menu->addChild(createMenuItem("Clear step edits on this track", "", [modId, t]() {
            if (auto* d = panel::findDrift(modId))
                d->send(ClearEdits, t);
        }));
        choice(trackParamId(t, Direction), "Direction", {walks, walks + 15});
        choice(trackParamId(t, Follow), "Follow", {"Off", "1", "2", "3", "4", "5", "6", "7", "8"});
        for (int c = drift::Level; c <= Offset; c++) {
            auto s = new ui::Slider;
            s->quantity = m->getParamQuantity(trackParamId(t, c));
            s->box.size.x = 240;
            menu->addChild(s);
        }
    }
};
