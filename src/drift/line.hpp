#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace drift {
enum Control {
    Chance,
    Note,
    Leap,
    Gate,
    Mutation,
    CycleChance,
    Transpose,
    Shift,
    Seed,
    Length,
    Rate,
    Direction,
    Octave,
    Follow,
    Tie,
    Humanize,
    Mute,
    Level,
    Gain,
    Offset,
    Count
};
struct Spec {
    const char* name;
    int lo, hi, initial;
};
constexpr Spec spec[] = {{"Chance", 0, 100, 78},
                         {"Variation", -100, 100, 0},
                         {"Octave jump", -100, 100, 0},
                         {"Gate %", 5, 100, 55},
                         {"Mutation", 0, 100, 0},
                         {"Cycle Chance", 0, 100, 0},
                         {"Degrees", -7, 7, 0},
                         {"Rotate", -63, 63, 0},
                         {"Seed", 0, 999999, 0},
                         {"Length", 1, 64, 16},
                         {"Rate", 0, 28, 13},
                         {"Direction", 0, 14, 0},
                         {"Octave", -3, 3, 0},
                         {"Follow", 0, 8, 0},
                         {"Tie %", 0, 100, 0},
                         {"Humanize", 0, 100, 0},
                         {"Mute", 0, 1, 0},
                         {"Gate volts", 1, 10, 10},
                         {"Pitch gain %", 5, 200, 100},
                         {"Offset (0.1 V)", -100, 100, 0}};
constexpr const char* panelNames[] = {
    "CHANCE", "VARIATION", "OCTAVE JUMP", "GATE %",    "MUTATE", "CYC CHANCE", "DEGREES", "ROTATE",
    "SEED",   "LENGTH",    "RATE",        "DIRECTION", "OCTAVE", "FOLLOW",     "TIE %",   "HUMANIZE"};
static_assert(sizeof(panelNames) / sizeof(*panelNames) == Humanize + 1);
constexpr double rates[] = {1. / 64, 1. / 32, 1. / 16, 1. / 8, 1. / 7, 1. / 6, 3. / 16, 1. / 5,
                            1. / 4,  1. / 3,  3. / 8,  .5,     2. / 3, 1,      1.25,    4. / 3,
                            1.5,     2,       8. / 3,  3,      4,      5,      16. / 3, 6,
                            7,       8,       16,      32,     64};
constexpr const char* ratios[] = {"/64", "/32", "/16",  "/8", "/7",  "/6",  "3:16", "/5",  "/4",  "/3",
                                  "3:8", "/2",  "2:3",  "x1", "5:4", "4:3", "3:2",  "x2",  "8:3", "x3",
                                  "x4",  "x5",  "16:3", "x6", "x7",  "x8",  "x16",  "x32", "x64"};
constexpr const char* walks[] = {"Forward", "Reverse",     "Pendulum", "Pong",     "Drunk",
                                 "Random",  "Phase Shift", "Shuffle",  "Clusters", "Zigzag",
                                 "Rebound", "Converge",    "Diverge",  "Scatter",  "Return"};
