#pragma once
// Keep the complete 0.0.1 parameter block intact. New controls are append-only.
enum Extra { Swing, Repeats, Pulses, Rotation, Velocity, Spread, Morph, Protect, ExtraCount };
constexpr int GlobalSwing = Base + 8 * trackParamCount, Mask = GlobalSwing + 1, Quant = Mask + 1,
              More = Quant + 1;
constexpr int extra(int t, int c) {
    return More + t * ExtraCount + c;
}
constexpr Spec extraSpec[] = {{"Swing %", -45, 45, 0},    {"Ratchets", 1, 8, 1},
                              {"Euclid hits", 0, 64, 0},  {"Euclid shift", -63, 63, 0},
                              {"Velocity %", 1, 100, 80}, {"Velocity spread %", 0, 100, 20},
                              {"A/B morph %", 0, 100, 0}, {"Track lock", 0, 1, 0}};
enum { RootIn = 13, WeightIn, OctaveIn, HumanizeIn, ChordIn, FillIn, InputCount };
constexpr int VelOut = 33;
constexpr int customMode = 13;
constexpr int Page = extra(8, 0);
// FORM is patch-wide. Its controls follow the original parameter block.
enum FormParam {
    FormOn = Page + 1,
    FormLoop,
    SceneAt,
    BarsAt = SceneAt + 8,
    ChordAt = BarsAt + 8,
    RoleAt = ChordAt + 8,
    ReplyAt = RoleAt + 8,
    PhraseAt = ReplyAt + 8,
    ChordTiming = PhraseAt + 8,
    VoiceLeading,
    RangeLow,
    RangeHigh = RangeLow + 8,
    FillButton = RangeHigh + 8,
    GrooveSource,
    GrooveTime = GrooveSource + 8,
    GrooveVel = GrooveTime + 8,
    GrooveGate = GrooveVel + 8,
    FillStyle = GrooveGate + 8,
    ComposeBase = FillStyle + 8
};
enum Musical {
    Contour,
    Gravity,
    Tension,
    VoiceShift,
    Spacing,
    Idea,
    Fragment,
    TransposeIdea,
    Relation,
    Distance,
    Stability,
    Surprise,
    ReturnAfter,
    Energy,
    Interaction,
    MusicalCount
};
inline constexpr Spec musicalSpec[] = {{"Contour", 0, 4, 0},
                                       {"Gravity %", 0, 100, 0},
                                       {"Tension %", 0, 100, 0},
                                       {"Chord inversion", 0, 4, 0},
                                       {"Voice spacing (octaves)", -2, 2, 0},
                                       {"Motif", 0, 6, 0},
                                       {"Fragment steps", 1, 16, 4},
                                       {"Transpose motif (degrees)", -12, 12, 0},
                                       {"Relate", 0, 4, 0},
                                       {"Distance (degrees)", 0, 7, 0},
                                       {"Stability %", 0, 100, 50},
                                       {"Surprise %", 0, 100, 0},
                                       {"Return every N passes", 0, 16, 0},
                                       {"Energy response %", -100, 100, 0},
                                       {"Relation interval (degrees)", -12, 12, 0}};
constexpr int music(int t, int c) {
    return ComposeBase + t * MusicalCount + c;
}
enum {
    RepeatsAt = ComposeBase + 8 * MusicalCount,
    JumpAt = RepeatsAt + 8,
    TransitionAt = JumpAt + 8,
    TitleAt = TransitionAt + 8,
    SceneName = TitleAt + 8,
    LoopFrom = SceneName + 8,
    LoopThrough,
    Ending,
    MacroInput,
    WideSeed,
    LinkLeft,
    RecordExternal,
    CaptureBack,
    CaptureBars,
    Landing,
    SpaceFrom = Landing + 8,
    SpaceDepth = SpaceFrom + 8,
    Ensemble = SpaceDepth + 8,
    ArpMode = Ensemble + 8,
    ArpSpan = ArpMode + 8,
    ArpOffset = ArpSpan + 8,
    Breath = ArpOffset + 8,
    Memory = Breath + 8,
    Colour = Memory + 8,
    Dialogue = Colour + 8,
    Journey = Dialogue + 8,
    paramCount = Journey + 8
};
inline constexpr const char* partNames[] = {"Auto",  "Intro", "Verse", "Hook", "Chorus", "Bridge",
                                            "Build", "Drop",  "Break", "Solo", "Outro",  "End"};
