// One extra bar keeps the last 64 complete bars intact while writing.
static constexpr int historySize = 65 * 16;
int tape[8][historySize]{};
int writePos = -1, subdivision = -1, barStart = -1;
bool lastGate[8]{}, recordingExternal = false;
std::atomic<int> recordedBars{0};
void resetHistory() {
    writePos = subdivision = barStart = -1;
    recordedBars = 0;
    barNumber = 0;
    nextScan = 8;
    for (auto& row : finds)
        for (auto& f : row) {
            f.score = 0;
            f.end = -1;
        }
    std::fill_n(lastGate, 8, false);
}
void stepHistory(bool tick, bool ext) {
    bool mode = val(RecordExternal);
    if (mode != recordingExternal) {
        recordingExternal = mode;
        resetHistory();
    }
    if (tick) {
        subdivision = 0;
        if (clockCount == 1) {
            if (barStart >= 0) {
                if (recordedBars < 64)
                    ++recordedBars;
                ++barNumber;
                nextScan = 0;
            }
            barStart = (barStart < 0 ? 0 : (barStart + 16) % historySize);
            for (auto& row : tape)
                std::fill_n(row + barStart, 16, 1);
        }
    } else if (barStart >= 0) {
        double phase = ext ? elapsed / period : beat;
        subdivision = std::max(subdivision, std::clamp(int(phase * 4), 0, 3));
    }
    if (barStart >= 0)
        writePos = barStart + wrap(clockCount - 1, 4) * 4 + subdivision;
}
void recordHit(int t, bool gate, float pitch, float velocity) {
    if (writePos < 0)
        return;
    if (recordingExternal) {
        auto& cv = inputs[ChordIn];
        auto& triggers = inputs[FillIn];
        gate = cv.getChannels() > t && triggers.getPolyVoltage(t) >= 1.f;
        pitch = cv.getVoltage(t);
        velocity = 8.f;
    }
    if (gate && !lastGate[t] && std::isfinite(pitch)) {
        int& word = tape[t][writePos];
        auto c = Cell::unpack(word);
        c.pitch = 128 + int(std::round(clamp(pitch, -10.f, 10.f) * 12));
        c.velocity = std::clamp(int(std::round(velocity * 10)), 1, 100);
        c.repeats = std::min(8, c.repeats + 1);
        word = c.pack();
    }
    lastGate[t] = gate;
}
void recallBars(int t) {
    int bars = val(CaptureBars), skip = val(CaptureBack);
    if (val(extra(t, Protect)) || barStart < 0 || bars + skip > recordedBars)
        return;
    auto& d = pattern[t];
    int first = wrap(barStart - 16 * (skip + bars), historySize);
    for (int j = 0; j < bars * 16; j++) {
        Cell c = Cell::unpack(tape[t][(first + j) % historySize]);
        if (c.pitch > 1)
            c.pitch = std::clamp(c.pitch - map.root, 2, 255);
        d.cell[j] = c.pack();
        d.art[j] = 0;
        d.rule[j] = Always;
    }
    put(trackParamId(t, Length), bars * 16);
    put(trackParamId(t, Rate), 20);
    put(trackParamId(t, Direction), 0);
    v[t].line.lastSeed = -1;
}
struct Transport {
    bool valid = false, run = false, freeze = false, pulse = false, restart = false;
    int slot = -1;
    double period = .5;
    uint64_t frame = 0;
};
Transport linkBuffers[2];
uint64_t lastUpstreamFrame = 0;
bool linked() {
    return val(LinkLeft) && leftExpander.module && leftExpander.module->model == model &&
           !leftExpander.module->isBypassed();
}
void sendTransport(const Transport& data) {
    auto neighbor = rightExpander.module;
    if (!neighbor || neighbor->model != model || !neighbor->leftExpander.producerMessage)
        return;
    *static_cast<Transport*>(neighbor->leftExpander.producerMessage) = data;
    neighbor->leftExpander.requestMessageFlip();
}
