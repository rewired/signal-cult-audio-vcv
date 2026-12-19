#pragma once
struct ChangeCell : history::ModuleAction {
    int track, index, before, after, oldRule, newRule, oldArt, newArt;
    void apply(int x, int rule, int art) {
        if (auto m = dynamic_cast<Drift*>(APP->engine->getModule(moduleId))) {
            m->pattern[track].cell[index] = x;
            m->pattern[track].rule[index] = rule;
            m->pattern[track].art[index] = art;
        }
    }
    void undo() override { apply(before, oldRule, oldArt); }
    void redo() override { apply(after, newRule, newArt); }
};
inline void setValue(Drift* m, int id, int value) {
    int old = m->val(id);
    if (old == value)
        return;
    auto h = new history::ParamChange;
    h->name = "edit Drift";
    h->moduleId = m->id;
    h->paramId = id;
    h->oldValue = old;
    h->newValue = value;
    m->params[id].setValue(value);
    APP->history->push(h);
}
struct Tabs : widget::OpaqueWidget {
    Drift* m = nullptr;
    void onButton(const ButtonEvent& e) override {
        if (m && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
            setValue(m, Page, std::clamp(int(e.pos.x / 32), 0, 5));
            e.consume(this);
        } else
            OpaqueWidget::onButton(e);
    }
    void draw(const DrawArgs& a) override {
        const char* names[] = {"ALL", "EDIT", "PLAY", "BANK", "KEY", "FORM"};
        int page = m ? m->val(Page) : 0;
        for (int i = 0; i < 6; i++) {
            bool on = page == i;
            rect(a.vg, i * 32, 1, 31, 18, on ? accent(m, true) : rgb(0x10100e), 3);
            label(a.vg, i * 32 + 15.5, 10, names[i], on ? rgb(0x10100e) : rgb(0xececea), 9);
        }
    }
};
struct Editor : widget::OpaqueWidget {
    const Rect prevTrack{5, 4, 22, 21}, nextTrack{100, 4, 22, 21}, lockTrack{129, 4, 73, 21},
        closePage{209, 4, 23, 21};
    const Rect prevPage{5, 31, 22, 21}, nextPage{100, 31, 22, 21}, octDown{126, 31, 50, 21},
        octUp{180, 31, 52, 21};
    Rect scenePad(int i) const { return Rect(5 + i % 2 * 116, 55 + i / 2 * 38, 111, 34); }
    Rect playPad(int i) const { return Rect(5 + i % 2 * 116, 59 + i / 2 * 27, 111, 25); }
    Rect intervalPad(int i) const { return Rect(5 + 38 * (i % 6), 73 + 44 * (i / 6), 35, 40); }
    static bool sharp(int i) { return i == 1 || i == 3 || i == 6 || i == 8 || i == 10; }
    Rect pianoKey(int i) const {
        const int slot[] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
        float x = 7 + 32 * slot[i];
        return sharp(i) ? Rect(x - 10, 230, 20, 36) : Rect(x, 230, 30, 65);
    }
    const Rect storeButton{5, 210, 111, 25}, gridButton{121, 210, 111, 25}, cancelButton{5, 241, 227, 26};
    const Rect pinStep{5, 249, 72, 22}, restStep{82, 249, 72, 22}, clearStep{159, 249, 73, 22};
    const Rect formRun{5, 32, 111, 23}, formLoop{121, 32, 111, 23};
    Rect formCell(int row, int i) const { return Rect(40 + 24 * i, 78 + 25 * row, 23, 23); }
    Rect formOption(int i) const { return Rect(5 + i * 77, 200, 73, 28); }
    int optionId(int i) { return (i == 0 ? RoleAt : i == 1 ? PhraseAt : ReplyAt) + track(); }
    Drift* m = nullptr;
    int hoverColumn = -1;
    void onHover(const HoverEvent& e) override {
        hoverColumn =
            e.pos.y >= 57 && e.pos.y < 234 && e.pos.x >= 25 && e.pos.x < 233 ? int((e.pos.x - 25) / 13) : -1;
        OpaqueWidget::onHover(e);
    }
    void onLeave(const LeaveEvent& e) override {
        hoverColumn = -1;
        OpaqueWidget::onLeave(e);
    }
    int stepIndex = 0, center = 0, dragId = -1, original = 0, paintTrack = -1;
    float dragAmount = 0;
    bool grooveOpen = false;
    const Rect grooveButton{5, 279, 227, 21};
    Rect sourcePad(int i) const { return Rect(5 + i * 25.4f, 56, 23, 23); }
    Rect depthPad(int i) const { return Rect(5, 88 + i * 34, 227, 30); }
    Rect stylePad(int i) const { return Rect(5 + i * 45.6f, 223, 43, 26); }
    bool storing = false, detail = false, choosingRule = false, artOpen = false, phraseOpen = false;
    const Rect backToGrid{126, 31, 106, 21};
    Rect stepBar(int row) const { return Rect(5, 77 + 62 * row, 227, 24); }
    Vec point;
    int track() { return m->val(Selected); }
    void step() override {
        setVisible(m && m->val(Page) > 0);
        if (m && m->val(Page) != 2)
            grooveOpen = false;
        if (m && m->val(Page) != 1)
            detail = false, choosingRule = false, artOpen = false, phraseOpen = false;
        if (m && m->val(Page) != 3)
            storing = false;
        if (m) {
            if (m->takes[track()].ready)
                detail = choosingRule = artOpen = phraseOpen = false;
            stepIndex = std::min(
                stepIndex, (m->takes[track()].playing ? 32 : m->val(trackParamId(track(), Length))) - 1);
        }
        Widget::step();
    }
    Rect ruleButton{5, 275, 227, 24}, artButton{5, 247, 111, 24}, phraseButton{121, 247, 111, 24};
    Rect rangePad(int row, int i) const { return Rect(43 + i * 24, 77 + 25 * row, 22, 22); }
    Rect spacingPad(int i) const { return Rect(5 + i * 77, 129, 73, 23); }
    Rect glidePad(int i) const { return Rect(5 + (i % 6) * 38, 216 + (i / 6) * 27, 36, 23); }
    Rect legatoButton{5, 158, 227, 25}, autoHits{155, 55, 77, 19};
    Rect dynamicPad(int i) const {
        if (!i)
            return Rect(5, 58, 227, 21);
        return Rect(5 + 77 * ((i - 1) % 3), 83 + 28 * ((i - 1) / 3), 73, 24);
    }
    Rect flamPad(int i) const { return Rect(5 + 57 * (i % 4), 162 + 27 * (i / 4), 55, 24); }
    Rect rulePad(int i) const { return Rect(5 + (i % 4) * 57, 81 + (i / 4) * 37, 55, 33); }
    void change(int t, int j, Cell c, int rule = -1, int art = -1) {
        int old = m->pattern[t].cell[j];
        int oldRule = m->pattern[t].rule[j];
        if (rule < 0)
            rule = oldRule;
        int oldArt = m->pattern[t].art[j];
        if (art < 0)
            art = oldArt;
        if (c.pack() == old && rule == oldRule && art == oldArt)
            return;
        auto h = new ChangeCell;
        h->name = "edit step";
        h->moduleId = m->id;
        h->track = t;
        h->index = j;
        h->before = old;
        h->after = c.pack();
        h->oldArt = oldArt;
        h->newArt = art;
        m->pattern[t].art[j] = art;
        h->oldRule = oldRule;
        h->newRule = rule;
        m->pattern[t].rule[j] = rule;
        m->pattern[t].cell[j] = c.pack();
        APP->history->push(h);
    }
    void paint(Vec pos, bool erase = false) {
        if (pos.x < 25 || pos.x >= 233 || pos.y < 57 || pos.y >= 213)
            return;
        int t = track(), j = stepIndex / 16 * 16 + int((pos.x - 25) / 13);
        if (j >= m->val(trackParamId(t, Length)))
            return;
        stepIndex = j;
        Cell c = Cell::unpack(m->pattern[t].cell[j]);
        c.pitch = erase ? 0 : 128 + center + 6 - int((pos.y - 57) / 12);
        change(t, j, c);
    }
    int playId(int row, int col) {
        int a[] = {GlobalSwing,
                   extra(track(), Swing),
                   extra(track(), Pulses),
                   extra(track(), Rotation),
                   extra(track(), Repeats),
                   extra(track(), Velocity),
                   extra(track(), Spread),
                   extra(track(), Morph)};
        return a[row * 2 + col];
    }
    void onButton(const ButtonEvent& e) override {
        if (!m || e.action != GLFW_PRESS) {
            OpaqueWidget::onButton(e);
            return;
        }
        bool right = e.button == GLFW_MOUSE_BUTTON_RIGHT;
        if (!right && e.button != GLFW_MOUSE_BUTTON_LEFT)
            return;
        e.consume(this);
        dragId = -1;
        paintTrack = -1;
        point = e.pos;
        int t = track(), page = m->val(Page), x = e.pos.x, y = e.pos.y;
        if (y < 29) {
            if (prevTrack.contains(e.pos))
                setValue(m, Selected, wrap(t - 1, 8));
            else if (nextTrack.contains(e.pos))
                setValue(m, Selected, wrap(t + 1, 8));
            else if (lockTrack.contains(e.pos))
                setValue(m, extra(t, Protect), !m->val(extra(t, Protect)));
            else if (closePage.contains(e.pos))
                setValue(m, Page, 0);
            return;
        }
        int n = m->takes[t].playing ? 32 : m->val(trackParamId(t, Length));
        if (page == 1 && m->takes[t].ready && y >= 55) {
            if (y >= 249 && y < 271) {
                if (x >= 5 && x < 113)
                    m->send(TakeAction, t, Original);
                if (x >= 119 && x < 232)
                    m->send(TakeAction, t, Audition);
            } else if (y >= 275 && y < 299) {
                if (x >= 5 && x < 113)
                    m->send(TakeAction, t, Discard);
                if (x >= 119 && x < 232 && !m->val(extra(t, Protect)))
                    m->send(TakeAction, t, Keep);
            }
            return;
        }
        stepIndex = std::min(stepIndex, n - 1);
        if (page == 1) {
            if (detail) {
                if (prevPage.contains(e.pos))
                    stepIndex = std::max(0, stepIndex - 1);
                else if (nextPage.contains(e.pos))
                    stepIndex = std::min(n - 1, stepIndex + 1);
                else if (backToGrid.contains(e.pos))
                    detail = false, choosingRule = false, artOpen = false, phraseOpen = false;
                else if (phraseOpen) {
                    if (ruleButton.contains(e.pos)) {
                        phraseOpen = false;
                        return;
                    }
                    auto art = Articulation::unpack(m->pattern[t].art[stepIndex]);
                    if (autoHits.contains(e.pos))
                        art.low = art.high = 0;
                    for (int i = 0; i < 8; i++) {
                        if (rangePad(0, i).contains(e.pos)) {
                            art.low = i + 1;
                            art.high = std::max(art.low, art.high);
                        }
                        if (rangePad(1, i).contains(e.pos)) {
                            art.high = i + 1;
                            art.low = std::min(art.low ? art.low : 1, art.high);
                        }
                    }
                    for (int i = 0; i < 3; i++)
                        if (spacingPad(i).contains(e.pos))
                            art.spacing = right ? 0 : i;
                    if (legatoButton.contains(e.pos))
                        art.legato = right ? 0 : !art.legato;
                    for (int i = 0; i < 12; i++)
                        if (glidePad(i).contains(e.pos))
                            art.glide = right ? 0 : i;
                    change(t, stepIndex, Cell::unpack(m->pattern[t].cell[stepIndex]), -1, art.pack());
                } else if (!choosingRule && !artOpen && phraseButton.contains(e.pos)) {
                    if (right)
                        change(t, stepIndex, Cell::unpack(m->pattern[t].cell[stepIndex]), -1,
                               m->pattern[t].art[stepIndex].load() & 127);
                    else
                        phraseOpen = true;
                } else if (artOpen) {
                    if (ruleButton.contains(e.pos)) {
                        artOpen = false;
                        return;
                    }
                    auto art = Articulation::unpack(m->pattern[t].art[stepIndex]);
                    for (int i = 0; i < 7; i++)
                        if (dynamicPad(i).contains(e.pos))
                            art.dynamics = right ? 0 : i;
                    for (int i = 0; i < 16; i++)
                        if (flamPad(i).contains(e.pos))
                            art.flam = right ? 0 : i;
                    change(t, stepIndex, Cell::unpack(m->pattern[t].cell[stepIndex]), -1, art.pack());
                } else if (!choosingRule && artButton.contains(e.pos)) {
                    if (right)
                        change(t, stepIndex, Cell::unpack(m->pattern[t].cell[stepIndex]), -1,
                               m->pattern[t].art[stepIndex].load() & ~127);
                    else
                        artOpen = true;
                } else if (ruleButton.contains(e.pos)) {
                    if (right) {
                        change(t, stepIndex, Cell::unpack(m->pattern[t].cell[stepIndex]), Always);
                        choosingRule = false;
                    } else
                        choosingRule = !choosingRule;
                } else if (choosingRule) {
                    for (int i = 0; i < RuleCount; i++)
                        if (rulePad(i).contains(e.pos)) {
                            change(t, stepIndex, Cell::unpack(m->pattern[t].cell[stepIndex]), i);
                            choosingRule = false;
                            break;
                        }
                } else
                    for (int row = 0; row < 3; row++) {
                        Rect bar = stepBar(row);
                        if (!bar.contains(e.pos))
                            continue;
                        auto c = Cell::unpack(m->pattern[t].cell[stepIndex]);
                        int i = std::clamp(int((e.pos.x - bar.pos.x) * (row == 2 ? 15 : 16) / bar.size.x), 0,
                                           row == 2 ? 14 : 15);
                        if (row == 0)
                            c.probability = right ? 0 : i;
                        if (row == 1)
                            c.gate = right ? 0 : i;
                        if (row == 2)
                            c.timing = right ? 0 : i - 7;
                        change(t, stepIndex, c);
                    }
                return;
            }
            if (y < 55) {
                if (prevPage.contains(e.pos) && stepIndex >= 16)
                    stepIndex -= 16;
                else if (nextPage.contains(e.pos) && (stepIndex / 16 + 1) * 16 < n)
                    stepIndex = std::min(n - 1, stepIndex + 16);
                else if (octDown.contains(e.pos))
                    center = std::max(-108, center - 12);
                else if (octUp.contains(e.pos))
                    center = std::min(108, center + 12);
            } else if (y < 213) {
                paint(e.pos, right);
                if (!right)
                    paintTrack = t;
            } else if (y < 234) {
                if (x >= 25 && x < 233)
                    stepIndex = std::min(n - 1, stepIndex / 16 * 16 + (x - 25) / 13);
            } else if (y < 248) {
                detail = true;
            } else if (y >= 249 && y < 299) {
                auto c = Cell::unpack(m->pattern[t].cell[stepIndex]);
                if (y < 271) {
                    if (pinStep.contains(e.pos)) {
                        int pitch = m->view[t].notes[stepIndex];
                        c.pitch = c.pitch        ? 0
                                  : pitch == 999 ? 1
                                                 : std::clamp(pitch - m->liveRoot + 128, 2, 255);
                    } else if (restStep.contains(e.pos))
                        c.pitch = 1;
                    else if (clearStep.contains(e.pos)) {
                        change(t, stepIndex, {}, Always, 0);
                        return;
                    } else
                        return;
                } else if (y < 275)
                    return;
                else if (x < 115) {
                    auto art = Articulation::unpack(m->pattern[t].art[stepIndex]);
                    if (art.low) {
                        if (right) {
                            art.low = art.high = 0;
                            change(t, stepIndex, c, -1, art.pack());
                        } else
                            detail = phraseOpen = true;
                        return;
                    }
                    c.repeats = wrap(c.repeats + (right ? -1 : 1), 9);
                } else
                    c.velocity = wrap(c.velocity / 10 + (right ? -1 : 1), 11) * 10;
                change(t, stepIndex, c);
            }
        } else if (page == 2) {
            if (grooveButton.contains(e.pos)) {
                grooveOpen = !grooveOpen;
                return;
            }
            if (grooveOpen) {
                for (int i = 0; i < 9; i++)
                    if (sourcePad(i).contains(e.pos) && i != t + 1)
                        setValue(m, GrooveSource + t, right ? 0 : i);
                for (int i = 0; i < 3; i++)
                    if (depthPad(i).contains(e.pos)) {
                        int id = grooveIds[i + 1] + t;
                        if (right)
                            setValue(m, id, grooveDefaults[i + 1]);
                        else {
                            dragId = id;
                            original = m->val(id);
                            dragAmount = 0;
                        }
                    }
                for (int i = 0; i < 5; i++)
                    if (stylePad(i).contains(e.pos))
                        setValue(m, FillStyle + t, right ? 0 : i);
                return;
            }
            if (!right && Rect(6, 30, 226, 27).contains(e.pos)) {
                int count = std::clamp(m->view[t].n.load(), 1, 64);
                stepIndex = std::clamp(int((e.pos.x - 6) * count / 226), 0, n - 1);
                int pitch = m->view[t].notes[stepIndex];
                if (pitch != 999)
                    center = std::clamp(int(std::round((pitch - m->liveRoot) / 12.f)) * 12, -108, 108);
                setValue(m, Page, 1);
            } else if (y < 170) {
                int i = std::clamp((y - 59) / 27, 0, 3) * 2 + (x >= 118);
                if (!playPad(i).contains(e.pos))
                    return;
                int id = playId(i / 2, i % 2);
                if (right)
                    setValue(m, id, m->getParamQuantity(id)->defaultValue);
                else {
                    dragId = id;
                    original = m->val(id);
                    dragAmount = 0;
                }
            } else if (y < 200) {
                if (x < 79)
                    m->send(CopyTrack, t);
                else if (x < 158)
                    m->send(PasteTrack, t);
                else
                    m->send(right ? ClearB : CaptureB, t);
            } else if (y >= 221 && y < 279) {
                int i = std::min(7, 4 * ((y - 221) / 29) + std::clamp((x - 5) / 57, 0, 3));
                int seed = m->pattern[t].history[i];
                if (seed >= 0)
                    m->send(RecallSeed, t, seed);
            }
        } else if (page == 3) {
            for (int i = 0; i < 8; i++)
                if (scenePad(i).contains(e.pos)) {
                    if (storing) {
                        m->send(SaveScene, i);
                        storing = false;
                    } else if (m->bank[i].valid)
                        m->requested = m->requested == i ? -1 : i;
                    return;
                }
            if (storeButton.contains(e.pos))
                storing = !storing;
            else if (gridButton.contains(e.pos))
                setValue(m, Quant, !m->val(Quant));
            else if (cancelButton.contains(e.pos))
                m->requested = -1;
        } else if (page == 4) {
            int mask = m->val(Mask);
            if (y >= 72 && y < 160) {
                int i = std::clamp((x - 5) / 38, 0, 5) + 6 * ((y - 72) / 44);
                if (!intervalPad(i).contains(e.pos))
                    return;
                int next = mask ^ (1 << i);
                if (next)
                    setValue(m, Mask, next);
                setValue(m, Scale, customMode);
            } else if (y >= 169 && y < 202) {
                int mode = m->val(Scale);
                if (x < 118 && mode < 13) {
                    mask = 0;
                    for (int i = 1; i <= scales[mode][0]; i++)
                        mask |= 1 << scales[mode][i];
                    setValue(m, Mask, mask);
                }
                setValue(m, Scale, customMode);
            } else if (y >= 230) {
                for (bool raised : {true, false})
                    for (int i = 0; i < 12; i++)
                        if (sharp(i) == raised && pianoKey(i).contains(e.pos)) {
                            setValue(m, Root, i);
                            return;
                        }
            }
        } else if (page == 5) {
            auto cycle = [&](int id) {
                auto q = m->getParamQuantity(id);
                int lo = q->minValue, hi = q->maxValue;
                setValue(m, id, lo + wrap(m->val(id) - lo + (right ? -1 : 1), hi - lo + 1));
            };
            if (formRun.contains(e.pos))
                cycle(FormOn);
            else if (formLoop.contains(e.pos))
                cycle(FormLoop);
            for (int r = 0; r < 3; r++) {
                if (formOption(r).contains(e.pos))
                    cycle(optionId(r));
                for (int i = 0; i < 8; i++)
                    if (formCell(r, i).contains(e.pos)) {
                        cycle((r == 0 ? SceneAt : r == 1 ? BarsAt : ChordAt) + i);
                        return;
                    }
            }
        }
    }
    void onDragMove(const DragMoveEvent& e) override {
        if (!m)
            return;
        Vec delta = e.mouseDelta.div(getAbsoluteZoom());
        if (dragId >= 0) {
            auto q = m->getParamQuantity(dragId);
            dragAmount += delta.x - delta.y;
            float maximum =
                dragId == extra(track(), Pulses) ? float(m->val(trackParamId(track(), Length))) : q->maxValue;
            float range = maximum - q->minValue;
            m->params[dragId].setValue(clamp(
                std::round(std::min(float(original), maximum) + dragAmount * std::max(.12f, range / 125)),
                q->minValue, maximum));
        } else if (paintTrack == track() && m->val(Page) == 1) {
            point = point.plus(delta);
            paint(point);
        }
    }
    void onDragEnd(const DragEndEvent&) override {
        if (m && dragId >= 0 && m->val(dragId) != original) {
            auto h = new history::ParamChange;
            h->name = "edit groove";
            h->moduleId = m->id;
            h->paramId = dragId;
            h->oldValue = original;
            h->newValue = m->val(dragId);
            APP->history->push(h);
        }
        dragId = paintTrack = -1;
    }
    void draw(const DrawArgs& args) override {
        if (!m || !m->val(Page))
            return;
        auto g = args.vg;
        int t = track(), page = m->val(Page), n = m->val(trackParamId(t, Length));
        auto col = accent(m, true), white = rgb(0xefefed), muted = rgb(0xa6a6a4), black = rgb(0x10100e);
        auto txt = [&](float x, float y, std::string s, NVGcolor c, float size = 11) {
            label(g, x, y, s, c, size, NVG_ALIGN_CENTER, true);
        };
        auto button = [&](float x, float y, float w, float h, std::string s, bool on = false) {
            rect(g, x, y, w, h, on ? col : rgb(0x29292a), 3);
            txt(x + w / 2, y + h / 2, s, on ? black : white);
        };
        rect(g, 0, 0, 237, 304, black, 5);
        auto control = [&](const Rect& r, std::string s, bool on = false) {
            button(r.pos.x, r.pos.y, r.size.x, r.size.y, s, on);
        };
        auto arrows = [&](const Rect& left, const Rect& right, std::string title, bool back, bool forward) {
            auto arrow = [&](const Rect& r, const char* s, bool enabled) {
                if (enabled)
                    control(r, s);
                else {
                    rect(g, r.pos.x, r.pos.y, r.size.x, r.size.y, rgb(0x1c1c1d), 3);
                    txt(r.getCenter().x, r.getCenter().y, s, rgb(0x686869));
                }
            };
            arrow(left, "<", back);
            arrow(right, ">", forward);
            txt((left.getCenter().x + right.getCenter().x) / 2, left.getCenter().y, title, col, 12);
        };
        arrows(prevTrack, nextTrack, "TRACK 0" + std::to_string(t + 1), true, true);
        control(lockTrack, m->val(extra(t, Protect)) ? "LOCKED" : "TRACK LOCK", m->val(extra(t, Protect)));
        control(closePage, "X");
        if (page == 1) {
            auto& v = m->view[t];
            auto& d = m->pattern[t];
            if (detail) {
                arrows(prevPage, nextPage, string::f("STEP %02d", stepIndex + 1), stepIndex > 0,
                       stepIndex + 1 < n);
                control(backToGrid, "BACK TO GRID");
                auto c = Cell::unpack(d.cell[stepIndex]);
                int rule = d.rule[stepIndex];
                auto art = Articulation::unpack(d.art[stepIndex]);
                if (phraseOpen) {
                    txt(68, 65, "RATCHET HITS", col, 11);
                    control(autoHits, "AUTO", !art.low);
                    for (int row = 0; row < 2; row++) {
                        txt(22, 88 + 25 * row, row ? "MAX" : "MIN", muted, 10);
                        for (int i = 0; i < 8; i++)
                            control(rangePad(row, i), std::to_string(i + 1),
                                    (row ? art.high : art.low) == i + 1);
                    }
                    for (int i = 0; i < 3; i++)
                        control(spacingPad(i), spacingNames[i], art.spacing == i);
                    control(legatoButton, art.legato ? "LEGATO TO NEXT   ON" : "LEGATO TO NEXT   OFF",
                            art.legato);
                    txt(118, 200, "GLIDE INTO STEP (ms)", col, 11);
                    for (int i = 0; i < 12; i++)
                        control(glidePad(i), i ? std::to_string(glideTimes[i]) : "OFF", art.glide == i);
                    control(ruleButton, "BACK TO FEEL");
                    return;
                }
                if (artOpen) {
                    control(dynamicPad(0), "NORMAL VELOCITY", !art.dynamics);
                    for (int i = 1; i <= 3; i++) {
                        control(dynamicPad(i), string::f("ACCENT +%d", 10 * i), art.dynamics == i);
                        control(dynamicPad(i + 3), string::f("GHOST %d%%", 10 + 15 * i),
                                art.dynamics == i + 3);
                    }
                    txt(118, 149, "FLAM SPACING (ms)", col, 11);
                    for (int i = 0; i < 16; i++)
                        control(flamPad(i), i ? std::to_string(i * 5) : "OFF", art.flam == i);
                    control(ruleButton, "BACK TO FEEL");
                    return;
                }
                if (choosingRule) {
                    txt(118, 67, "PLAY THIS STEP WHEN", col, 11);
                    for (int i = 0; i < RuleCount; i++)
                        control(rulePad(i), ruleName(i), i == rule);
                    control(ruleButton, "CANCEL");
                    return;
                }
                const char* names[] = {"PROBABILITY", "GATE LENGTH", "MICROTIMING"};
                int selected[] = {c.probability, c.gate, c.timing + 7};
                for (int row = 0; row < 3; row++) {
                    Rect bar = stepBar(row);
                    float y = bar.pos.y;
                    std::string value = "AUTO";
                    if (row == 0 && c.probability)
                        value = string::f("%d%%", Cell::chances[c.probability]);
                    if (row == 1 && c.gate)
                        value = string::f("%d%%", Cell::lengths[c.gate]);
                    if (row == 2 && c.timing)
                        value = string::f("%+d%%", 3 * c.timing);
                    label(g, 6, y - 13, names[row], white, 12, NVG_ALIGN_LEFT, true);
                    label(g, 231, y - 13, value, col, 12, NVG_ALIGN_RIGHT, true);
                    int count = row == 2 ? 15 : 16;
                    float w = bar.size.x / count;
                    for (int i = 0; i < count; i++) {
                        bool automatic = i == (row == 2 ? 7 : 0);
                        float left = bar.pos.x + i * w;
                        rect(g, left, y, w - 1, bar.size.y, i == selected[row] ? col : rgb(0x303033), 2);
                        if (automatic)
                            txt(left + w / 2, y + 12, "A", i == selected[row] ? black : white, 10);
                    }
                    label(g, 6, y + 32, row == 2 ? "EARLY" : "AUTO", muted, 10, NVG_ALIGN_LEFT, true);
                    label(g, 231, y + 32, row == 2 ? "LATE" : "100%", muted, 10, NVG_ALIGN_RIGHT, true);
                }
                control(artButton, "ARTICULATION >", art.dynamics || art.flam);
                control(phraseButton, "PHRASING >", art.phrasing() != 0);
                control(ruleButton, "CONDITION   " + ruleName(rule) + "  >", rule != Always);
                return;
            }
            if (m->takes[t].playing)
                n = 32;
            int step = std::clamp(stepIndex, 0, std::max(0, n - 1));
            int start = step / 16 * 16;
            arrows(prevPage, nextPage, string::f("%02d-%02d", start + 1, std::min(start + 16, n)), start > 0,
                   start + 16 < n);
            control(octDown, "OCTAVE -");
            control(octUp, "OCTAVE +");
            ScaleMap scale;
            scale.mode = m->val(Scale);
            scale.set(m->val(Mask));
            bool rowValid[13]{};
            for (int r = 0; r < 13; r++) {
                int note = center + 6 - r;
                rowValid[r] = scale.snap(note) == note;
            }
            const int cols = std::min(16, std::max(0, n - start));
            const int bgHex[3] = {0x19191b, 0x303032, 0x252526};
            for (int b = 0; b < 3; b++) {
                nvgBeginPath(g);
                for (int r = 0; r < 13; r++) {
                    for (int k = 0; k < cols; k++) {
                        int bucket = !rowValid[r] ? 0 : (k % 4 == 0 ? 1 : 2);
                        if (bucket == b)
                            nvgRoundedRect(g, 25 + k * 13, 57 + r * 12, 12, 11, 1);
                    }
                }
                nvgFillColor(g, rgb(bgHex[b]));
                nvgFill(g);
            }
            for (int r = 0; r < 13; r++) {
                int note = center + 6 - r, key = wrap(note + m->liveRoot, 12);
                bool valid = rowValid[r];
                txt(12, 63 + r * 12, keys[key], valid ? white : rgb(0x58585a), 10);
                for (int k = 0; k < cols; k++) {
                    int j = start + k;
                    float x = 25 + k * 13, y = 57 + r * 12;
                    if (j == stepIndex || j == v.head)
                        rect(g, x, y, 12, 11, nvgTransRGBA(col, j == stepIndex ? 58 : 25));
                    int pitch = v.notes[j];
                    if (pitch == 999) {
                        int ghost = v.ghost[j];
                        if (ghost != 999 && r == std::clamp(6 + center + m->liveRoot - ghost, 0, 12)) {
                            rect(g, x + 1, y + 1, 10, 9, col, 1);
                            rect(g, x + 2, y + 2, 8, 7, black, 1);
                        }
                        continue;
                    }
                    int pos = 6 + center + m->liveRoot - pitch;
                    if (r == std::clamp(pos, 0, 12)) {
                        bool locked = Cell::unpack(d.cell[j]).pitch != 0;
                        if (r == pos)
                            rect(g, x + 1, y + 1, 10, 9, locked ? white : col, 1);
                        else
                            txt(x + 6, y + 5, pos < 0 ? "^" : "v", col, 10);
                        if (locked)
                            rect(g, x + 3, y + 4, 6, 3, black, 1);
                    }
                }
            }
            for (int k = 0; k < 16 && start + k < n; k++) {
                int j = start + k;
                if (j == stepIndex)
                    rect(g, 25 + k * 13, 215, 12, 14, col, 2);
                txt(31 + k * 13, 222, std::to_string(j + 1), j == stepIndex ? black : muted, 9);
                if (Cell::unpack(d.cell[j]).pitch)
                    rect(g, 27 + k * 13, 231, 9, 1.5, col);
            }
            auto c = Cell::unpack(d.cell[stepIndex]);
            int pitch = v.notes[stepIndex];
            rect(g, 5, 234, 227, 13, nvgTransRGBA(col, 24), 2);
            auto& take = m->takes[t];
            if (take.ready) {
                int q = take.queued;
                txt(118, 241,
                    q == Original   ? "A NEXT BAR"
                    : q == Audition ? "B NEXT BAR"
                    : take.playing  ? "B  /  LAST TWO BARS"
                                    : "A  /  ORIGINAL",
                    col, 10);
                button(5, 249, 108, 22, "A ORIGINAL", !take.playing);
                button(119, 249, 113, 22, "B TAKE", take.playing);
                button(5, 275, 108, 24, "DISCARD");
                button(119, 275, 113, 24, m->val(extra(t, Protect)) ? "LOCKED" : "KEEP B");
                return;
            }
            if (hoverColumn >= 0 && start + hoverColumn < n) {
                int j = start + hoverColumn;
                label(g, 10, 241, string::f("%02d  ", j + 1) + explain(v.why[j]), white, 10, NVG_ALIGN_LEFT,
                      true);
            } else {
                label(g, 10, 241, string::f("STEP %02d", stepIndex + 1), col, 10, NVG_ALIGN_LEFT, true);
                txt(118, 241, pitch == 999 ? "REST" : keys[wrap(pitch, 12)], white, 11);
            }
            label(g, 226, 241,
                  c.probability || c.gate || c.timing || d.rule[stepIndex] || d.art[stepIndex] ? "FEEL * >"
                                                                                               : "FEEL >",
                  col, 10, NVG_ALIGN_RIGHT, true);
            control(pinStep, c.pitch ? "UNLOCK" : "LOCK", c.pitch != 0);
            control(restStep, "REST", c.pitch == 1);
            control(clearStep, "CLEAR STEP");
            auto rhythm = Articulation::unpack(d.art[stepIndex]);
            if (rhythm.low)
                button(5, 275, 108, 24, string::f("HITS  %d-%d >", rhythm.low, rhythm.high), true);
            else
                button(5, 275, 108, 24, c.repeats ? string::f("HITS  x%d", c.repeats) : "HITS  AUTO");
            button(119, 275, 113, 24,
                   c.velocity ? string::f("VELOCITY  %d%%", c.velocity) : "VELOCITY  AUTO");
        } else if (page == 2) {
            if (grooveOpen) {
                txt(118, 42, "GROOVE FROM TRACK", col, 11);
                for (int i = 0; i < 9; i++) {
                    if (i == t + 1) {
                        txt(sourcePad(i).getCenter().x, 68, "-", muted);
                        continue;
                    }
                    control(sourcePad(i), i ? std::to_string(i) : "OFF", m->val(GrooveSource + t) == i);
                }
                const char* names[] = {"TIMING", "VELOCITY", "GATE LENGTH"};
                for (int i = 0; i < 3; i++) {
                    auto pad = depthPad(i);
                    int amount = m->val(grooveIds[i + 1] + t);
                    float y = pad.pos.y;
                    rect(g, 5, y, 227, 30, rgb(0x262629), 3);
                    label(g, 11, y + 12, names[i], white, 11, NVG_ALIGN_LEFT, true);
                    label(g, 226, y + 12, string::f("%d%%", amount), col, 11, NVG_ALIGN_RIGHT, true);
                    rect(g, 11, y + 24, 215, 2, rgb(0x56565a));
                    rect(g, 11, y + 24, 2.15f * amount, 2, col);
                }
                txt(118, 207, m->filling ? "FILL ACTIVE" : "FILL STYLE", col, 11);
                for (int i = 0; i < 5; i++)
                    control(stylePad(i), fillNames[i], m->val(FillStyle + t) == i);
                txt(118, 264, "HOLD FILL OR PATCH FILL IN", muted, 10);
                control(grooveButton, "BACK TO PLAY");
                return;
            }
            auto& v = m->view[t];
            int count = std::clamp(v.n.load(), 1, 64);
            float dx = 226.f / count;
            for (int j = 0; j < count; j++) {
                float x = 6 + j * dx;
                bool rest = v.notes[j] == 999;
                float h = rest ? 2 : 4 + v.vel[j] * .17f;
                int hits = rest ? 1 : std::clamp(v.hits[j].load(), 1, std::max(1, int(dx / 2)));
                for (int k = 0; k < hits; k++)
                    rect(g, x + k * dx / hits, 54 - h, dx / hits * .78f, h,
                         rest ? muted : nvgTransRGBA(col, 185), .5);
                if (v.head == j)
                    rect(g, x, 55, dx * .85f, 2, white);
            }
            const char* names[] = {"MAIN SWING", "SWING",    "EUCLID", "ROTATE",
                                   "RATCHET",    "VELOCITY", "SPREAD", "MORPH"};
            for (int i = 0; i < 8; i++) {
                auto pad = playPad(i);
                float x = pad.pos.x, y = pad.pos.y;
                int id = playId(i / 2, i % 2), value = m->val(id);
                auto q = m->getParamQuantity(id);
                rect(g, x, y, 111, 25, dragId == id ? nvgTransRGBA(col, 40) : rgb(0x202023), 3);
                label(g, x + 5, y + 10, names[i], white, 9, NVG_ALIGN_LEFT);
                std::string text = i == 2   ? (value ? string::f("%d/%d", std::min(n, value), n) : "OFF")
                                   : i == 4 ? string::f("x%d", value)
                                   : i == 3 ? string::f("%+d", value)
                                            : string::f("%d%%", value);
                label(g, x + 106, y + 10, text, col, 12, NVG_ALIGN_RIGHT, true);
                float zero = q->minValue < 0 ? .5f : 0.f;
                float amount = i == 2 ? std::min(1.f, float(value) / n) : q->getScaledValue();
                rect(g, x + 5, y + 20, 101, 2, rgb(0x47474a));
                rect(g, x + 5 + 101 * std::min(zero, amount), y + 20, 101 * std::abs(amount - zero), 2, col);
                if (zero)
                    rect(g, x + 55, y + 18, 1, 6, white);
            }
            int src = m->copied.load();
            button(5, 172, 71, 24, src < 0 ? "COPY" : "COPY " + std::to_string(src + 1));
            button(81, 172, 72, 24, "PASTE");
            button(158, 172, 74, 24, "SET B", m->pattern[t].b[0] != 0);
            int pending = m->view[t].pending;
            label(g, 6, 210, "SEED HISTORY", white, 10, NVG_ALIGN_LEFT, true);
            label(g, 231, 210, pending < 0 ? "TAP TO QUEUE" : string::f("NEXT %03d", pending), col, 10,
                  NVG_ALIGN_RIGHT, true);
            for (int i = 0; i < 8; i++) {
                int seed = m->pattern[t].history[i];
                if (seed < 0)
                    rect(g, 5 + i % 4 * 57, 222 + i / 4 * 29, 54, 24, rgb(0x1b1b1d), 3);
                else
                    button(5 + i % 4 * 57, 222 + i / 4 * 29, 54, 24, std::to_string(seed), seed == pending);
            }
            control(grooveButton, "GROOVE + FILLS >", m->grooveFrom(t) >= 0 || m->val(FillStyle + t));
        } else if (page == 3) {
            int queue = m->requested, active = m->activeScene;
            label(g, 6, 41, storing ? "STORE SCENE" : "SCENES", col, 12, NVG_ALIGN_LEFT, true);
            label(g, 231, 41, storing ? "PICK DESTINATION" : "TAP TO QUEUE", white, 10, NVG_ALIGN_RIGHT,
                  true);
            for (int i = 0; i < 8; i++) {
                auto pad = scenePad(i);
                float x = pad.pos.x, y = pad.pos.y;
                auto& scene = m->bank[i];
                bool valid = scene.valid, armed = queue == i, live = active == i && valid;
                rect(g, x, y, 111, 34, live ? nvgTransRGBA(col, 45) : rgb(valid ? 0x28282a : 0x1a1a1b), 3);
                rect(g, x, y, 3, 34, armed ? white : live ? col : rgb(0x39393b), 1);
                txt(x + 18, y + 17, string::f("%02d", i + 1), live ? col : valid ? white : muted, 14);
                if (valid) {
                    int bpm = scene.data[8 * perTrack], root = wrap(scene.data[8 * perTrack + 1], 12);
                    int mode = std::clamp(scene.data[8 * perTrack + 2].load(), 0, customMode);
                    std::string state = storing ? "REPLACE"
                                        : armed ? "QUEUED"
                                        : live  ? "ACTIVE"
                                                : string::f("%d BPM", bpm);
                    if (m->val(SceneName + i) && !storing && !armed)
                        state = partNames[m->val(SceneName + i)];
                    label(g, x + 33, y + 10, state, armed || live ? col : white, 10, NVG_ALIGN_LEFT, true);
                    label(g, x + 33, y + 24, std::string(keys[root]) + " " + modes[mode], muted, 9,
                          NVG_ALIGN_LEFT, true);
                } else
                    txt(x + 69, y + 17, storing ? "SAVE HERE" : "EMPTY", storing ? col : muted, 10);
            }
            control(storeButton, storing ? "CANCEL SAVE" : "STORE", storing);
            control(gridButton, m->val(Quant) ? "GRID  BAR" : "GRID  BEAT");
            if (queue >= 0)
                control(cancelButton, string::f("QUEUED  %02d    /    CANCEL", queue + 1));
            else
                txt(118, 254,
                    storing       ? "Occupied slots will be replaced"
                    : active >= 0 ? string::f("ACTIVE  %02d", active + 1)
                                  : "No active scene",
                    muted);
            txt(118, 285, "Locked tracks keep their pattern", muted, 10);
        } else if (page == 4) {
            int root = wrap(m->liveRoot, 12), mode = m->val(Scale), mask = m->val(Mask);
            label(g, 6, 42, "CUSTOM SCALE", white, 11, NVG_ALIGN_LEFT, true);
            label(g, 231, 42, std::string(keys[root]) + " " + modes[mode], col, 11, NVG_ALIGN_RIGHT, true);
            const char* names[] = {"1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"};
            for (int i = 0; i < 12; i++) {
                bool enabled = mask & (1 << i);
                auto pad = intervalPad(i);
                auto mid = pad.getCenter();
                rect(g, 6 + 19 * i, 56, 16, 6, enabled ? col : rgb(0x343436), 1);
                rect(g, pad.pos.x, pad.pos.y, 35, 40, enabled ? col : rgb(0x29292a), 3);
                txt(mid.x, mid.y - 6, keys[(root + i) % 12], enabled ? black : white, 13);
                txt(mid.x, mid.y + 9, names[i], enabled ? black : muted, 10);
            }
            button(5, 170, 110, 29, "COPY SCALE");
            button(121, 170, 111, 29, "USE CUSTOM", mode == customMode);
            bool ext = m->patched(RootIn);
            label(g, 6, 215, ext ? "ROOT / EXTERNAL" : "ROOT", white, 11, NVG_ALIGN_LEFT, true);
            label(g, 231, 215, ext ? std::string("LOCAL ") + keys[m->val(Root)] : keys[root], col, 11,
                  NVG_ALIGN_RIGHT, true);
            for (bool raised : {false, true})
                for (int i = 0; i < 12; i++)
                    if (sharp(i) == raised) {
                        auto r = pianoKey(i);
                        rect(g, r.pos.x, r.pos.y, r.size.x, r.size.y,
                             i == root ? col
                             : raised  ? rgb(0x27272a)
                                       : white,
                             2);
                        txt(r.getCenter().x, raised ? 255 : 283, keys[i],
                            i == root || !raised ? black : white, 11);
                    }
        } else if (page == 5) {
            bool on = m->val(FormOn);
            int pos = on ? m->formPos.load() : -1;
            control(formRun, on ? "CHAIN ON" : "CHAIN OFF", on);
            control(formLoop, m->val(FormLoop) ? "LOOP" : "ONCE");
            int totalBars = 0;
            const char* rowNames[] = {"SCN", "BARS", "DEGREE"};
            for (int r = 0; r < 3; r++)
                txt(21, 89 + r * 25, rowNames[r], muted, 10);
            for (int i = 0; i < 8; i++) {
                int scene = m->val(SceneAt + i), degree = m->val(ChordAt + i);
                bool missing = scene && !m->bank[scene - 1].valid;
                if ((scene && !missing) || degree)
                    totalBars += m->val(BarsAt + i) * m->val(RepeatsAt + i);
                txt(51 + i * 24, 67, std::to_string(i + 1), pos == i ? col : muted, 10);
                if (i == pos)
                    rect(g, 41 + 24 * i, 74, 21, 2, col);
                for (int r = 0; r < 3; r++) {
                    int value = m->val((r == 0 ? SceneAt : r == 1 ? BarsAt : ChordAt) + i);
                    std::string text = value ? std::to_string(value) : "-";
                    if (r == 0 && missing)
                        text += "!";
                    control(formCell(r, i), text, pos == i);
                }
                if (!scene && !degree)
                    rect(g, 40 + 24 * i, 78, 23, 73, nvgTransRGBA(black, 96), 2);
            }
            int degree = m->chordDegree;
            std::string status = !totalBars ? "Set a scene or scale degree"
                                 : on       ? "Starts on next bar"
                                            : string::f("%d bars   /   Tap CHAIN to start", totalBars);
            if (pos >= 0) {
                status = string::f("PART %d   BAR %d/%d", pos + 1, m->formBar.load(), m->val(BarsAt + pos));
                if (m->val(TitleAt + pos))
                    status = std::string(partNames[m->val(TitleAt + pos)]) +
                             string::f(" %d/%d  BAR %d", m->partRepeat.load(), m->val(RepeatsAt + pos),
                                       m->formBar.load());
                if (degree) {
                    ScaleMap scale;
                    scale.mode = m->val(Scale);
                    scale.set(m->val(Mask));
                    auto notes = scale.notes();
                    status += "   ";
                    for (int k = 0; k < 3; k++) {
                        status += " ";
                        status += keys[wrap(m->liveRoot + notes[1 + wrap(degree - 1 + 2 * k, notes[0])], 12)];
                    }
                }
            }
            unsigned display = m->chordDisplay.load(std::memory_order_relaxed);
            int voices = display & 31;
            if (voices) {
                status = pos >= 0 ? string::f("P%d B%d  EXT", pos + 1, m->formBar.load()) : "CHORD IN";
                for (int i = 0; i < std::min(voices, 6); i++) {
                    status += " ";
                    status += keys[(display >> (5 + 4 * i)) & 15];
                }
                if (voices > 6)
                    status += " +" + std::to_string(voices - 6);
            }
            txt(118, 164, status, col, voices ? 10 : 11);
            rect(g, 6, 177, 225, 1, rgb(0x39393b));
            txt(41, 189, "ROLE", muted, 10);
            txt(118, 189, "STEPS", muted, 10);
            txt(195, 189, "REPLY", muted, 10);
            int role = m->val(RoleAt + t), reply = m->val(ReplyAt + t),
                span = phraseSteps[m->val(PhraseAt + t)];
            control(formOption(0), voices ? externalRoles[role] : roles[role], role != 0);
            control(formOption(1), std::to_string(span));
            control(formOption(2), replies[reply], reply != 0);
            int count = std::min(n, 2 * span);
            for (int j = 0; j < count; j++) {
                float width = 226.f / count;
                int note = m->view[t].notes[j];
                float y = note == 999 ? 264 : 252 - std::tanh((note - m->liveRoot) / 12.f) * 14;
                rect(g, 6 + j * width, y, width * .8f, 2.5, j < span ? white : col, 1);
            }
            txt(118, 277,
                !reply      ? "Choose a reply for this track"
                : n <= span ? "Increase LENGTH above STEPS"
                            : "CALL    /    REPLY",
                reply ? col : muted, 10);
            txt(118, 293, "Left +    Right -    ! empty scene", muted, 10);
        }
    }
};