inline constexpr const char* transformations[] = {"Off",        "Original", "Invert",  "Reverse",
                                                  "Stretch x2", "Fragment", "Ornament"};
inline constexpr const char* relations[] = {"Off", "Parallel", "Contrary", "Answer rests", "Interlock"};
inline constexpr const char* contours[] = {"Off", "Rise", "Fall", "Arch", "Valley"};
inline constexpr const char* transitions[] = {"None", "Fill last bar", "Break last bar", "Stop after part"};
inline constexpr const char* macros[] = {"Weight", "Energy", "Tension", "Motif distance", "Scene"};
struct Composition {
    std::atomic<int> settings[MusicalCount]{}, notes[64]{}, length{0};
};
inline constexpr int grooveIds[] = {GrooveSource, GrooveTime, GrooveVel, GrooveGate, FillStyle, Landing,
                                    SpaceFrom,    SpaceDepth, Ensemble,  ArpMode,    ArpSpan,   ArpOffset,
                                    Breath,       Memory,     Colour,    Dialogue,   Journey};
inline constexpr int grooveDefaults[] = {0, 100, 100, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0, 0, 0, 0};
constexpr int lanes = sizeof(grooveIds) / sizeof(*grooveIds);
static_assert(lanes == sizeof(grooveDefaults) / sizeof(*grooveDefaults));
inline constexpr const char* jobs[] = {"Free", "Bass", "Lead", "Counter", "Pad", "Arp", "Pulse", "Ornament"};
inline constexpr const char* arpNames[] = {
    "Up",    "Down",    "Pendulum",   "Bounce",     "Random", "Low pedal", "High pedal",   "Alberti",
    "Climb", "Descend", "Outside in", "Inside out", "Pairs",  "Skip",      "Mirror steps", "Orbit"};
inline constexpr const char* colours[] = {"Scale",    "Harmonic minor", "Dorian",
                                          "Phrygian", "Borrowed",       "Chromatic approach"};
inline constexpr const char* dialogues[] = {"Off",      "Last interval", "Quote rhythm",
                                            "Complete", "Resolve",       "Wait"};
inline constexpr const char* journeys[] = {"Off",  "Rise",     "Fall",    "Arch",
                                           "Wave", "Suspense", "Release", "WT energy"};
