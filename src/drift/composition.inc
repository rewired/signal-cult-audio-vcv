// Track-local development. Never read a processed follower recursively.
Composition motifs[8], clipMusic;
int nextPart = -1, repetition = 0, lastCVScene = -1;
bool exitLoop = false, finished = false;
std::atomic<int> partRepeat{1};
void configureComposition() {
    auto number = [&](int id, int lo, int hi, int initial, std::string name) {
        auto q = configParam(id, lo, hi, initial, name);
        q->snapEnabled = true;
        return q;
    };
    for (int t = 0; t < 8; t++) {
        std::string prefix = "Track " + std::to_string(t + 1) + " / ";
        for (int i = 0; i < MusicalCount; i++) {
            auto s = musicalSpec[i];
            number(music(t, i), s.lo, s.hi, s.initial, prefix + s.name);
        }
        configSwitch(Landing + t, 0, 3, 0, prefix + "Land on", {"Off", "Root", "Third", "Rest"})
            ->randomizeEnabled = false;
        number(SpaceFrom + t, 0, 8, 0, prefix + "Leave space for")->randomizeEnabled = false;
        number(SpaceDepth + t, 0, 100, 100, prefix + "Leave space %");
        prefix = "Part " + std::to_string(t + 1) + " / ";
        number(RepeatsAt + t, 1, 8, 1, prefix + "Plays");
        number(JumpAt + t, 0, 8, 0, prefix + "Jump to");
        configSwitch(TransitionAt + t, 0, 3, 0, prefix + "Transition", {transitions, transitions + 4});
        configSwitch(TitleAt + t, 0, 11, 0, prefix + "Name", {partNames, partNames + 12});
        configSwitch(SceneName + t, 0, 11, 0, "Scene " + std::to_string(t + 1) + " name",
                     {partNames, partNames + 12});
    }
    number(LoopFrom, 1, 8, 1, "Loop from part");
    number(LoopThrough, 1, 8, 8, "Loop through part");
    configSwitch(Ending, 0, 1, 0, "At end", {"Keep playing", "Stop transport"});
    configSwitch(MacroInput, 0, 4, 0, "WT assignment", {macros, macros + 5});
    configSwitch(WideSeed, 0, 1, 0, "Seed CV range", {"0-999", "0-999999"});
    configSwitch(LinkLeft, 0, 1, 0, "Follow adjacent Drift", {"Off", "On"});
    configSwitch(RecordExternal, 0, 1, 0, "Capture source", {"Internal", "CHRD + FILL IN"});
    number(CaptureBack, 0, 63, 0, "Skip recent bars");
    number(CaptureBars, 1, 4, 1, "Bars to recall");
}
void resetComposition() {
    for (auto& d : motifs)
        d.length = 0;
    nextPart = lastCVScene = -1;
    exitLoop = finished = false;
    repetition = 0;
    partRepeat = 1;
    resetHistory();
    for (auto& a : takes)
        a.clear();
}
int macroLevel() {
    float v = inputs[WeightIn].getVoltage();
    return std::isfinite(v) ? int(std::round(clamp(v, 0.f, 10.f) * 10)) : 0;
}
void copyNotes(const Composition& from, Composition& to) {
    int n = from.length;
    for (int j = 0; j < n; j++)
        to.notes[j] = from.notes[j].load();
    to.length = n;
}
void saveComposition(int t, Composition& target) {
    for (int i = 0; i < MusicalCount; i++)
        target.settings[i] = val(music(t, i));
    copyNotes(motifs[t], target);
}
void restoreComposition(int t, const Composition& from) {
    for (int i = 0; i < MusicalCount; i++)
        put(music(t, i), from.settings[i]);
    copyNotes(from, motifs[t]);
}
void rememberIdea(int t) {
    auto& m = motifs[t];
    auto& l = v[t].line;
    int n = l.p[Length];
    for (int j = 0; j < n; j++) {
        auto e = sound(t, j, source(t), false).event;
        m.notes[j] = e.hit ? std::clamp(e.semi - map.root + 128, 2, 255) : 1;
    }
    m.length = n;
    put(music(t, Idea), 1);
}
void renderIdea(int t) {
    if (val(extra(t, Protect)))
        return;
    int n = v[t].line.p[Length], notes[64]{};
    for (int j = 0; j < n; j++) {
        auto c = Cell::unpack(pattern[t].cell[j]);
        auto e = sound(t, j, source(t), true, nullptr, true).event;
        c.pitch = e.hit ? std::clamp(e.semi - map.root + 128, 2, 255) : 1;
        notes[j] = c.pack();
    }
    for (int j = 0; j < n; j++)
        pattern[t].cell[j] = notes[j];
}
void compose(int t, int j, const Line& l, Line::Event& noteEvent) {
    auto get = [&](int c) { return val(music(t, c)); };
    int root = map.root, n = l.p[Length], span = phraseSteps[val(PhraseAt + t)];
    const int* scale = map.notes();
    int follow = l.p[Follow] - 1, rel = get(Relation);
    if (rel && follow >= 0 && follow != t) {
        auto& f = v[follow].line;
        int k = j % std::max(1, f.p[Length]);
        auto other = sound(follow, k, source(follow), true, nullptr, true, true).event;
        if (rel == 1 || rel == 2) {
            int p = rel == 2 ? map.snap(root - other.semi) : map.snap(other.semi - root);
            noteEvent.semi = shiftDegree(scale, root, p, get(Interaction));
        } else if (rel == 3)
            noteEvent.hit = !other.hit;
        else
            noteEvent.hit = noteEvent.hit && !other.hit;
    }
    unsigned pass = l.pass - (!l.index && l.pass ? 1u : 0u);
    int cycle = get(ReturnAfter);
    bool home = cycle && (pass + 1) % cycle == 0;
    int mode = get(Idea), len = motifs[t].length;
    if (mode && len) {
        int k = j % len;
        if (!home) {
            if (mode == 3)
                k = len - 1 - k;
            if (mode == 4)
                k = (j / 2) % len;
            if (mode == 5)
                k = j % std::min(len, get(Fragment));
        }
        int p = motifs[t].notes[k];
        noteEvent.hit = p > 1;
        if (noteEvent.hit) {
            int offset = p - 128;
            if (mode == 2 && !home) {
                for (int q = 0; q < len; q++) {
                    int pivot = motifs[t].notes[q];
                    if (pivot > 1) {
                        offset = 2 * (pivot - 128) - offset;
                        break;
                    }
                }
            }
            noteEvent.semi = map.snap(offset);
            if (!home)
                noteEvent.semi = shiftDegree(scale, root, noteEvent.semi,
                                             get(TransposeIdea) + (mode == 6 && j % 4 == 2 ? 1 : 0));
        }
    }
    if (home)
        return;
    int distance = get(Distance), tension = get(Tension), gravity = get(Gravity), shape = get(Contour);
    if (val(MacroInput) == 2)
        tension = macroLevel();
    if (val(MacroInput) == 3)
        distance = (macroLevel() * 7 + 50) / 100;
    unsigned h = mix(731u + l.p[Seed] * 113u + j * 109u + pass * 997u);
    int steps = 0;
    if (shape && n > 1) {
        float u = float(j) / (n - 1);
        if (shape >= 3)
            u = 1 - std::abs(2 * u - 1);
        steps = int(std::round((u - .5f) * 6)) * (shape == 2 || shape == 4 ? -1 : 1);
    }
    if (distance && int(h % 100) >= get(Stability)) {
        int amount = int(mix(h + 3) % 100) < get(Surprise) ? distance : 1 + int(mix(h + 2) % distance);
        steps += (h & 256) ? amount : -amount;
    }
    int pos = j % span;

    if (steps)
        noteEvent.semi = shiftDegree(scale, root, map.snap(noteEvent.semi - root), steps);
    if (gravity && int(mix(h + 4) % 100) < gravity)
        noteEvent.semi =
            chord.count ? chord.voice(noteEvent.semi, 1, 0)
                        : voiceChord(scale, root, noteEvent.semi, std::max(0, chordDegree.load() - 1), 1);
    // One decision for the pair. Approach a stable target from a neighbor
    // or suspend the preceding degree, then resolve at the phrase boundary.
    unsigned pair = mix(503u + l.p[Seed] * 29u + (j / span) * 73u + pass * 311u);
    if (pos >= span - 2 && int(pair % 100) < tension) {
        int anchor = 12 * l.p[Octave] + root;
        int target = chord.count ? chord.voice(anchor, 1, 0)
                                 : voiceChord(scale, root, anchor, std::max(0, chordDegree.load() - 1), 2);
        noteEvent.semi = target;
        if (pos == span - 2) {
            int dir = (pair & 256) ? 1 : -1;
            noteEvent.semi = shiftDegree(scale, root, map.snap(target - root), dir);
            if ((pair & 512) && j > 0) {
                auto previous = l.event(j - 1, source(t), map.mode, root, map.weight, scale);
                if (previous.semi != target && std::abs(previous.semi - target) <= 3)
                    noteEvent.semi = previous.semi;
            }
        }
    }
}
void writeComposition(json_t* root) {
    auto all = json_array();
    auto append = [&](Composition& c, bool scene) {
        auto a = json_array();
        if (scene)
            for (auto& x : c.settings)
                json_array_append_new(a, json_integer(x.load()));
        int len = std::clamp(c.length.load(std::memory_order_relaxed), 0, 64);
        for (int j = 0; j < len; j++)
            json_array_append_new(a, json_integer(c.notes[j].load(std::memory_order_relaxed)));
        json_array_append_new(all, a);
    };
    for (auto& c : motifs)
        append(c, false);
    for (auto& s : bank)
        for (auto& c : s.composition) {
            if (s.valid)
                append(c, true);
            else
                json_array_append_new(all, json_array());
        }
    json_object_set_new(root, "motifs", all);
}
void readComposition(json_t* root) {
    auto all = json_object_get(root, "motifs");
    for (int i = 0; i < 72; i++) {
        auto a = json_array_get(all, i);
        auto& c = i < 8 ? motifs[i] : bank[i / 8 - 1].composition[i % 8];
        int skip = i < 8 ? 0 : MusicalCount;
        int size = int(json_array_size(a));
        for (int j = 0; j < skip; j++)
            c.settings[j] =
                size >= skip ? int(json_integer_value(json_array_get(a, j))) : musicalSpec[j].initial;
        int n = std::clamp(size - skip, 0, 64);
        for (int j = 0; j < n; j++)
            c.notes[j] = std::clamp(int(json_integer_value(json_array_get(a, j + skip))), 1, 255);
        c.length = n;
    }
}
