// Musical roles are reversible overlays. Stored notes, rests and FEEL edits win.
void configureEnsemble() {
    for (int t = 0; t < 8; t++) {
        auto p = std::to_string(t + 1) + " / ";
        configSwitch(Ensemble + t, 0, 7, 0, p + "Ensemble", {jobs, jobs + 8});
        configSwitch(ArpMode + t, 0, 15, 0, p + "Arp pattern", {arpNames, arpNames + 16});
        configParam(ArpSpan + t, 1, 3, 1, p + "Arp octaves")->snapEnabled = true;
        configParam(ArpOffset + t, 0, 15, 0, p + "Arp start offset")->snapEnabled = true;
        configParam(Breath + t, 0, 100, 0, p + "Breath", "%")->snapEnabled = true;
        configParam(Memory + t, 0, 100, 0, p + "Memory", "%")->snapEnabled = true;
        configSwitch(Colour + t, 0, 5, 0, p + "Borrow", {colours, colours + 6});
        configSwitch(Dialogue + t, 0, 5, 0, p + "Conversation", {dialogues, dialogues + 6});
        configSwitch(Journey + t, 0, 7, 0, p + "Journey", {journeys, journeys + 8});
    }
}
int arpNote(int t, int j, const Line& l) {
    int count = chord.count ? chord.count : 3;
    int i = arpIndex(val(ArpMode + t), j + val(ArpOffset + t), count * val(ArpSpan + t), l.p[Seed]);
    int pitch = 0;
    if (chord.count)
        pitch = chord.note[i % count];
    else {
        auto s = map.notes();
        int degree = std::max(0, chordDegree.load() - 1) + 2 * (i % 3);
        pitch = map.root + s[1 + degree % s[0]] + 12 * (degree / s[0]);
    }
    return std::clamp(pitch + 12 * (i / count + l.p[Octave]), -120, 120);
}
int energyAt(int t) {
    int mode = val(Journey + t), pos = formPos.load();
    if (!mode)
        return 50;
    if (mode == 7)
        return val(MacroInput) == 1 && inputs[WeightIn].isConnected() ? macroLevel() : 50;
    if (pos < 0)
        return 50;
    int beats = 4 * val(BarsAt + pos);
    int x = std::clamp(100 * (4 * (formBar.load() - 1) + wrap(clockCount - 1, 4)) / (beats - 1), 0, 100);
    switch (mode) {
    case 1:
        return x;
    case 2:
        return 100 - x;
    case 3:
        return 100 - std::abs(2 * x - 100);
    case 4:
        return 100 - std::abs((4 * x) % 200 - 100);
    case 5:
        return x * x / 100;
    default:
        return (100 - x) * (100 - x) / 100;
    }
}
int past(int t, int back, int slot) {
    if (barStart < 0 || recordedBars < back)
        return 0;
    return Cell::unpack(tape[t][wrap(barStart - 16 * back + wrap(slot, 16), historySize)]).pitch;
}
void arrange(int t, int j, const Line& l, Line::Event& noteEvent, int& why, int& vel) {
    int job = val(Ensemble + t), breath = val(Breath + t), memory = val(Memory + t), colour = val(Colour + t);
    int reply = val(Dialogue + t), journey = val(Journey + t);
    if (!(job || breath || memory || colour || reply || journey))
        return;
    int span = phraseSteps[val(PhraseAt + t)], pos = j % span, root = map.root;
    int degree = std::max(0, chordDegree.load() - 1);
    int from = l.p[Follow] - 1, energy = energyAt(t);
    unsigned pass = l.pass - (!l.index && l.pass ? 1u : 0u);
    unsigned h = mix(1291u * l.p[Seed] + pass * 5113u + j * 79u);
    auto rest = [&](int reason) {
        if (noteEvent.hit) {
            why = reason;
            noteEvent.hit = false;
        }
    };
    auto near = [&](int p) { return chord.count ? chord.voice(p, 1, 0) : map.snap(p - root); };
    auto tonic = [&](int p) {
        return chord.count ? chord.voice(p, 2, l.p[Octave]) : voiceChord(map.notes(), root, p, degree, 2);
    };
    auto test = [&](int amount) { return int(h % 100) < amount; };
    int slot = int(std::round(4 * j / rates[l.p[Rate]])) % 16;
    if (job == 1) {
        noteEvent.semi = tonic(root + 12 * (l.p[Octave] - 1));
        if (!chord.count && pos == span - 1 && test(40))
            noteEvent.semi = shiftDegree(map.notes(), root, noteEvent.semi, -1);
        if (pos == 0)
            vel += 12;
    } else if (job == 2) {
        if (pos == span - 1)
            noteEvent.semi =
                chord.count ? near(noteEvent.semi) : voiceChord(map.notes(), root, noteEvent.semi, degree, 1);
        if (pos == 0)
            vel += 8;
    } else if (job == 3) {
        int src = from >= 0 && from != t ? from : (t ? 0 : 1);
        int p = recordingExternal ? 0 : past(src, 1, slot);
        if (p > 1)
            noteEvent.semi = near(2 * (root + 12 * l.p[Octave]) - (p - 128));
        else
            noteEvent.semi = near(2 * (root + 12 * l.p[Octave]) - noteEvent.semi);
    } else if (job == 4) {
        int part = t % 3;
        noteEvent.semi = chord.count
                             ? chordPitch(noteEvent.semi, 2 + part, l.p[Octave])
                             : voiceChord(map.notes(), root, root + 12 * l.p[Octave], degree, 2 + part);
        if (pos && pos % 4)
            rest(RoleRest);
    } else if (job == 5)
        noteEvent.semi = arpNote(t, j, l);
    else if (job == 6) {
        noteEvent.semi = tonic(root + 12 * l.p[Octave]);
        vel += pos ? -8 : 10;
    } else if (job == 7) {
        if (pos < span - 2 || !test(45 + energy / 2))
            rest(RoleRest);
        noteEvent.semi = near(noteEvent.semi + 12);
        vel -= 18;
    }
    if (journey) {
        vel += (energy - 50) * (job == 1 ? 1 : 2) / 4;
        if (pos && job != 4 && test(std::max(0, 55 - energy)))
            rest(RoleRest);
        if ((job == 2 || job == 5 || job == 7) && energy > 65 && test(energy - 60))
            noteEvent.semi += 12;
    }
    if (memory && recordedBars >= 4 && !recordingExternal) {
        int p = past(t, 4, slot);
        if (p > 1 && test(memory))
            noteEvent.semi = near(p - 128);
        if (p == 1 && test(memory))
            rest(RecallRest);
    }
    if (reply && from >= 0 && from != t && recordedBars && !recordingExternal) {
        int prev = 0, last = 0;
        for (int k = 15; k >= 0; k--) {
            int p = past(from, 1, k);
            if (p > 1) {
                if (last) {
                    prev = p;
                    break;
                }
                last = p;
            }
        }
        if (last) {
            if (reply == 1 && prev && pos == 1)
                noteEvent.semi = near(last - 128 + (last - prev));
            if (reply == 2 && past(from, 1, slot) <= 1)
                rest(ReplyRest);
            if (reply == 3 && pos == 0)
                noteEvent.semi = near(last - 128 + (last >= prev ? 2 : -2));
            if (reply == 4 && pos == span - 1)
                noteEvent.semi = tonic(last - 128);
            if (reply == 5 && pos < span / 2)
                rest(ReplyRest);
        }
    }
    if (colour && !chord.count && job != 5 && !(chordDegree.load() && val(RoleAt + t))) {
        int pc = wrap(noteEvent.semi - root, 12);
        if (colour <= 3) {
            int mode = colour == 1 ? 9 : colour == 2 ? 4 : 5;
            int best = 12;
            for (int k = 1; k <= scales[mode][0]; k++) {
                int delta = wrap(scales[mode][k] - pc + 6, 12) - 6;
                if (std::abs(delta) < std::abs(best))
                    best = delta;
            }
            noteEvent.semi += colour == 3 && pc == 2                                  ? -1
                              : (colour == 1 && pc == 10) || (colour == 2 && pc == 8) ? 1
                                                                                      : best;
        }
        if (colour == 4 && test(35)) {
            if (pc == 3 || pc == 8)
                ++noteEvent.semi;
            else if (pc == 4 || pc == 9)
                --noteEvent.semi;
        }
        if (colour == 5 && pos == span - 2)
            noteEvent.semi = tonic(noteEvent.semi) - 1;
        if (colour == 5 && pos == span - 1)
            noteEvent.semi = tonic(noteEvent.semi);
    }
    if (breath) {
        int peers = 0;
        for (int u = 0; u < 8; u++)
            if (u != t && priorGate[u])
                ++peers;
        int edge = std::min(span - pos, l.p[Length] - j);
        int gap = edge == 1 ? breath : edge == 2 ? breath / 4 : pos ? breath * peers / 18 : 0;
        if (int(mix(h + 17) % 100) < gap)
            rest(BreathRest);
        if (edge == 2)
            vel -= breath / 8;
    }
    // Prefer a distinct register above a sounding bass, within the user's limits.
    if (job == 2 || job == 3 || job == 4 || job == 7) {
        for (int u = 0; u < 8; u++)
            if (t != u && priorGate[u]) {
                int floor = priorNote[u];
                if (val(Ensemble + u) == 1 && noteEvent.semi <= floor) {
                    int up = noteEvent.semi + 12 * (1 + (floor - noteEvent.semi) / 12);
                    if (up <= val(RangeHigh + t))
                        noteEvent.semi = up;
                } else if (u < t && noteEvent.semi == floor && noteEvent.semi + 12 <= val(RangeHigh + t))
                    noteEvent.semi += 12;
            }
    }
    noteEvent.semi = std::clamp(noteEvent.semi, -120, 120);
    vel = std::clamp(vel, 1, 100);
}
bool priorGate[8]{};
int priorNote[8]{};
// Score completed two-bar windows one track at a time. Nothing runs in the UI thread.
struct Find {
    std::atomic<int> end{-1};
    int score = 0;
};
Find finds[8][3];
std::atomic<int> barNumber{0};
int nextScan = 8;
void scoreBars(int t) {
    if (recordedBars < 2)
        return;
    int same = 0, changes = 0, notes = 0, sync = 0, last = 0;
    for (int j = 0; j < 16; j++) {
        int a = past(t, 2, j), b = past(t, 1, j);
        if (a > 1 && b > 1 && a == b)
            ++same;
        if ((a > 1) != (b > 1))
            ++changes;
        if (b > 1) {
            notes++;
            last = b;
            if (j % 4)
                ++sync;
        }
    }
    int scores[] = {same >= 2 && same < 16 ? same : 0, changes >= 2 && notes ? changes + sync : 0,
                    notes >= 2 && wrap(last - 128 - map.root, 12) == 0 ? 1 + sync : 0};
    for (int k = 0; k < 3; k++) {
        auto& f = finds[t][k];
        if (f.end < 0 || barNumber - f.end > 62) {
            f.end = -1;
            f.score = 0;
        }
        if (scores[k] && scores[k] >= f.score) {
            f.score = scores[k];
            f.end = barNumber.load();
        }
    }
}
