#include "../shared/plugin.hpp"
#include "../shared/panel.hpp"
#include <bit>
#include <cstring>
#include "channel.hpp"
using namespace rack;
using namespace cult;

namespace {
constexpr int COLOR=2*COUNT, LEFT=COUNT, RIGHT=COUNT+1, GATE=COUNT+2, NOTE=COUNT+3;
constexpr float defaults[]={7, .60f, .22f, 0, .5f, .5f, 1};
const char* titles[]={"Type","Cutoff","Resonance","Drive","Shape","Detail","Mix"};
const char* colors[]={"Red","Yellow","Green","Blue","Turquoise","Purple"};
std::string narrow(const wchar_t* w) {
    return w ? std::string(w,w+std::wcslen(w)) : "";
}
std::string modeName(int mode){
    mode=std::clamp(mode,0,ModeCount-1);
    return mode<kFilterModeCount?narrow(kFilterModeNames[mode]):newModes[mode-kFilterModeCount].title;
}
std::string extra(int mode, int i) {
    mode=std::clamp(mode,0,ModeCount-1);
    if(mode>=kFilterModeCount){
        auto& info=newModes[mode-kFilterModeCount];
        return i==SHAPE?info.shape:info.detail;
    }
    if(mode==kVowelXY) return i==SHAPE?"Vowel X":"Vowel Y";
    auto e=FilterExtraLabels(mode);
    return narrow(i==SHAPE?e.shape:e.detail);
}
inline float finiteOrZero(float x) {
    return std::isfinite(x)?x:0.f;
}
inline float safeClamp(float x,float lo,float hi) {
    return std::isfinite(x)?std::clamp(x,lo,hi):lo;
}
struct ExtraQuantity : ParamQuantity {
    std::string getLabel() override;
};
struct Sample { float dry, wet; int channel; };
// Cache-line-padded SPSC ring buffer using acquire/release instead of seq_cst RMW.
template <typename T, size_t S>
struct SpscRing {
    static_assert((S & (S - 1)) == 0, "S must be power of two");
    static constexpr size_t mask = S - 1;
    T data[S]{};
    alignas(64) std::atomic<size_t> start{0};
    alignas(64) std::atomic<size_t> end{0};
    bool full() const {
        return end.load(std::memory_order_relaxed) - start.load(std::memory_order_acquire) >= S;
    }
    size_t size() const {
        return end.load(std::memory_order_acquire) - start.load(std::memory_order_relaxed);
    }
    void push(const T& t) {
        const size_t e = end.load(std::memory_order_relaxed);
        data[e & mask] = t;
        end.store(e + 1, std::memory_order_release);
    }
    T shift() {
        const size_t s = start.load(std::memory_order_relaxed);
        T t = data[s & mask];
        start.store(s + 1, std::memory_order_release);
        return t;
    }
    size_t shiftBuffer(T* out, size_t maxCount) {
        const size_t s = start.load(std::memory_order_relaxed);
        const size_t e = end.load(std::memory_order_acquire);
        const size_t n = std::min(maxCount, e - s);
        for (size_t i = 0; i < n; ++i)
            out[i] = data[(s + i) & mask];
        start.store(s + n, std::memory_order_release);
        return n;
    }
};
// A negative tag identifies the exact set of unhidden channels, including
// the empty sum. Single-voice monitoring uses the channel number instead.
inline int sumTag(int count,unsigned hidden){
    return -1-int(((1u<<count)-1)&~hidden);
}

// Invert the measured LP24 tuning once. Normalized cutoff spans ten octaves.
struct Tuning {
    double ladder[128];
    Tuning() {
        for(int i=0;i<128;i++)ladder[i]=log2(tables::kLadderCutoffHz[i]/18.);
    }
    double knob(int m,double v) const {
        if(m==kClassicLow24) {
            double oct=v*10;
            int k=std::clamp(int(std::lower_bound(ladder,ladder+127,oct)-ladder),1,126);
            return k-1+(oct-ladder[k-1])/(ladder[k]-ladder[k-1]);
        }
        if(m<kClassicDiode)return std::min(125.,12.624*(v*10+log2(18./16.7)));
        if(m==kNjm2069Low24)return std::clamp(36+12.7*(v*10+log2(18./130.81278265)),0.,127.);
        return 127*v;
    }
};
struct FilterCult : Module {
    Channel channels[32];
    int active=0;
    bool stereoConnected=false;
    float envelope[16]{};
    bool prevGate[16]{};
    float attackCoeff=0.025f, releaseCoeff=0.005f;
    struct CutoffCache {
        int mode=-1;
        float cut=-1.f;
        double knob=76.;
    } cutCache[16];
    struct VoiceView {
        std::atomic<uint32_t> seq{0};
        std::atomic<float> values[COUNT]{};
        std::atomic<bool> gate{false},visible{false};
        int tail=0;
        bool snapshot(float* outValues,bool& outGate) const {
            for(int attempt=0;attempt<4;attempt++){
                uint32_t s1=seq.load(std::memory_order_acquire);
                if(s1&1u)continue;
                bool vis=visible.load(std::memory_order_relaxed);
                for(int i=0;i<COUNT;i++)outValues[i]=values[i].load(std::memory_order_relaxed);
                outGate=gate.load(std::memory_order_relaxed);
                if(seq.load(std::memory_order_acquire)==s1)return vis;
            }
            bool vis=visible.load(std::memory_order_acquire);
            for(int i=0;i<COUNT;i++)outValues[i]=values[i].load(std::memory_order_relaxed);
            outGate=gate.load(std::memory_order_relaxed);
            return vis;
        }
    } view[16];
    std::atomic<int> selected{-1};
    std::atomic<unsigned> hidden{0};
    void toggleVisibility(int ch,bool invert){
        int n=voices.load();
        if(n<2||ch<0||ch>=n)return;
        unsigned bits=invert?(1u<<n)-1:1u<<ch;
        unsigned mask=hidden.fetch_xor(bits)^bits;
        int focus=selected.load();
        if(focus>=0&&(mask&(1u<<focus)))selected=-1;
    }
    void visualSolo(int ch){
        int n=voices.load();
        if(n<2||ch<0||ch>=n)return;
        hidden.store(((1u<<n)-1)&~(1u<<ch));
        selected=-1; // Keep SUM available to restore all voices.
    }
    int foreground() const {
        int ch=selected.load(std::memory_order_relaxed);
        int n=voices.load(std::memory_order_acquire);
        if(ch>=0&&ch<n)return ch;
        unsigned shownMask=((1u<<n)-1)&~hidden.load();
        if(shownMask&&!(shownMask&(shownMask-1)))return std::countr_zero(shownMask);
        return 0;
    }
    float shown(int param) const {
        return view[foreground()].values[param].load(std::memory_order_relaxed);
    }
    std::atomic<int> voices{1};
    Tuning tuning;
    SpscRing<Sample,16384> scope;