inline int arpIndex(int mode, int j, int n, unsigned seed) {
    if (n < 2)
        return 0;
    int i = j % n, turn = j % (2 * n - 2), pedal = 1 + (j / 2) % (n - 1);
    switch (mode) {
    case 1:
        return n - 1 - i;
    case 2:
        return turn < n ? turn : 2 * n - 2 - turn;
    case 3:
        return j / n % 2 ? n - 1 - i : i;
    case 4:
        return mix(seed * 733u + j) % n;
    case 5:
        return j % 2 ? pedal : 0;
    case 6:
        return j % 2 ? n - 1 - pedal : n - 1;
    case 7:
        return j % 4 == 0 ? 0 : j % 4 == 2 ? n / 2 : n - 1;
    case 8:
        return (j / 3 + j % 3) % n;
    case 9:
        return n - 1 - (j / 3 + j % 3) % n;
    case 10:
        return i % 2 ? n - 1 - i / 2 : i / 2;
    case 11:
        return wrap((n - 1) / 2 + (i % 2 ? (i + 1) / 2 : -i / 2), n);
    case 12:
        return (j / 2 + 2 * (j % 2)) % n;
    case 13:
        return (i * 2 + (n % 2 ? 0 : i / (n / 2))) % n;
    case 14:
        return wrap(j / 4 + (j % 4 == 1 ? 2 : j % 4 == 3 ? -1 : 0), n);
    case 15:
        return wrap((j / 3) + (j % 3 == 1 ? n / 2 : j % 3 == 2 ? -1 : 0), n);
    default:
        return i;
    }
}
inline constexpr const char* fillNames[] = {"OFF", "DOUBLE", "RUSH", "FLAM", "BREAK"};
// Pitch limits are patch-wide per track. Preserve pitch class, including
// non-scale chord tones. A narrow window may contain no matching octave.
inline bool fitRegister(int& pitch, int low, int high) {
    if (pitch < low)
        pitch = low + wrap(pitch - low, 12);
    else if (pitch > high)
        pitch = high - wrap(high - pitch, 12);
    return pitch >= low && pitch <= high;
}
inline std::string registerName(int semitone) {
    int pc = wrap(semitone, 12);
    return std::string(keys[pc]) + std::to_string(4 + (semitone - pc) / 12);
}
struct RegisterQuantity : engine::ParamQuantity {
    std::string getDisplayValueString() override {
        int value = int(std::round(getValue()));
        return value == int(defaultValue) ? "Open" : registerName(value);
    }
    void setDisplayValueString(std::string text) override {
        text = string::uppercase(text);
        if (text == "OPEN") {
            setValue(defaultValue);
            return;
        }
        if (text.size() < 2 || text.size() > 5)
            return;
        auto pos = std::string("CDEFGAB").find(text[0]);
        if (pos == std::string::npos)
            return;
        const int names[] = {0, 2, 4, 5, 7, 9, 11};
        int pc = names[pos];
        size_t i = 1;
        if (text[i] == '#') {
            ++pc;
            ++i;
        } else if (text[i] == 'B') {
            --pc;
            ++i;
        }
        bool negative = text[i] == '-';
        if (negative)
            ++i;
        if (i >= text.size())
            return;
        int octave = 0;
        for (; i < text.size(); ++i) {
            if (text[i] < '0' || text[i] > '9')
                return;
            octave = octave * 10 + text[i] - '0';
        }
        int n = ((negative ? -octave : octave) - 4) * 12 + pc;
        if (n >= -120 && n <= 120)
            setValue(n);
    }
};
inline constexpr const char* roles[] = {"Free", "Triad", "Root", "Third", "Fifth", "Seventh", "Ninth"};
inline constexpr const char* externalRoles[] = {"Free",    "Nearest", "Bass",   "Voice 2",
                                                "Voice 3", "Voice 4", "Voice 5"};

