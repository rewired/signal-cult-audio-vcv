// B is a temporary overlay. Saving, copying and storing a scene always read A.
struct Take {
    int cells[32]{}, before[32]{}, art[32]{}, rules[32]{}, length = 0, rate = 0, direction = 0;
    std::atomic<bool> ready{false}, playing{false}, undo{false};
    std::atomic<int> queued{-1};
    void clear() {
        ready = playing = undo = false;
        queued = -1;
    }
} takes[8];
void takeCommand(int t, int action) {
    auto& a = takes[t];
    auto& d = pattern[t];
    if (action == Grab || action >= 6) {
        int skip = action == Grab ? 0 : barNumber.load() - (action - 6);
        if (skip < 0 || skip + 2 > recordedBars)
            return;
        if (recordedBars < 2 || barStart < 0 || a.playing || a.undo)
            return;
        for (int j = 0; j < 32; j++) {
            Cell c = Cell::unpack(tape[t][wrap(barStart - 32 - 16 * skip + j, historySize)]);
            if (c.pitch > 1)
                c.pitch = std::clamp(c.pitch - map.root, 2, 255);
            a.cells[j] = c.pack();
        }
        a.ready = true;
        a.queued = Audition;
        return;
    }
    if (action == UndoTake) {
        if (!a.undo || val(extra(t, Protect)))
            return;
        // Do not overwrite any edits made after Keep.
        if (val(trackParamId(t, Length)) != 32 || val(trackParamId(t, Rate)) != 20 ||
            val(trackParamId(t, Direction)))
            return;
        for (int j = 0; j < 32; j++)
            if (d.cell[j] != a.cells[j] || d.art[j] || d.rule[j])
                return;
        for (int j = 0; j < 32; j++) {
            d.cell[j] = a.before[j];
            d.art[j] = a.art[j];
            d.rule[j] = a.rules[j];
        }
        put(trackParamId(t, Length), a.length);
        put(trackParamId(t, Rate), a.rate);
        put(trackParamId(t, Direction), a.direction);
        a.clear();
        restartLine(t);
        return;
    }
    if (action == Discard && a.undo) {
        a.clear();
        return;
    }
    if (!a.ready)
        return;
    if (action == Keep) {
        if (val(extra(t, Protect)))
            return;
        a.length = val(trackParamId(t, Length));
        a.rate = val(trackParamId(t, Rate));
        a.direction = val(trackParamId(t, Direction));
        for (int j = 0; j < 32; j++) {
            a.before[j] = d.cell[j];
            a.art[j] = d.art[j];
            a.rules[j] = d.rule[j];
            d.cell[j] = a.cells[j];
            d.art[j] = 0;
            d.rule[j] = Always;
        }
        put(trackParamId(t, Length), 32);
        put(trackParamId(t, Rate), 20);
        put(trackParamId(t, Direction), 0);
        if (!a.playing)
            restartLine(t);
        a.clear();
        a.undo = true;
    } else if (action == Discard) {
        if (a.playing)
            restartLine(t);
        a.clear();
    } else
        a.queued = action;
}
void restartLine(int t) {
    auto& x = v[t];
    x.started = false;
    x.phase = 0;
    x.line.lastSeed = -1;
    x.resetRules();
    x.chordWait = 0;
    for (auto& why : view[t].why)
        why = Unheard;
}
void switchTakes() {
    for (int t = 0; t < 8; t++) {
        auto& a = takes[t];
        int next = a.queued.exchange(-1);
        if (a.ready && next >= 0) {
            a.playing = next == Audition;
            restartLine(t);
        }
    }
}
int playedCell(int t, int j) {
    return takes[t].playing ? takes[t].cells[j % 32] : pattern[t].cell[j].load();
}
int playedRule(int t, int j) {
    return takes[t].playing ? Always : pattern[t].rule[j].load();
}
// The donor contributes its native grid, never another space decision.
bool yieldStep(int t, int j, const Line& l) {
    int from = val(SpaceFrom + t) - 1, depth = val(SpaceDepth + t);
    if (from < 0 || from == t || !depth)
        return false;
    auto& donor = v[from].line;
    if (donor.p[Mute] || donor.sleeping || (val(Solo) && val(Solo) != from + 1))
        return false;
    int k = j % std::max(1, donor.p[Length]);
    if (!sound(from, k, source(from), true, nullptr, true, true).event.hit)
        return false;
    unsigned pass = l.pass - (!l.index && l.pass ? 1u : 0u);
    return int(mix(l.p[Seed] * 997u + j * 73u + pass * 65537u) % 100) < depth;
}
void land(int t, int j, const Line& l, Line::Event& noteEvent, int& why) {
    int mode = val(Landing + t), span = phraseSteps[val(PhraseAt + t)];
    int end = std::min(l.p[Length], (j / span + 1) * span) - 1;
    if (!mode || j < end - 1 || !noteEvent.hit)
        return;
    if (mode == 3) {
        if (j == end) {
            noteEvent.hit = false;
            why = LandingRest;
        }
        return;
    }
    if (j != end && Cell::unpack(playedCell(t, end)).pitch)
        return;
    int target =
        voiceChord(map.notes(), map.root, noteEvent.semi, std::max(0, chordDegree.load() - 1), mode + 1);
    if (chord.count)
        target = chord.voice(target, 1, 0);
    if (j != end) {
        if (noteEvent.semi == target)
            return;
        int approach = shiftDegree(map.notes(), map.root, target, noteEvent.semi < target ? -1 : 1);
        target = chord.count ? chord.voice(approach, 1, 0) : approach;
    }
    if (fitRegister(target, val(RangeLow + t), val(RangeHigh + t)))
        noteEvent.semi = target;
}
