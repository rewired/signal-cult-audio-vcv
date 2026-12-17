#include <rack.hpp>
#include <atomic>
#include "line.hpp"
using namespace rack;
using namespace drift;
Plugin* pluginInstance;
std::string controlName(int c){
 if(c>Humanize)return spec[c].name;
 std::string full=spec[c].name;
 if(c==CycleChance)full+=", probability of skipping a cycle";
 std::string label=panelNames[c];
 return string::uppercase(full)==label?full:label+" ("+full+")";
}
enum {Run,Hold,Reset,Roll,All,Bpm,Root,Scale,Weight,Selected,Solo,Target,Poly,Color,Bipolar,StopClock,Base};
constexpr int trackParamCount=Count+8;
int pid(int t,int c){return Base+t*trackParamCount+c;}
#include "performance.hpp"
struct Voice {
 int fx[ExtraCount]{},rat=1,velocity=0;
 bool odd=false;
 float vel=0;
 Line line;
 double phase=0,edgePhase=0;
 int lastRate=-1;
 int pending=-1,count=0,chordWait=0;
 float pitch=0,start=0,current=0,end=0,next=0;
 Line::Event ev{};
 bool tieIn=false,eos=false,started=false;
};
struct View {
 std::atomic<int> head{-1},pending{-1},n{16},notes[64]{},live[8]{},vel[64]{},hits[64]{},oct{0},humanize{0};
 std::atomic<bool> gate{false},sleeping{false};
 View(){for(auto& x:notes)x=0;for(auto& x:live)x=0;for(auto& x:vel)x=0;for(auto& x:hits)x=1;}
};
struct Drift : Module {
 Voice v[8];View view[8];
 dsp::SchmittTrigger clockTrig,rstTrig,rollTrig;
 dsp::BooleanTrigger resetButton,oneButton,allButton;
 double elapsed=0,period=.5,beat=0;
 bool external=false,locked=false,waiting=true;
 int seedCV=-1,seedTrack=-1;
 std::atomic<bool> frozen{false};
 int angles[4];
 // Parameter values also index tables and fixed-size track buffers.
 int val(int i){
  const auto* q=paramQuantities[i];
  float x=params[i].getValue();
  return int(std::round(std::isfinite(x)?std::clamp(x,q->minValue,q->maxValue):q->defaultValue));
 }
 std::atomic<unsigned> inputMask{0};
 bool patched(int i) const {return inputMask.load(std::memory_order_relaxed)&(1u<<i);}
 void resetPlayback(){
  waiting=true;locked=false;external=false;beat=elapsed=0;period=.5;
  seedCV=seedTrack=-1;clockCount=0;frozen=false;
  clockTrig.reset();clockTrig.process(0);rstTrig.reset();rstTrig.process(0);rollTrig.reset();rollTrig.process(0);
  resetButton.reset();oneButton.reset();allButton.reset();
  for(auto& x:v)x=Voice{};
 }
 #include "operations.inc"
 Drift(){
  config(paramCount,InputCount,VelOut+8,0);
  configureExtras();
  clockTrig.process(0);rstTrig.process(0);rollTrig.process(0);
  for(auto& a:angles)a=random::u32()%90;
  auto integer=[&](int i,int lo,int hi,int def,std::string name){
   auto q=configParam(i,lo,hi,def,name);q->snapEnabled=true;return q;
  };
  configSwitch(Run,0,1,1,"Run",{"Paused","Playing"});
  configSwitch(Hold,0,1,0,"Freeze",{"Off","On"});
  configButton(Reset,"Restart");configButton(Roll,"New seed at next loop");configButton(All,"Reseed all");
  integer(Bpm,20,300,120,"Tempo");configSwitch(Root,0,11,0,"Key",{keys,keys+12});
  configSwitch(Scale,0,13,0,"Scale",{modes,modes+14});
  integer(Weight,0,100,0,"WT - Chord weight %");integer(Selected,0,7,0,"Edit track")->displayOffset=1;
  integer(Solo,0,8,0,"Solo");integer(Target,0,8,1,"CV track (0 = poly)");
  configSwitch(Poly,0,3,3,"Output grouping",{"Mono","Pairs","Groups of four","All on 8"});
  configSwitch(Color,0,5,4,"Accent color",{"Red","Yellow","Green","Blue","Turquoise","Purple"})->randomizeEnabled=false;
  configSwitch(Bipolar,0,1,0,"Drift range",{"0 to 10 V","-5 to 5 V"});
  configSwitch(StopClock,0,1,0,"Clock during freeze",{"Run","Stop"});
  const char* names[]={"CLK IN - Clock input (one pulse per beat)","RST - Reset on next beat","ALL - Reseed all unlocked tracks","HOLD - Freeze playback while high","SEED - Melody seed (0 to 10 V, edited track)"};
  for(int i=0;i<5;i++)configInput(i,names[i]);
  configOutput(32,"CLK OUT - Clock output (one pulse per beat)");
  for(int t=0;t<8;t++){
   std::string prefix=std::to_string(t+1)+" / ";
   configInput(5+t,controlName(t)+" CV");
   for(int c=0;c<Count;c++){
    auto s=spec[c];auto name=prefix+controlName(c);
    if(c==Direction)configSwitch(pid(t,c),0,14,0,name,{walks,walks+15});
    else if(c==Rate)configSwitch(pid(t,c),0,28,t%3==1?11:13,name,{ratios,ratios+29});
    else integer(pid(t,c),s.lo,s.hi,c==Seed?73+107*t:s.initial,name);
    if(c<8)integer(pid(t,Count+c),-100,100,100,name+" CV depth %");
   }
   const char* out[]={"V/OCT - Pitch (volts per octave)","Gate","Drift","EOS - End of sequence"};
   for(int c=0;c<4;c++)configOutput(t*4+c,prefix+out[c]);
  }
 }
 json_t* dataToJson() override {
  auto j=json_object();auto a=json_array();for(int x:angles)json_array_append_new(a,json_integer(x));
  json_object_set_new(j,"angles",a);writePerformance(j);return j;
 }
 void dataFromJson(json_t* j) override {
  resetPlayback();readPerformance(j);
  if(auto a=json_object_get(j,"angles"))for(int i=0;i<4;i++)angles[i]=json_integer_value(json_array_get(a,i));
 }
 void onReset(const ResetEvent& e) override {Module::onReset(e);resetPerformance();resetPlayback();}
 void readControls(int t){
  auto& l=v[t].line;
  for(int c=0;c<Count;c++){
   int x=val(pid(t,c));
   if(c<8){
    int target=val(Target);auto& in=inputs[5+c];
    if(in.isConnected()&&(!target||target==t+1)){
     float volts=target?in.getVoltage():in.getPolyVoltage(t);
     x+=int(std::round(clamp(volts,-10.f,10.f)*val(pid(t,Count+c))*(spec[c].hi-spec[c].lo)/1000));
    }
    x=std::clamp(x,spec[c].lo,spec[c].hi);view[t].live[c]=x;
   }
   l.p[c]=x;
  }
  int target=val(Target);
  if(!target||target==t+1){
   auto cv=[&](int i){return clamp(target?inputs[i].getVoltage():inputs[i].getPolyVoltage(t),-10.f,10.f);};
   l.p[Octave]=std::clamp(l.p[Octave]+int(std::round(cv(OctaveIn)*.6f)),-3,3);
   l.p[Humanize]=std::clamp(l.p[Humanize]+int(std::round(cv(HumanizeIn)*10)),0,100);
  }
  view[t].oct=l.p[Octave];view[t].humanize=l.p[Humanize];
  for(int c=0;c<ExtraCount;c++)v[t].fx[c]=val(extra(t,c));
  if(pattern[t].knownSeed<0)pattern[t].knownSeed=l.p[Seed];
 }
 const Line& source(int t){
  int seen=0,start=t;
  while(v[t].line.p[Follow]){
   if(seen&(1<<t))return v[start].line;
   seen|=1<<t;t=v[t].line.p[Follow]-1;
  }
  return v[t].line;
 }
 void process(const ProcessArgs& a) override {
  bool ext=inputs[0].isConnected(),run=val(Run);
  bool freeze=val(Hold)||inputs[3].getVoltage()>=1;
  frozen=freeze;
  if(ext!=external){locked=false;external=ext;elapsed=0;beat=0;waiting=true;}
  bool pulse=clockTrig.process(inputs[0].getVoltage(),.1f,1.f);
  if(ext){
   elapsed+=a.sampleTime;
   if(pulse){
    if(locked)period=std::max(elapsed,double(a.sampleTime));
    locked=true;elapsed=0;
   }
  }else period=60./val(Bpm);
  if(rstTrig.process(inputs[1].getVoltage(),.1f,1.f)|resetButton.process(val(Reset)))waiting=true;
  bool all=rollTrig.process(inputs[2].getVoltage(),.1f,1.f)|allButton.process(val(All));
  int sel=val(Selected);
  if(oneButton.process(val(Roll))||all)for(int t=0;t<8;t++)if(all?!val(extra(t,Protect)):t==sel)
   v[t].pending=(val(pid(t,Seed))+1+random::u32()%999)%1000;
  if(inputs[4].isConnected()){
   int s=std::round(clamp(inputs[4].getVoltage(),0.f,10.f)*99.9f);
   if(s!=seedCV||seedTrack!=sel){seedCV=s;seedTrack=sel;v[sel].pending=s;}
  }else seedCV=-1;
  bool clk=run&&!(freeze&&val(StopClock));
  bool tick=ext?pulse:beat>=1.-1e-10||(!beat&&waiting);
  if(clk&&tick)beat=ext?0:std::max(0.,beat-1.);
  bool restart=run&&!freeze&&waiting&&tick;
  if(restart){waiting=false;clockCount=0;rewindForm();}
  if(formPos>=0&&!val(FormOn))rewindForm();
  bool launched=false;
  if(run&&!freeze&&tick){
   int slot=-1;
   if(clockCount==0&&val(FormOn))slot=advanceForm();
   if(requested>=0&&(!val(Quant)||clockCount==0)){
    int manual=requested.exchange(-1);
    if(manual>=0)slot=manual;
   }
   if(slot>=0){launch(slot);launched=true;}
   clockCount=(clockCount+1)%4;
  }
  bool motion=run&&!freeze&&(!waiting||v[0].started)&&(!ext||(locked&&elapsed<period));
  double delta=ext?a.sampleTime/period:1./(a.sampleRate*period);
  outputs[32].setVoltage(clk&&(ext?locked&&elapsed<period*.5:beat<.5)?10:0);
  if(launched&&!ext){period=60./val(Bpm);delta=1./(a.sampleRate*period);}
  if(clk&&!ext)beat+=delta;
  bool refresh=(a.frame%64)==0||restart||launched||(ext&&pulse)||(tick&&val(FormOn));
  if(refresh){
   unsigned mask=0;
   for(int i=0;i<InputCount;i++)if(inputs[i].isConnected())mask|=1u<<i;
   inputMask.store(mask,std::memory_order_relaxed);
   readMap();
   readChord();
   for(int t=0;t<8;t++)readControls(t);
   if(!commands.empty()){
    perform(commands.shift());
    for(int t=0;t<8;t++)readControls(t);
   }
  }
  bool due[8]{};
  for(int t=0;t<8;t++){
   auto& x=v[t];auto& l=x.line;
   if(restart){l.lastSeed=-1;x.phase=0;x.started=false;x.count=0;x.ev={};x.odd=false;}
   // Use measured time only between pulses. At each edge recompute the
   // fractional position so prediction errors cannot accumulate across beats.
   bool stepNow=!x.started||x.phase>=1.-1e-10;
   if(ext&&pulse&&run&&!freeze){
    double rate=rates[l.p[Rate]];
    double pos=(!x.started||x.lastRate!=l.p[Rate])?0:x.edgePhase+rate;
    x.edgePhase=pos-std::floor(pos+1e-10);
    if(x.edgePhase<1e-10)x.edgePhase=0;
    stepNow=x.edgePhase==0||(x.phase>=1&&x.edgePhase<.99999)
      || (rate<1&&x.edgePhase<rate-1e-10&&x.phase>x.edgePhase+.5);
    x.phase=x.edgePhase;
    x.lastRate=l.p[Rate];
   }
   if((motion||restart)&&stepNow){
    due[t]=true;
    if(x.phase>=1.-1e-10)x.phase=std::max(0.,x.phase-std::floor(x.phase+1e-10));
    x.odd=x.started?!x.odd:false;
    x.started=true;
    if(x.pending>=0&&(!l.index||l.freeWalk())){
     params[pid(t,Seed)].setValue(x.pending);l.p[Seed]=x.pending;x.pending=-1;
    }
    pattern[t].remember(l.p[Seed]);
    l.advance(l.freeWalk()?random::u32():0);
    x.eos=++x.count>=l.p[Length];if(x.eos)x.count=0;
    x.start=x.current;x.end=(mix(l.p[Seed]*101+l.head+17)%10001)*.001f;
   }
  }
  // External sequencers see the same clock through a cable. Allow up to 1 ms
  // for their pitch to settle, then latch it once, before raising the gate.
  bool sampled=false;
  for(int t=0;t<8;t++){
   auto& x=v[t];
   if(due[t]){
    x.chordWait=0;
    if(inputs[ChordIn].isConnected()&&val(RoleAt+t)&&!Cell::unpack(pattern[t].cell[x.line.head]).pitch){
     x.chordWait=int(std::min(.001*a.sampleRate,.1/(delta*rates[x.line.p[Rate]])));
     if(x.chordWait)due[t]=false;
    }
   }else if(motion&&x.chordWait&&!--x.chordWait)due[t]=true;
   if(due[t]&&!sampled&&(chord.count||inputs[ChordIn].isConnected())){
    readChord();sampled=true;
   }
  }
  const int masterSwing=val(GlobalSwing);
  int group=1<<val(Poly);
  int solo=val(Solo);
  float driftOffset=val(Bipolar)?5.f:0.f;
  for(int t=0;t<8;t++){
   auto& x=v[t];auto& l=x.line;auto& ui=view[t];
   bool audible=!l.p[Mute]&&(!solo||solo==t+1);
   if(due[t]||refresh){
    const auto& src=source(t);
    if(due[t]){
     x.tieIn=x.ev.hit&&x.ev.tied;
     auto s=sound(t,l.head,src);
     x.ev=s.event;x.rat=s.repeats;x.velocity=s.velocity;
     x.ev.hit&=!l.sleeping;
     int swing=std::clamp(masterSwing+x.fx[Swing],-45,45);
     if((x.odd&&swing>0)||(!x.odd&&swing<0))
      x.ev.delay=std::min(.9f,x.ev.delay+std::abs(swing)*.01f);
     x.next=clamp(x.ev.semi*l.p[Gain]/1200.f+l.p[Offset]*.1f,-10.f,10.f);
    }
    if(a.frame%1024==0||restart||launched){
     for(int j=0;j<l.p[Length];j++){
      auto s=sound(t,j,src);
      ui.notes[j].store(s.event.hit?s.event.semi:999,std::memory_order_relaxed);
      ui.vel[j].store(s.velocity,std::memory_order_relaxed);
      ui.hits[j].store(s.repeats,std::memory_order_relaxed);
     }
     ui.n=l.p[Length];ui.head=l.head;ui.sleeping=l.sleeping;
    }
    if(due[t])ui.head=l.head;
    ui.pending=x.pending;
   }
   float f=std::min(1.,x.phase);
   if(motion){
    x.current=x.start+(x.end-x.start)*f*f*(3-2*f);
    if(!x.chordWait&&audible&&x.ev.hit&&f>=x.ev.delay){x.pitch=x.next;x.vel=x.velocity*.1f;}
   }
   float local=(f-x.ev.delay)/std::max(.01f,1.f-x.ev.delay)*x.rat;
   float part=local-std::floor(local);
   bool high=local<0?x.tieIn:(x.ev.tied||(local<x.rat&&part<std::min(.999f,l.p[Gate]*.01f)));
   bool gate=run&&audible&&(freeze||(x.chordWait?(x.ev.hit&&x.ev.tied):(x.ev.hit&&x.started&&high)));
   if(ext&&(!locked||elapsed>=period)&&!freeze)gate=false;
   if(ui.gate.load()!=gate)ui.gate=gate;
   float data[]={x.pitch,gate?float(l.p[drift::Level]):0.f,x.current-driftOffset,run&&!freeze&&x.eos&&f<.5f?10.f:0.f,x.vel};
   for(int c=0;c<5;c++){
    auto jack=[c](int track){return c==4?VelOut+track:4*track+c;};
    auto& out=outputs[jack(t)];
    bool hub=(t+1)%group==0;
    out.setChannels(hub?group:1);
    if(!hub)out.setVoltage(data[c]);
    outputs[jack(t/group*group+group-1)].setVoltage(data[c],t%group);
   }
   if(motion){
    double advance=delta*rates[l.p[Rate]];
    if(ext&&elapsed+a.sampleTime>=period-1e-10)
     x.phase=std::min(.999999,x.phase+advance);
    else x.phase+=advance;
   }
  }
 }
};
#include "panel.hpp"
void init(Plugin* p){pluginInstance=p;p->addModel(createModel<Drift,DriftWidget>("Drift"));}