// Preserve the played inversion, including doubled voices. No heap work in process().
struct InputChord {
    int note[16]{}, count = 0;
    void read(const engine::Input& port) {
        count = 0;
        for (int i = 0; i < port.channels && i < 16; i++) {
            float volts = port.voltages[i];
            if (!std::isfinite(volts))
                continue;
            int n = int(std::round(std::clamp(volts, -10.f, 10.f) * 12));
            int j = count++;
            while (j && note[j - 1] > n) {
                note[j] = note[j - 1];
                --j;
            }
            note[j] = n;
        }
    }
    int voice(int pitch, int role, int octave) const {
        if (!count || !role)
            return pitch;
        if (role >= 2)
            return std::clamp(note[(role - 2) % count] + 12 * octave, -120, 120);
        int best = pitch, distance = 100;
        for (int i = 0; i < count; i++) {
            int delta = wrap(note[i] - pitch + 6, 12) - 6;
            if (pitch + delta > 120)
                delta -= 12;
            if (pitch + delta < -120)
                delta += 12;
            if (std::abs(delta) < distance) {
                distance = std::abs(delta);
                best = pitch + delta;
            }
        }
        return best;
    }
};
// Joint voicing for the two inner parts, before per-track octave offsets.
// Keep a fixed register around the opening chord so repeating progressions
// cannot walk the harmony up or down the keyboard indefinitely.
struct InnerVoices {
    int low = 0, high = 0, anchorLow = 0, anchorHigh = 0;
    bool ready = false;
    void follow(const InputChord& chord) {
        if (chord.count < 3) {
            ready = false;
            return;
        }
        unsigned tones = 0;
        for (int i = 1; i < chord.count; i++)
            tones |= 1u << wrap(chord.note[i], 12);
        tones &= ~(1u << wrap(chord.note[0], 12));
        if (!(tones & (tones - 1))) {
            ready = false;
            return;
        }
        if (!ready) {
            anchorLow = low = chord.note[1];
            anchorHigh = high = chord.note[2];
        }
        auto valid = [&](int p) { return (tones >> wrap(p, 12)) & 1u; };
        if (low < high && valid(low) && valid(high) && wrap(high - low, 12)) {
            ready = true;
            return;
        }
        int best = 1000000, nextLow = low, nextHigh = high;
        for (int a = std::max(-120, anchorLow - 12); a <= std::min(120, anchorLow + 12); a++) {
            if (!valid(a))
                continue;
            for (int b = std::max(a + 1, anchorHigh - 12); b <= std::min(120, anchorHigh + 12); b++) {
                if (!valid(b) || !wrap(b - a, 12))
                    continue;
                int x = std::abs(a - low), y = std::abs(b - high);
                // Priorities: retain common tones, minimize total travel, balance leaps.
                int cost = 2000 * ((x != 0) + (y != 0)) + 32 * (x + y) + std::max(x, y);
                if (cost < best) {
                    best = cost;
                    nextLow = a;
                    nextHigh = b;
                }
            }
        }
        low = nextLow;
        high = nextHigh;
        ready = true;
    }
};
inline constexpr const char* replies[] = {"Off", "Echo", "Rise", "Fall", "Mirror", "Reverse"};
inline constexpr int phraseSteps[] = {2, 4, 8, 16};
constexpr int perTrack = trackParamCount + ExtraCount + 128;
constexpr int sceneSize = 8 * perTrack + 10;
constexpr int currentGlobals[] = {Bpm, Root, Scale, Weight, Solo, GlobalSwing, Mask, Target, Poly, Bipolar};