    std::atomic<bool> notes{false};
    int angles[4];
    int divider=0;
    FilterCult() {
        config(COLOR+1,NOTE+1,2);
        for(int ch=0;ch<16;ch++){
            channels[2*ch].setFreezePhase(ch*16);
            channels[2*ch+1].setFreezePhase(ch*16);
        }
        attackCoeff=1.f/(1.f+48000.f*.0008f);
        releaseCoeff=1.f/(1.f+48000.f*.004f);
        for(int& a:angles)a=random::u32()%90;
        std::vector<std::string> names;
        for(int i=0;i<ModeCount;i++)names.push_back(modeName(i));
        configSwitch(TYPE,0,ModeCount-1,defaults[TYPE],titles[TYPE],names);
        configParam(CUT,0,1,defaults[CUT],"Nominal cutoff"," Hz",1024,18);
        for(int i=RES;i<COUNT;i++) {
            if(i==SHAPE||i==DETAIL)configParam<ExtraQuantity>(i,0,1,defaults[i],titles[i]," %",0,100);
            else configParam(i,0,1,defaults[i],titles[i]," %",0,100);
        }
        for(int i=0;i<COUNT;i++) {
            configParam(COUNT+i,-1,1,i==CUT?1:0,std::string(titles[i])+" CV depth"," %",0,100);
            configInput(i,i==CUT?"Cutoff (1 V/oct)":std::string(titles[i])+" CV");
            for(auto& voice:view)voice.values[i]=defaults[i];
        }
        configSwitch(COLOR,0,5,0,"Accent",{colors,colors+6})->randomizeEnabled=false;
        configInput(LEFT,"Left / mono"); configInput(RIGHT,"Right");
        configInput(GATE,"Gate / pluck / freeze");
        configInput(NOTE,"Polyphonic pitch (1 V/oct, C4 at default cutoff)");
        configOutput(0,"Left"); configOutput(1,"Right");
        configBypass(LEFT,0); configBypass(RIGHT,1);
    }
    json_t* dataToJson() override {
        auto j=json_object(), a=json_array();
        json_object_set_new(j,"hiddenVoices",json_integer(hidden.load()));
        json_object_set_new(j,"notes",json_boolean(notes.load()));
        for(int angle:angles)json_array_append_new(a,json_integer(angle));
        json_object_set_new(j,"angles",a);
        return j;
    }
    void dataFromJson(json_t* j) override {
        hidden=json_integer_value(json_object_get(j,"hiddenVoices"))&0xffffu;
        selected=-1;
        notes=json_is_true(json_object_get(j,"notes"));
        auto a=json_object_get(j,"angles");
        for(int i=0;i<4;i++)if(auto v=json_array_get(a,i))angles[i]=((int(json_integer_value(v))%90)+90)%90;
    }
    void onSampleRateChange(const SampleRateChangeEvent& e) override {
        attackCoeff=1.f/(1.f+e.sampleRate*.0008f);
        releaseCoeff=1.f/(1.f+e.sampleRate*.004f);
        for(auto& c:channels)c.prepare(e.sampleRate);
    }
    void onReset(const ResetEvent& e) override {
        Module::onReset(e);
        active=0;
        stereoConnected=false;
        selected=-1;
        hidden=0;
        std::fill_n(prevGate,16,false);
        for(auto& cc:cutCache)cc={};
        for(auto& c:channels)c.reset();
    }
    static inline int fastRoundPos(float x){
        return int(x+.5f);
    }
    static Setting setting(const float* v,bool gate,const Tuning& tuning,CutoffCache* cache=nullptr) {
        Setting s;
        s.p.mode=std::clamp(fastRoundPos(safeClamp(v[TYPE],0.f,float(ModeCount-1))),0,ModeCount-1);
        float cut=safeClamp(v[CUT],0.f,1.f);
        if(cache&&cache->mode==s.p.mode&&cache->cut==cut){
            s.cutoff=cache->knob;
        }else{
            s.cutoff=tuning.knob(s.p.mode,cut);
            if(cache){cache->mode=s.p.mode;cache->cut=cut;cache->knob=s.cutoff;}
        }
        s.p.resonance=safeClamp(v[RES],0.f,1.f)*127;
        s.p.drive=fastRoundPos(safeClamp(v[DRIVE],0.f,1.f)*127);
        s.p.shape=fastRoundPos(safeClamp(v[SHAPE],0.f,1.f)*127);
        s.p.detail=fastRoundPos(safeClamp(v[DETAIL],0.f,1.f)*127);
        s.mix=safeClamp(v[MIX],0.f,1.f); s.held=gate;
        return s;
    }
    int voiceCount(){
        int n=1;
        for(auto& input:inputs)n=std::max(n,input.getChannels());
        return std::min(n,16);
    }
    void process(const ProcessArgs& args) override {
        int n=voiceCount();
        bool rightConnected=inputs[RIGHT].isConnected();
        if(rightConnected&&!stereoConnected){
            for(int i=0;i<active;i++)channels[2*i+1].reset();
        }
        stereoConnected=rightConnected;
        for(int i=active;i<n;i++){
            channels[2*i].reset();channels[2*i+1].reset();
            envelope[i]=0;
            prevGate[i]=false;
            cutCache[i]={};
            view[i].tail=0;
        }
        int monitor=selected.load(std::memory_order_relaxed);
        if(monitor>=n||(n==1&&monitor==0)){selected.store(-1,std::memory_order_relaxed);monitor=-1;}
        unsigned mask=hidden.load(std::memory_order_relaxed);
        if(monitor<0)monitor=n>1?sumTag(n,mask):0;
        Sample tap{0,0,monitor};
        bool leftTap=inputs[LEFT].isConnected();
        active=n;
        outputs[0].setChannels(n);outputs[1].setChannels(n);
        bool pitched=inputs[NOTE].isConnected(),patched=inputs[GATE].isConnected();
        float baseVal[COUNT], depthVal[COUNT];
        bool cvConn[COUNT];
        for(int i=0;i<COUNT;i++){
            baseVal[i]=params[i].getValue();
            depthVal[i]=params[COUNT+i].getValue()*.1f*(i==TYPE?float(ModeCount-1):1.f);
            cvConn[i]=inputs[i].isConnected();
        }
        const int tailSamples=int(.06f*args.sampleRate);
        if(++divider==32)divider=0;
        for(int ch=0;ch<n;ch++){
            float v[COUNT];
            float noteV=pitched?finiteOrZero(inputs[NOTE].getPolyVoltage(ch)):0.f;
            for(int i=0;i<COUNT;i++){
                float val=baseVal[i];
                if(cvConn[i])val+=finiteOrZero(inputs[i].getPolyVoltage(ch))*depthVal[i];
                if(i==CUT&&pitched){
                    constexpr float base=.38614347f; // log2(C4 / 18 Hz) / 10
                    val+=base-defaults[CUT]+.1f*noteV;
                }
                v[i]=safeClamp(val,0.f,i==TYPE?float(ModeCount-1):1.f);
            }
            float gv=patched?finiteOrZero(inputs[GATE].getPolyVoltage(ch)):10.f;
            bool gate=prevGate[ch]?(gv>=.1f):(gv>=1.f);
            prevGate[ch]=gate;
            auto s=setting(v,gate,tuning,&cutCache[ch]);
            s.patched=patched;
            float l=finiteOrZero(inputs[LEFT].getPolyVoltage(ch));
            float r=rightConnected?finiteOrZero(inputs[RIGHT].getNormalPolyVoltage(l,ch)):l;
            float dryL=l,dryR=r;
            // Gate the excitation, leaving the resonator free to ring on release.
            if(pitched&&patched&&!IsGateFilter(s.p.mode)&&s.p.mode!=Freeze){
                float& env=envelope[ch];
                env+=((gate?1.f:0.f)-env)*(gate?attackCoeff:releaseCoeff);
                l*=env;r*=env;
            }else envelope[ch]=1;
            double mix=s.mix;
            s.mix=1;
            auto render=[&](int side,float dry,float excitation){
                double wet=5*channels[2*ch+side].tick(excitation*.2,s);
                float out=float(dry+mix*(wet-dry));
                return std::isfinite(out)?std::clamp(out,-12.f,12.f):0.f;
            };
            float a=render(0,dryL,l);
            float b=rightConnected?render(1,dryR,r):a;
            bool visible;
            {
                auto& snapshot=view[ch];
                bool gated=patched&&(IsGateFilter(s.p.mode)||(pitched&&s.p.mode!=Freeze));
                if(gated&&!gate&&std::max(std::abs(a),std::abs(b))>.002f)
                    snapshot.tail=tailSamples;
                else if(snapshot.tail>0)--snapshot.tail;
                visible=!gated||gate||snapshot.tail>0;
                if(!divider){
                    uint32_t seq=snapshot.seq.load(std::memory_order_relaxed);
                    snapshot.seq.store(seq+1,std::memory_order_relaxed);
                    std::atomic_thread_fence(std::memory_order_release);
                    for(int i=0;i<COUNT;i++)snapshot.values[i].store(v[i],std::memory_order_relaxed);
                    snapshot.gate.store(gate,std::memory_order_relaxed);
                    snapshot.visible.store(visible,std::memory_order_relaxed);
                    snapshot.seq.store(seq+2,std::memory_order_release);
                }
            }
            outputs[0].setVoltage(a,ch);outputs[1].setVoltage(b,ch);
            if(ch==monitor||(monitor<0&&visible&&!(mask&(1u<<ch)))){
                tap.dry+=leftTap?dryL:dryR;
                tap.wet+=leftTap?a:b;
            }
        }
        if(!scope.full())scope.push(tap);
        if(!divider)voices.store(n,std::memory_order_release);
    }
    void processBypass(const ProcessArgs&) override {
        int n=voiceCount();
        outputs[0].setChannels(n);outputs[1].setChannels(n);
        for(int ch=0;ch<n;ch++){
            float l=inputs[LEFT].getPolyVoltage(ch);
            outputs[0].setVoltage(l,ch);
            outputs[1].setVoltage(inputs[RIGHT].getNormalPolyVoltage(l,ch),ch);
        }
    }
};
std::string ExtraQuantity::getLabel() {
    auto title=extra(std::lround(static_cast<FilterCult*>(module)->shown(TYPE)),paramId);
    return title.empty()?name+" (inactive)":title;
}
#include "panel.hpp"
}
void registerFilterCult(Plugin* p) {
    p->addModel(createModel<FilterCult,FilterWidget>("FilterCult"));
}