constexpr const char* keys[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
constexpr const char* modes[] = {"Minor pent.", "Major pent.", "Major",      "Minor",   "Dorian",
                                 "Phrygian",    "Lydian",      "Mixolydian", "Locrian", "Harm. minor",
                                 "In-Sen",      "Whole tone",  "Chromatic",  "Custom"};
constexpr int scales[][13] = {{5, 0, 3, 5, 7, 10},
                              {5, 0, 2, 4, 7, 9},
                              {7, 0, 2, 4, 5, 7, 9, 11},
                              {7, 0, 2, 3, 5, 7, 8, 10},
                              {7, 0, 2, 3, 5, 7, 9, 10},
                              {7, 0, 1, 3, 5, 7, 8, 10},
                              {7, 0, 2, 4, 6, 7, 9, 11},
                              {7, 0, 2, 4, 5, 7, 9, 10},
                              {7, 0, 1, 3, 5, 6, 8, 10},
                              {7, 0, 2, 3, 5, 7, 8, 11},
                              {5, 0, 1, 5, 7, 10},
                              {6, 0, 2, 4, 6, 8, 10},
                              {12, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}};
inline int wrap(int a, int n) {
    return (a % n + n) % n;
}
// lowbias32 mixer, Chris Wellons (hash-prospector, Unlicense).
inline unsigned mix(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    return x ^ (x >> 16);
}
struct Line {
    int p[Count]{};
    unsigned mutation[64]{}, pass = 0;
    int index = 0, head = -1, deal[64]{}, pocket = 0, age = 0, lastSeed = -1, lastDir = -1, lastLength = 0;
    bool sleeping = false;
    Line() {
        for (int i = 0; i < Count; i++)
            p[i] = spec[i].initial;
    }
    int period() const {
        int n = p[Length];
        switch (p[Direction]) {
        case 2:
        case 9:
            return 2 * n;
        case 3:
        case 14:
            return std::max(1, 2 * n - 2);
        default:
            return n;
        }
    }
    bool freeWalk() const {
        int d = p[Direction];
        return d == 4 || d == 5 || d == 8 || d == 13;
    }
    void advance(unsigned noise) {
        int n = p[Length], d = p[Direction], s = p[Seed];
        if (s != lastSeed || d != lastDir || n != lastLength) {
            index = pass = age = 0;
            head = -1;
            lastDir = d;
            lastLength = n;
            std::fill_n(mutation, 64, 0u);
            lastSeed = s;
        }
        if (!index) {
            unsigned h = mix(12345 + s + pass * 1009u);
            sleeping = int(h % 100) < p[CycleChance];
            if (pass && p[Mutation])
                for (int j = 0; j < 64; j++)
                    if (int(mix(h + j + 1) % 100) < p[Mutation])
                        mutation[j] = pass;
            if (d == 7)
                for (int j = 0; j < n; j++) {
                    deal[j] = j;
                    std::swap(deal[j], deal[mix(h + j) % (j + 1)]);
                }
        }
        int i = index;
        switch (d) {
        case 1:
            head = n - 1 - i;
            break;
        case 2:
            head = i < n ? i : 2 * n - i - 1;
            break;
        case 3:
            head = i < n ? i : 2 * n - i - 2;
            break;
        case 4:
            head = head < 0 ? 0 : wrap(head + (noise % 4 < 2 ? 1 : noise % 4 == 2 ? -1 : 0), n);
            break;
        case 5:
            head = noise % n;
            break;
        case 7:
            head = deal[i];
            break;
        case 8:
            if (age % 12 == 0)
                pocket = noise % n;
            head = (pocket + age % 4) % n;
            age = (age + 1) % 12;
            break;
        case 9:
            head = (i / 2 + 2 * (i % 2)) % n;
            break;
        case 10:
            head = !i || mix(s * 79 + i) % 5 == 0 ? 0 : (head + 1) % n;
            break;
        case 11:
            head = i % 2 ? n - 1 - i / 2 : i / 2;
            break;
        case 12:
            i = n - 1 - i;
            head = i % 2 ? n - 1 - i / 2 : i / 2;
            break;
        case 13:
            head = n == 1 ? 0 : (head + 1 + int(noise % (n - 1))) % n;
            break;
        case 14:
            head = i % 2 ? i / 2 + 1 : 0;
            break;
        default:
            head = i;
        }
        if (++index == period()) {
            index = 0;
            pass++;
        }
    }
    struct Event {
        int semi;
        bool hit, tied;
        float delay;
    };
    Event event(int step, const Line& source, int mode, int key, int weight,
                const int* custom = nullptr) const {
        int n = p[Length], j = wrap(step + p[Shift], n);
        int k = p[Direction] == 6 ? (j + int((pass - (!index && pass ? 1 : 0)) % n)) % n : j;
        auto hash = [&](int a) { return mix(1u + source.p[Seed] * 101u + a + source.mutation[a] * 100003u); };
        unsigned h = hash(k), r = hash(j);
        auto vary = [](int v, int max, unsigned x) {
            return int(x % 100) < std::abs(v)
                       ? (v < 0 ? -1 : 1) * (1 + int((x / 100) % ((max * std::abs(v) + 99) / 100)))
                       : 0;
        };
        auto sc = custom ? custom : scales[mode];
        int size = sc[0];
        int degree = int(h % (size * 2 + 1)) - size + p[Transpose] + vary(p[Note], 12, mix(h + 1));
        int oct = p[Octave] + vary(p[Leap], 5, mix(h + 2)) + (degree - wrap(degree, size)) / size;
        int pitch = sc[1 + wrap(degree, size)];
        if (int(mix(h + 3) % 100) < weight) {
            int best = sc[1];
            for (int a = 1; a <= size; a++)
                if ((sc[a] == 0 || sc[a] == 3 || sc[a] == 4 || sc[a] == 7) &&
                    std::abs(pitch - sc[a]) < std::abs(pitch - best))
                    best = sc[a];
            pitch = best;
        }
        int semi = key + pitch + 12 * oct;
        while (semi > 120)
            semi -= 12;
        while (semi < -120)
            semi += 12;
        return {semi, int(mix(r + 4) % 100) < p[Chance], int(mix(r + 5) % 100) < p[Tie],
                float(mix(r + 6) % 1000) * p[Humanize] / 200000.f};
    }
};
} // namespace drift