// One atomic word per grid cell. Byte 0 is 0 for generated, 1 for a rest,
// or a pitch relative to the root, biased by 128. Other fields are optional.
struct Cell {
    int pitch = 0, repeats = 0, velocity = 0;
    // Bits 19..30 extend older patches without changing the BANK layout.
    // Zero inherits the track. Timing uses signed ticks of 3% of one step.
    int probability = 0, gate = 0, timing = 0;
    static constexpr int chances[] = {-1, 0, 5, 10, 15, 20, 25, 33, 40, 50, 60, 67, 75, 80, 90, 100};
    static constexpr int lengths[] = {0, 5, 10, 15, 20, 25, 30, 35, 40, 50, 60, 70, 80, 90, 95, 100};
    int pack() const {
        unsigned p = unsigned(std::clamp(pitch, 0, 255)) & 255u;
        unsigned rep = unsigned(std::clamp(repeats, 0, 8)) & 15u;
        unsigned vel = unsigned(std::clamp(velocity, 0, 100)) & 127u;
        unsigned prob = unsigned(std::clamp(probability, 0, 15)) & 15u;
        unsigned g = unsigned(std::clamp(gate, 0, 15)) & 15u;
        int t = std::clamp(timing, -7, 7);
        unsigned shift = unsigned(t < 0 ? t + 16 : t) & 15u;
        return int(p | (rep << 8) | (vel << 12) | (prob << 19) | (g << 23) | (shift << 27));
    }
    static Cell unpack(int word) {
        int shift = (word >> 27) & 15;
        return {word & 255,
                std::min(8, (word >> 8) & 15),
                std::min(100, (word >> 12) & 127),
                (word >> 19) & 15,
                (word >> 23) & 15,
                shift == 8  ? 0
                : shift > 8 ? shift - 16
                            : shift};
    }
};
enum StepRule { Always, FirstBar, LastBar, OnFill, Previous, EveryTwo, RuleCount = EveryTwo + 15 };
inline std::string ruleName(int rule) {
    static const char* names[] = {"ALWAYS", "FIRST", "LAST", "FILL", "PREV"};
    return rule < EveryTwo ? names[rule] : "EVERY " + std::to_string(rule - EveryTwo + 2);
}
// Keep the low seven bits compatible with the original dynamics and flam controls.
inline constexpr int glideTimes[] = {0, 5, 10, 20, 30, 50, 75, 100, 150, 200, 300, 500};
inline constexpr const char* spacingNames[] = {"EVEN", "FASTER", "SLOWER"};
struct Articulation {
    int dynamics = 0, flam = 0;
    int low = 0, high = 0, spacing = 0, legato = 0, glide = 0;
    int pack() const {
        return dynamics | (flam << 3) | (low << 7) | (high << 11) | (spacing << 15) | (legato << 17) |
               (glide << 18);
    }
    int phrasing() const { return pack() >> 7; }
    int count(int normal, int seed, int step, unsigned visit) const {
        if (!low)
            return normal;
        return low + mix(0x5d8201u + seed * 101u + step * 997u + visit * 65537u) % (high - low + 1);
    }
    float boundary(int i, int n) const {
        float u = float(i) / n;
        return u + (spacing == 1 ? .6f : spacing == 2 ? -.6f : 0.f) * u * (1 - u);
    }
    static Articulation unpack(int value) {
        int d = value & 7;
        int lo = (value >> 7) & 15, hi = (value >> 11) & 15;
        if (!lo || hi < lo || hi > 8)
            lo = hi = 0;
        return {d == 7 ? 0 : d,
                (value >> 3) & 15,
                lo,
                hi,
                std::min(2, (value >> 15) & 3),
                (value >> 17) & 1,
                std::min(11, (value >> 18) & 15)};
    }
    int velocity(int base) const {
        if (dynamics <= 3)
            return std::min(100, base + 10 * dynamics);
        return std::max(1, (base * (25 + 15 * (dynamics - 4)) + 50) / 100);
    }
};
struct PatternData {
    std::atomic<int> art[64]{};
    std::atomic<int> rule[64]{};
    // Captured B only stores pitch, repeats and velocity. Use spare bits in
    // its serialized word so patch and scene arrays keep their original size.
    int savedB(int j) const {
        return (b[j].load() & 0x7ffff) | (rule[j].load() << 19) | ((art[j].load() & 127) << 24);
    }
    void loadPhrasing(int j, int value) {
        art[j] = Articulation::unpack((art[j].load() & 127) | ((value & 32767) << 7)).pack();
    }
    void loadB(int j, int word) {
        b[j] = Cell::unpack(word & 0x7ffff).pack();
        unsigned r = (unsigned(word) >> 19) & 31;
        art[j] = Articulation::unpack(unsigned(word) >> 24).pack();
        rule[j] = r < RuleCount ? int(r) : 0;
    }
    std::atomic<int> cell[64]{}, b[64]{}, history[8]{};
    int knownSeed = -1;
    PatternData() { clear(); }
    void clear() {
        for (auto& x : art)
            x = 0;
        for (auto& x : rule)
            x = Always;
        for (auto& x : cell)
            x = 0;
        for (auto& x : b)
            x = 0;
        for (auto& x : history)
            x = -1;
        knownSeed = -1;
    }
    void remember(int seed) {
        if (knownSeed == seed)
            return;
        if (knownSeed >= 0) {
            for (int i = 7; i > 0; i--)
                history[i] = history[i - 1].load();
            history[0] = knownSeed;
        }
        knownSeed = seed;
    }
};
struct SceneSlot {
    std::atomic<bool> valid{false};
    Composition composition[8];
    std::atomic<int> groove[8 * lanes]{};
    std::atomic<int> data[sceneSize]{}, phrasing[8 * 64]{};
};
struct ScaleMap {
    int custom[13]{1, 0};
    int mode = 0, root = 0, weight = 0;
    const int* notes() const { return mode == customMode ? custom : scales[mode]; }
    void set(int mask) {
        custom[0] = 0;
        for (int i = 0; i < 12; i++)
            if (mask & (1 << i))
                custom[++custom[0]] = i;
        if (!custom[0]) {
            custom[0] = 1;
            custom[1] = 0;
        }
    }
    int snap(int note) const {
        auto s = notes();
        int best = 100;
        for (int i = 1; i <= s[0]; i++) {
            int diff = wrap(s[i] - note + 6, 12) - 6;
            if (std::abs(diff) < std::abs(best))
                best = diff;
        }
        return std::clamp(note + best + root, -120, 120);
    }
};
enum Operation {
    CopyTrack = 1,
    PasteTrack,
    CaptureB,
    RecallSeed,
    SaveScene,
    ClearEdits,
    ClearB,
    SaveIdea,
    EraseIdea,
    PrintIdea,
    RecallBars,
    QueuePart,
    FinishLoop,
    TakeAction
};
enum TakeCommand { Grab, Original, Audition, Keep, UndoTake, Discard };
enum Reason {
    Unheard,
    Played,
    ChanceMiss,
    MaskMiss,
    MorphRest,
    IdeaRest,
    WrittenRest,
    ProbabilityMiss,
    Outside,
    SkippedCycle,
    MutedTrack,
    OtherSolo,
    BreakFill,
    TransitionRest,
    SpaceRest,
    LandingRest,
    WaitingAttack,
    BreathRest,
    ReplyRest,
    RecallRest,
    RoleRest,
    RuleMiss
};
inline std::string explain(int why) {
    static constexpr const char* names[] = {
        "NOT PLAYED YET", "PLAYED",      "CHANCE",       "RHYTHM MASK",  "MORPH REST", "MOTIF / RELATE",
        "WRITTEN REST",   "PROBABILITY", "OUT OF RANGE", "CYCLE CHANCE", "MUTED",      "OTHER SOLO",
        "FILL BREAK",     "TRANSITION",  "LEAVE SPACE",  "LAND ON REST", "WAITING",    "BREATH",
        "DIALOGUE",       "MEMORY",      "ENSEMBLE"};
    if (why < 0)
        return names[0];
    return why >= RuleMiss ? ruleName(why - RuleMiss) : names[why];
}
struct Sound {
    Line::Event event;
    int repeats, velocity, gate = 0;
    float timing = 0;
    int flamMs = 0;
    Articulation art{};
    int why = Played;
};

// Scale degree arithmetic works on the current scale, including sparse custom masks.
inline int shiftDegree(const int* notes, int root, int pitch, int offset) {
    int count = notes[0], pc = wrap(pitch - root, 12), i = 0;
    while (i < count - 1 && notes[i + 1] != pc)
        ++i;
    int next = wrap(i + offset, count);
    return std::clamp(pitch - pc + notes[1 + next] + 12 * ((i + offset - next) / count), -120, 120);
}
inline int voiceChord(const int* notes, int root, int pitch, int degree, int role) {
    int best = pitch, distance = 100;
    for (int k = 0; k < (role > 4 ? 5 : 3); k++) {
        if (role != 1 && role != 2 + k)
            continue;
        int pc = wrap(root + notes[1 + wrap(degree + 2 * k, notes[0])], 12);
        int delta = wrap(pc - pitch + 6, 12) - 6;
        if (pitch + delta > 120)
            delta -= 12;
        if (pitch + delta < -120)
            delta += 12;
        if (std::abs(delta) < distance) {
            distance = std::abs(delta);
            best = pitch + delta;
        }
    }
    return best;
}
