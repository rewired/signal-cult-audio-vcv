// Commands from the display are executed on the engine thread at control rate.
PatternData pattern[8];
SceneSlot bank[8];
ScaleMap map;
InputChord chord;
InnerVoices inner;
int chordPitch(int pitch, int role, int octave) const {
    if (inner.ready && (role == 3 || role == 4))
        return std::clamp((role == 3 ? inner.low : inner.high) + 12 * octave, -120, 120);
    return chord.voice(pitch, role, octave);
}
int chordLatchWait = 0;
std::atomic<unsigned> chordDisplay{0};
void readChord() {
    chord.read(inputs[ChordIn]);
    unsigned display = chord.count;
    for (int i = 0; i < std::min(chord.count, 6); i++)
        display |= unsigned(wrap(chord.note[i], 12)) << (5 + 4 * i);
    chordDisplay.store(display, std::memory_order_relaxed);
}
int clipboard[perTrack + 5 + lanes]{}, clipPhrasing[64]{};
std::atomic<int> copied{-1}, requested{-1}, activeScene{-1}, liveRoot{0}, liveWeight{0};
dsp::RingBuffer<int, 32> commands;
int clockCount = 0;
std::atomic<int> formPos{-1}, formBar{0}, chordDegree{0};
#include "phrases.inc"
#include "composition.inc"
#include "capture.inc"
#include "ensemble.inc"
void rewindForm() {
    formPos = -1;
    formBar = 0;
    chordDegree = 0;
    partRepeat = 1;
    repetition = 0;
    exitLoop = false;
}
bool lastPartBar() {
    int p = formPos.load();
    return p >= 0 && formBar >= val(BarsAt + p) && repetition + 1 >= val(RepeatsAt + p);
}
int endForm(bool stop) {
    put(FormOn, 0);
    rewindForm();
    if (stop || val(Ending)) {
        put(Run, 0);
        waiting = true;
        finished = true;
    }
    return -1;
}
int advanceForm() {
    int pos = formPos.load();
    if (nextPart >= 0) {
        pos = nextPart - 1;
        nextPart = -1;
        repetition = 0;
    } else if (pos >= 0) {
        if (formBar < val(BarsAt + pos)) {
            ++formBar;
            return -1;
        }
        if (++repetition < val(RepeatsAt + pos)) {
            formBar = 1;
            partRepeat = repetition + 1;
            return -1;
        }
        repetition = 0;
        if (val(TransitionAt + pos) == 3)
            return endForm(true);
        if (val(JumpAt + pos) && !exitLoop)
            pos = val(JumpAt + pos) - 2;
        else if (val(FormLoop) && !exitLoop && pos == val(LoopThrough) - 1)
            pos = std::min(val(LoopFrom), val(LoopThrough)) - 2;
    }
    for (int k = 0; k < 8; k++) {
        if (++pos >= 8) {
            if (!val(FormLoop) || exitLoop)
                return endForm(false);
            pos = std::min(val(LoopFrom), val(LoopThrough)) - 1;
        }
        int scene = val(SceneAt + pos) - 1, degree = val(ChordAt + pos);
        bool saved = scene >= 0 && bank[scene].valid;
        if (!saved && !degree)
            continue;
        formPos = pos;
        formBar = 1;
        partRepeat = 1;
        chordDegree = degree;
        return saved ? scene : -1;
    }
    rewindForm();
    return -1;
}
void send(int op, int t, int arg = 0) {
    if (!commands.full())
        commands.push((arg << 8) | (t << 4) | op);
}
void resetPerformance() {
    resetComposition();
    for (auto& d : pattern)
        d.clear();
    for (auto& scene : bank)
        scene.valid = false;
    requested = -1;
    activeScene = -1;
    copied = -1;
    commands.clear();
    clockCount = 0;
    rewindForm();
    elapsed = 0;
    period = .5;
    seedCV = seedTrack = -1;
}
void configureExtras() {
    configureComposition();
    configureEnsemble();
    configInput(FillIn, "Fill gate (1 V or higher enables FILL steps)");
    configButton(FillButton, "Hold for fill");
    configInput(ChordIn, "CHRD - Chord in (polyphonic 1 V/oct, assign roles on FORM)");
    configInput(RootIn, "ROOT - Root note (1 V/oct, global)");
    configInput(WeightIn, "WT - Weight - favor chord tones (0 to 10 V, global)");
    configInput(OctaveIn, "OCT - Octave (+/-5 V, CV target)");
    configInput(HumanizeIn, "HMNZ - Humanize - delay note starts (0 to 10 V, CV target)");
    auto number = [&](int i, int lo, int hi, int def, std::string name) {
        auto q = configParam(i, lo, hi, def, name);
        q->snapEnabled = true;
        return q;
    };
    configSwitch(Page, 0, 5, 0, "Display", {"All", "Edit", "Play", "Bank", "Key", "Form"})->randomizeEnabled =
        false;
    configSwitch(VoiceLeading, 0, 1, 0, "Chord voice leading", {"Direct", "Smooth"});
    configSwitch(ChordTiming, 0, 2, 0, "Chord input timing", {"Note", "Beat", "Bar"});
    configSwitch(FormOn, 0, 1, 0, "Arrangement", {"Off", "On"});
    configSwitch(FormLoop, 0, 1, 1, "Arrangement playback", {"Once", "Loop"});
    for (int i = 0; i < 8; i++) {
        auto part = "Part " + std::to_string(i + 1) + " / ";
        auto trk = "Track " + std::to_string(i + 1) + " / ";
        configParam<RegisterQuantity>(RangeLow + i, -120, 120, -120, trk + "Lowest note")->snapEnabled = true;
        configParam<RegisterQuantity>(RangeHigh + i, -120, 120, 120, trk + "Highest note")->snapEnabled =
            true;
        number(GrooveSource + i, 0, 8, 0, trk + "Groove source (0 = off)");
        number(GrooveTime + i, 0, 100, 100, trk + "Groove timing %");
        number(GrooveVel + i, 0, 100, 100, trk + "Groove velocity %");
        number(GrooveGate + i, 0, 100, 0, trk + "Groove gate length %");
        configSwitch(FillStyle + i, 0, 4, 0, trk + "Fill style", {fillNames, fillNames + 5});
        number(SceneAt + i, 0, 8, 0, part + "Scene (0 = keep)");
        number(BarsAt + i, 1, 16, 1, part + "Bars");
        number(ChordAt + i, 0, 12, 0, part + "Scale degree (0 = free)");
        configSwitch(RoleAt + i, 0, 6, 0, trk + "Chord role", {roles, roles + 7});
        configSwitch(ReplyAt + i, 0, 5, 0, trk + "Motif reply", {replies, replies + 6});
        configSwitch(PhraseAt + i, 0, 3, 1, trk + "Motif steps", {"2", "4", "8", "16"});
    }
    for (int id = FormOn; id < paramCount; id++)
        getParamQuantity(id)->randomizeEnabled = false;
    number(GlobalSwing, 0, 45, 0, "Master swing %");
    number(Mask, 1, 4095, 1193, "Custom scale mask")->randomizeEnabled = false;
    configSwitch(Quant, 0, 1, 1, "Scene launch", {"Beat", "Bar (4 beats)"})->randomizeEnabled = false;
    for (int t = 0; t < 8; t++) {
        auto prefix = std::to_string(t + 1) + " / ";
        configOutput(VelOut + t, prefix + "VEL - Velocity (0 to 10 V)");
        for (int c = 0; c < ExtraCount; c++) {
            auto s = extraSpec[c];
            auto q = number(extra(t, c), s.lo, s.hi, s.initial, prefix + s.name);
            if (c == Protect || c == Morph)
                q->randomizeEnabled = false;
        }
    }
}
void readMap() {
    map.mode = val(Scale);
    int mask = val(Mask);
    if (mask != lastScaleMask) {
        lastScaleMask = mask;
        map.set(mask);
    }
    map.root = inputs[RootIn].isConnected()
                   ? wrap(int(std::round(safeVoltage(inputs[RootIn].getVoltage(), -10.f, 10.f) * 12)), 12)
                   : val(Root);
    map.weight = val(MacroInput)
                     ? val(Weight)
                     : std::clamp(val(Weight) +
                                      int(std::round(safeVoltage(inputs[WeightIn].getVoltage(), -10.f, 10.f) * 10)),
                                  0, 100);
    liveRoot.store(map.root, std::memory_order_relaxed);
    liveWeight.store(map.weight, std::memory_order_relaxed);
}
void storeTrack(int t, int* dest) {
    for (int i = 0; i < trackParamCount; i++)
        *dest++ = val(trackParamId(t, i));
    for (int i = 0; i < ExtraCount; i++)
        *dest++ = val(extra(t, i));
    for (auto& cell : pattern[t].cell)
        *dest++ = cell.load();
    for (int j = 0; j < 64; j++)
        *dest++ = pattern[t].savedB(j);
}
void put(int i, int value) {
    auto q = getParamQuantity(i);
    params[i].setValue(clamp(float(value), q->minValue, q->maxValue));
}
void loadTrack(int t, const int* src) {
    if (val(extra(t, Protect)))
        return;
    takes[t].clear();
    for (auto& w : view[t].why)
        w = Unheard;
    for (int i = 0; i < trackParamCount; i++)
        put(trackParamId(t, i), *src++);
    for (int i = 0; i < ExtraCount; i++) {
        if (i != Protect)
            put(extra(t, i), *src);
        ++src;
    }
    for (auto& cell : pattern[t].cell)
        cell = Cell::unpack(*src++).pack();
    for (int j = 0; j < 64; j++)
        pattern[t].loadB(j, *src++);
    v[t].resetRules();
    v[t].pending = -1;
    v[t].line.lastSeed = -1;
}
void storeScene(int slot) {
    auto& s = bank[slot];
    s.valid = false;
    int data[sceneSize];
    for (int t = 0; t < 8; t++)
        storeTrack(t, data + t * perTrack);
    for (int i = 0; i < 10; i++)
        data[8 * perTrack + i] = val(currentGlobals[i]);
    for (int i = 0; i < sceneSize; i++)
        s.data[i].store(data[i], std::memory_order_relaxed);
    for (int t = 0; t < 8; t++)
        for (int j = 0; j < 64; j++)
            s.phrasing[t * 64 + j] = pattern[t].art[j].load() >> 7;
    for (int k = 0; k < lanes; k++)
        for (int t = 0; t < 8; t++)
            s.groove[k * 8 + t] = val(grooveIds[k] + t);
    for (int t = 0; t < 8; t++)
        saveComposition(t, s.composition[t]);
    s.valid = true;
    activeScene = slot;
}
void launch(int slot) {
    auto& s = bank[slot];
    if (!s.valid)
        return;
    int data[sceneSize];
    for (int i = 0; i < sceneSize; i++)
        data[i] = s.data[i].load(std::memory_order_relaxed);
    for (int t = 0; t < 8; t++) {
        if (val(extra(t, Protect)))
            continue;
        loadTrack(t, data + t * perTrack);
        restoreComposition(t, s.composition[t]);
        for (int k = 0; k < lanes; k++)
            put(grooveIds[k] + t, s.groove[k * 8 + t]);
        for (int j = 0; j < 64; j++)
            pattern[t].loadPhrasing(j, s.phrasing[t * 64 + j]);
        v[t].started = false;
        v[t].count = 0;
        v[t].phase = 0;
        v[t].noteEvent = {};
    }
    for (int i = 0; i < 10; i++)
        put(currentGlobals[i], data[8 * perTrack + i]);
    activeScene = slot;
}
bool allows(int t, const Line& line) {
    const auto& x = v[t];
    int rule = playedRule(t, line.head);
    switch (rule) {
    case Always:
        return true;
    case FirstBar:
    case LastBar: {
        int pos = formPos.load();
        if (pos >= 0)
            return rule == FirstBar ? (formBar == 1 && !repetition) : lastPartBar();
        unsigned pass = line.pass - (!line.index && line.pass ? 1u : 0u);
        return pass % 4 == (rule == FirstBar ? 0u : 3u);
    }
    case OnFill:
        return filling.load();
    case Previous:
        return x.previous;
    default:
        return (x.visits[line.head] + 1) % (rule - EveryTwo + 2) == 0;
    }
}
int grooveFrom(int t) {
    int from = val(GrooveSource + t) - 1;
    return from == t ? -1 : from;
}
// Use the source's native step, never a processed follower. Mutual links
// exchange grooves without feedback or dependence on track process order.
float stepDelay(int t, Cell cell, bool odd, float human) {
    if (cell.timing)
        return cell.timing * .03f;
    int swing = std::clamp(val(GlobalSwing) + v[t].fx[Swing], -45, 45);
    return std::min(.9f, human + ((odd && swing > 0) || (!odd && swing < 0) ? std::abs(swing) * .01f : 0.f));
}
int baseVelocity(int t, int j, int seed) {
    const auto& fx = v[t].fx;
    return std::clamp(fx[Velocity] + (int(mix(991u * seed + j) % 201) - 100) * fx[Spread] / 100, 1, 100);
}
Sound sound(int t, int j, const Line& src, bool playback = true, const Line* preview = nullptr,
            bool display = false, bool native = false) {
    auto& x = v[t];
    const auto& l = preview ? *preview : x.line;
    auto& d = pattern[t];
    auto notes = map.notes();
    auto noteEvent = l.event(j, src, map.mode, map.root, map.weight, notes);
    int reply = val(ReplyAt + t), span = phraseSteps[val(PhraseAt + t)];
    if (reply && (j / span) % 2) {
        // Pair adjacent blocks. Only pitch is borrowed; the answer keeps its own rhythm.
        int start = j / (2 * span) * (2 * span);
        auto pitchAt = [&](int i) {
            int pin = Cell::unpack(d.cell[i]).pitch;
            return pin > 1 ? map.snap(pin - 128)
                           : l.event(i, src, map.mode, map.root, map.weight, notes).semi;
        };
        int p = pitchAt(start + (reply == 5 ? span - 1 - j % span : j % span));
        if (reply == 2 || reply == 3)
            p = shiftDegree(notes, map.root, p, reply == 2 ? 2 : -2);
        if (reply == 4)
            p = map.snap(2 * pitchAt(start) - p - map.root);
        noteEvent.semi = p;
    }
    int n = l.p[Length], hits = std::min(n, x.fx[Pulses]);
    auto cell = Cell::unpack(playback ? playedCell(t, j) : d.cell[j].load());
    if (playback && cell.probability)
        noteEvent.hit = true;
    if (hits)
        noteEvent.hit = wrap((j - x.fx[Rotation] + l.p[Shift]) * hits, n) < hits;
    int why = hits ? MaskMiss : ChanceMiss;
    int repeatCount = x.fx[Repeats];
    int vel = baseVelocity(t, j, l.p[Seed]);
    int amount = playback ? x.fx[Morph] : 0;
    if (amount) {
        auto b = Cell::unpack(d.b[j].load());
        if (b.pitch) {
            if (b.pitch > 1)
                noteEvent.semi = map.snap(int(std::round(
                    ((noteEvent.semi - map.root) * (100 - amount) + (b.pitch - 128) * amount) / 100.f)));
            if (int(mix(7907 + j) % 100) < amount) {
                why = MorphRest;
                noteEvent.hit = b.pitch != 1;
                repeatCount = std::max(1, b.repeats);
            }
            vel = (vel * (100 - amount) + b.velocity * amount + 50) / 100;
        }
    }
    if (playback && !native) {
        bool prior = noteEvent.hit;
        compose(t, j, l, noteEvent);
        if (prior && !noteEvent.hit)
            why = IdeaRest;
    }
    int degree = chordDegree.load(), role = val(RoleAt + t);
    int inversion = role >= 2 ? val(music(t, VoiceShift)) : 0;
    if (inversion)
        role = 2 + wrap(role - 2 + inversion, chord.count ? chord.count : 5);
    if (chord.count && role)
        noteEvent.semi = chordPitch(noteEvent.semi, role, l.p[Octave]);
    else if (degree && role)
        noteEvent.semi = voiceChord(notes, map.root, noteEvent.semi, degree - 1, role);
    if (role)
        noteEvent.semi = std::clamp(noteEvent.semi + 12 * val(music(t, Spacing)), -120, 120);
    if (cell.pitch) {
        why = WrittenRest;
        noteEvent.hit = cell.pitch != 1;
        if (noteEvent.hit)
            noteEvent.semi = map.snap(cell.pitch - 128);
    }
    if (playback && !native && !cell.pitch) {
        arrange(t, j, l, noteEvent, why, vel);
        land(t, j, l, noteEvent, why);
        if (noteEvent.hit && yieldStep(t, j, l)) {
            noteEvent.hit = false;
            why = SpaceRest;
        }
    }
    // A local probability replaces generated chance. Rhythm masks, B rests
    // and explicit rests remain silent. Roll once per visit, before ratchets.
    if (playback && !display && cell.probability) {
        unsigned visit = l.pass * unsigned(l.period()) + l.index;
        unsigned roll = mix(0xb871u + l.p[Seed] * 101u + j * 997u + visit * 65537u);
        if (noteEvent.hit && int(roll % 100) >= Cell::chances[cell.probability]) {
            noteEvent.hit = false;
            why = ProbabilityMiss;
        }
    }
    // SET B captures the phrase before output limiting. Never bake a temporary
    // octave shift or an out-of-range rest into the stored pattern.
    if (playback && noteEvent.hit && !fitRegister(noteEvent.semi, val(RangeLow + t), val(RangeHigh + t))) {
        why = Outside;
        noteEvent.hit = false;
        noteEvent.tied = false;
    }
    if (cell.velocity)
        vel = cell.velocity;
    if (cell.repeats)
        repeatCount = cell.repeats;
    // Keep B neutral so recalling a capture cannot apply the accent twice.
    auto art = Articulation::unpack(playback && !takes[t].playing ? d.art[j].load() : 0);
    vel = art.velocity(vel);
    repeatCount = art.count(repeatCount, l.p[Seed], j, x.visits[j]);
    if (repeatCount > 1 || cell.gate || art.flam)
        noteEvent.tied = false;
    int gate = Cell::lengths[cell.gate];
    if (playback && !native && !cell.pitch && !gate) {
        int job = val(Ensemble + t);
        if (job == 4)
            gate = 97;
        if (job == 5 || job == 6 || job == 7)
            gate = std::min(l.p[Gate], job == 7 ? 25 : 44);
        if (val(Breath + t) && j % span == span - 2)
            gate = std::max(gate, l.p[Gate] + (98 - l.p[Gate]) * val(Breath + t) / 100);
    }
    bool odd = preview ? !x.odd : x.odd;
    float shift = stepDelay(t, cell, odd, noteEvent.delay);
    int from = playback ? grooveFrom(t) : -1;
    if (from >= 0) {
        const auto& donor = v[from].line;
        int i = j % std::max(1, donor.p[Length]);
        auto& sourceData = pattern[from];
        Cell c = Cell::unpack(sourceData.cell[i]);
        auto blend = [](int a, int b, int percent) { return (a * (100 - percent) + b * percent + 50) / 100; };
        if (int depth = val(GrooveTime + t)) {
            float human = donor.event(i, source(from), map.mode, map.root, map.weight, notes).delay;
            float target = stepDelay(from, c, odd, human);
            shift = (shift * (100 - depth) + target * depth) * .01f;
        }
        if (int depth = val(GrooveVel + t)) {
            int level = baseVelocity(from, i, donor.p[Seed]);
            auto b = Cell::unpack(sourceData.b[i]);
            if (b.pitch)
                level = blend(level, b.velocity, v[from].fx[Morph]);
            level = Articulation::unpack(sourceData.art[i]).velocity(c.velocity ? c.velocity : level);
            vel = blend(vel, level, depth);
        }
        if (int depth = val(GrooveGate + t)) {
            gate = blend(gate ? gate : l.p[Gate], c.gate ? Cell::lengths[c.gate] : donor.p[Gate], depth);
        }
    }
    if (playback && val(MacroInput) == 1)
        vel = std::clamp(vel + macroLevel() * val(music(t, Energy)) / 200, 1, 100);
    return {noteEvent, repeatCount, vel, gate, shift, 5 * art.flam, art, noteEvent.hit ? Played : why};
}
void perform(int code) {
    int t = (code >> 4) & 7, arg = code >> 8;
    auto& d = pattern[t];
    switch (code & 15) {
    case TakeAction:
        takeCommand(t, arg);
        break;
    case SaveIdea:
        rememberIdea(t);
        break;
    case EraseIdea:
        motifs[t].length = 0;
        put(music(t, Idea), 0);
        break;
    case PrintIdea:
        renderIdea(t);
        break;
    case RecallBars:
        recallBars(t);
        break;
    case QueuePart:
        nextPart = t;
        break;
    case FinishLoop:
        exitLoop = true;
        break;
    case CopyTrack:
        storeTrack(t, clipboard);
        saveComposition(t, clipMusic);
        for (int j = 0; j < 64; j++)
            clipPhrasing[j] = pattern[t].art[j].load() >> 7;
        clipboard[perTrack] = val(RoleAt + t);
        clipboard[perTrack + 1] = val(ReplyAt + t);
        clipboard[perTrack + 2] = val(PhraseAt + t);
        clipboard[perTrack + 3] = val(RangeLow + t);
        clipboard[perTrack + 4] = val(RangeHigh + t);
        for (int k = 0; k < lanes; k++)
            clipboard[perTrack + 5 + k] = val(grooveIds[k] + t);
        copied = t;
        break;
    case PasteTrack:
        if (copied >= 0 && !val(extra(t, Protect))) {
            loadTrack(t, clipboard);
            restoreComposition(t, clipMusic);
            for (int k = 0; k < lanes; k++)
                put(grooveIds[k] + t, clipboard[perTrack + 5 + k]);
            if (val(SpaceFrom + t) == t + 1)
                put(SpaceFrom + t, 0);
            if (val(GrooveSource + t) == t + 1)
                put(GrooveSource + t, 0);
            for (int j = 0; j < 64; j++)
                pattern[t].loadPhrasing(j, clipPhrasing[j]);
            put(RoleAt + t, clipboard[perTrack]);
            put(ReplyAt + t, clipboard[perTrack + 1]);
            put(PhraseAt + t, clipboard[perTrack + 2]);
            put(RangeLow + t, clipboard[perTrack + 3]);
            put(RangeHigh + t, clipboard[perTrack + 4]);
            if (val(trackParamId(t, Follow)) == t + 1)
                params[trackParamId(t, Follow)].setValue(0);
        }
        break;
    case CaptureB: {
        auto& src = source(t);
        for (int j = 0; j < v[t].line.p[Length]; j++) {
            auto s = sound(t, j, src, false);
            d.b[j] = Cell{s.event.hit ? std::clamp(s.event.semi - map.root + 128, 2, 255) : 1, s.repeats,
                          s.velocity}
                         .pack();
        }
        for (int j = v[t].line.p[Length]; j < 64; j++)
            d.b[j] = d.b[j % v[t].line.p[Length]].load();
        params[extra(t, Morph)].setValue(0);
        break;
    }
    case ClearB:
        for (auto& b : d.b)
            b = 0;
        params[extra(t, Morph)].setValue(0);
        break;
    case RecallSeed:
        if (arg <= 999999)
            v[t].pending = arg;
        break;
    case SaveScene:
        storeScene(t);
        break;
    case ClearEdits:
        for (auto& cell : d.cell)
            cell = 0;
        for (auto& rule : d.rule)
            rule = Always;
        for (auto& art : d.art)
            art = 0;
        break;
    }
}
void writePerformance(json_t* root) {
    writeComposition(root);
    auto tracks = json_array(), phrasing = json_array(), scenePhrasing = json_array();
    for (auto& d : pattern) {
        auto a = json_array();
        for (auto& x : d.cell)
            json_array_append_new(a, json_integer(x.load()));
        for (int j = 0; j < 64; j++)
            json_array_append_new(a, json_integer(d.savedB(j)));
        for (auto& x : d.history)
            json_array_append_new(a, json_integer(x.load()));
        json_array_append_new(tracks, a);
        auto p = json_array();
        for (auto& art : d.art)
            json_array_append_new(p, json_integer(art.load() >> 7));
        json_array_append_new(phrasing, p);
    }
    json_object_set_new(root, "steps", tracks);
    auto scenes = json_array(), grooves = json_array();
    for (auto& slot : bank) {
        auto a = json_array();
        if (slot.valid)
            for (auto& x : slot.data)
                json_array_append_new(a, json_integer(x.load()));
        json_array_append_new(scenes, a);
        auto g = json_array();
        if (slot.valid)
            for (auto& x : slot.groove)
                json_array_append_new(g, json_integer(x.load()));
        json_array_append_new(grooves, g);
        auto p = json_array();
        if (slot.valid)
            for (auto& x : slot.phrasing)
                json_array_append_new(p, json_integer(x.load()));
        json_array_append_new(scenePhrasing, p);
    }
    json_object_set_new(root, "scenes", scenes);
    json_object_set_new(root, "sceneGrooves", grooves);
    json_object_set_new(root, "phrasing", phrasing);
    json_object_set_new(root, "scenePhrasing", scenePhrasing);
}
void readPerformance(json_t* root) {
    resetPerformance();
    readComposition(root);
    for (int t = 0; t < 8; t++) {
        auto a = json_array_get(json_object_get(root, "steps"), t);
        if (json_array_size(a) == 136) {
            auto phrasing = json_array_get(json_object_get(root, "phrasing"), t);
            auto get = [&](int i) { return int(json_integer_value(json_array_get(a, i))); };
            for (int i = 0; i < 64; i++) {
                pattern[t].cell[i] = Cell::unpack(get(i)).pack();
                pattern[t].loadB(i, get(i + 64));
                pattern[t].loadPhrasing(i, json_integer_value(json_array_get(phrasing, i)));
            }
            for (int i = 0; i < 8; i++)
                pattern[t].history[i] = std::clamp(get(i + 128), -1, 999999);
        }
        auto scene = json_array_get(json_object_get(root, "scenes"), t);
        if (json_array_size(scene) == sceneSize) {
            for (int i = 0; i < sceneSize; i++)
                bank[t].data[i] = json_integer_value(json_array_get(scene, i));
            auto p = json_array_get(json_object_get(root, "scenePhrasing"), t);
            for (int i = 0; i < 512; i++)
                bank[t].phrasing[i] = json_integer_value(json_array_get(p, i)) & 32767;
            auto g = json_array_get(json_object_get(root, "sceneGrooves"), t);
            for (int i = 0; i < 8 * lanes; i++)
                bank[t].groove[i] = i < int(json_array_size(g))
                                        ? int(json_integer_value(json_array_get(g, i)))
                                        : grooveDefaults[i / 8];
            bank[t].valid = true;
        }
    }
}
