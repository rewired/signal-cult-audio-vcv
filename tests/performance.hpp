#include <chrono>
static void performanceTests(){
 Drift m;
 static_assert(Mutation==4&&CycleChance==5&&Humanize==15&&HumanizeIn==16);
 assert(m.getInputInfo(10)->name.find("CYC CHANCE (Cycle Chance")!=std::string::npos);
 const auto& humanizeLabel=m.getInputInfo(HumanizeIn)->name;
 assert(humanizeLabel.find("HMNZ")!=std::string::npos&&humanizeLabel.find("Humanize")!=std::string::npos);
 const auto& weightLabel=m.getInputInfo(WeightIn)->name;
 assert(weightLabel.find("WT")!=std::string::npos&&weightLabel.find("Weight")!=std::string::npos);
 for(int c:{Mutation,CycleChance,Humanize})
  assert(m.getParamQuantity(trackParamId(0,c))->name.find(controlName(c))!=std::string::npos);
 for(auto& o:m.outputs)o.channels=1;
 auto set=[&](int i,int x){m.params[i].setValue(x);};
 auto frame=[&](int f){m.process({48000,1.f/48000,f});};
 auto cv=[&](int i,float x){m.inputs[i].channels=1;m.inputs[i].setVoltage(x);};
 cv(RootIn,-1.f/12);cv(WeightIn,4.5f);cv(OctaveIn,5);cv(HumanizeIn,7.5f);
 frame(0);assert(m.map.root==11&&m.map.weight==45&&m.v[0].line.p[Octave]==3&&m.v[0].line.p[Humanize]==75);
 assert(m.v[1].line.p[Octave]==0&&m.v[1].line.p[Humanize]==0);
 set(Target,0);frame(64);assert(m.v[7].line.p[Humanize]==75);
 for(auto& i:m.inputs){i.setVoltage(0);i.channels=0;}
 set(Scale,13);set(Mask,1|16|128);set(trackParamId(0,Chance),100);frame(128);
 for(int j=0;j<64;j++){
  int sem=m.sound(0,j,m.source(0)).event.semi;
  assert(m.val(Mask)&(1<<wrap(sem,12)));
 }
 set(extra(0,Pulses),5);set(extra(0,Rotation),3);frame(192);
 int count=0;
 for(int j=0;j<16;j++)count+=m.sound(0,j,m.source(0)).event.hit;
 assert(count==5);
 m.pattern[0].cell[1]=Cell{132,4,50}.pack();
 set(trackParamId(0,Seed),462);set(trackParamId(0,Mutation),100);frame(256);
 m.pattern[0].remember(m.v[0].line.p[Seed]);assert(m.pattern[0].history[0]==73);
 for(int i=0;i<48;i++){
  m.v[0].line.advance(0);auto s=m.sound(0,1,m.source(0));
  assert(s.event.semi==4&&s.event.hit&&s.repeats==4&&s.velocity==50);
 }
 m.send(CaptureB,0);frame(320);

 set(trackParamId(0,Seed),818);set(extra(0,Morph),100);frame(384);
 for(int i=0;i<16;i++){
  auto c=Cell::unpack(m.pattern[0].b[i]);auto s=m.sound(0,i,m.source(0));
  assert(s.event.hit==(c.pitch>1));if(s.event.hit)assert(s.event.semi==c.pitch-128);
 }

 m.send(CopyTrack,0);frame(448);m.send(PasteTrack,2);frame(512);
 assert(m.val(trackParamId(2,Seed))==818&&m.pattern[2].cell[1]==m.pattern[0].cell[1]&&m.pattern[2].b[3]==m.pattern[0].b[3]);
 m.send(SaveScene,3);frame(576);
 set(trackParamId(0,Seed),850);set(extra(0,Protect),1);set(trackParamId(2,Seed),900);
 set(All,1);frame(577);assert(m.v[0].pending<0&&m.v[2].pending>=0);set(All,0);
 m.requested=3;
 for(int i=578;i<96001;i++)frame(i);
 assert(m.requested==3&&m.val(trackParamId(2,Seed))==900);
 for(int i=96001;i<96600;i++)frame(i);
 assert(m.requested==-1&&m.val(trackParamId(2,Seed))==818&&m.val(trackParamId(0,Seed))==850);
 auto j=m.dataToJson();Drift clone;clone.dataFromJson(j);json_decref(j);
 assert(clone.bank[3].valid&&clone.pattern[0].cell[1]==m.pattern[0].cell[1]);
 clone.launch(3);assert(clone.val(trackParamId(0,Seed))==818&&clone.val(Mask)==145);
 Line lead,follower;
 lead.p[Mutation]=100;lead.p[Length]=follower.p[Length]=8;
 lead.p[Chance]=follower.p[Chance]=100;follower.p[Octave]=-1;
 bool changed=false;int original[8]{};
 for(int i=0;i<16;i++){
  lead.advance(0);int j=lead.head;
  int pitch=lead.event(j,lead,2,0,0).semi;
  assert(follower.event(j,lead,2,0,0).semi==pitch-12);
  if(i<8)original[j]=pitch;else changed|=original[j]!=pitch;
 }
 assert(changed);
 lead.lastSeed=-1;
 for(int i=0;i<8;i++){lead.advance(0);assert(lead.event(i,lead,2,0,0).semi==original[i]);}
 puts("mutation reset and octave follower OK");
 puts("extra CV, custom scale, Euclid, edit lock, morph, history, clipboard, track lock, scene timing and persistence OK");
 Drift rhythm;
 for(auto& o:rhythm.outputs)o.channels=1;
 rhythm.params[GlobalSwing].setValue(15);rhythm.params[extra(0,Swing)].setValue(10);
 rhythm.params[trackParamId(0,Chance)].setValue(100);rhythm.params[extra(0,Repeats)].setValue(4);
 rhythm.pattern[0].cell[0]=Cell{128,0,60}.pack();
 bool prev=false;int edges=0,first=-1;
 for(int i=0;i<48000;i++){
  rhythm.process({48000,1.f/48000,i});
  bool high=rhythm.outputs[1].getVoltage()>0;
  if(high&&!prev){if(i>=24000&&first<0)first=i;edges++;}
  if(i<24000)assert(std::abs(rhythm.outputs[VelOut+7].getVoltage(0)-6)<.0001);
  prev=high;
 }
 assert(edges==8&&std::abs(first-30000)<=1);
 rhythm.params[StopClock].setValue(1);rhythm.params[Hold].setValue(1);
 double phase=rhythm.v[0].phase;
 for(int i=48000;i<96000;i++){rhythm.process({48000,1.f/48000,i});assert(rhythm.outputs[32].getVoltage()==0&&rhythm.v[0].phase==phase);}
 puts("ratchet edges, swing timing, velocity poly and stopped clock freeze OK");
 for(int hz:{44100,48000,96000}){
  Drift fast;
  for(auto& o:fast.outputs)o.channels=1;
  for(int t=0;t<8;t++){
   fast.params[trackParamId(t,Length)].setValue(64);fast.params[trackParamId(t,Rate)].setValue(28);
   fast.params[trackParamId(t,Mutation)].setValue(100);fast.params[extra(t,Repeats)].setValue(8);
  }
  fast.params[Bpm].setValue(300);
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<3*hz;i++){
   fast.process({float(hz),1.f/hz,i});
   if(i%512==0)for(auto& o:fast.outputs)for(int c=0;c<o.getChannels();c++)assert(std::isfinite(o.getVoltage(c))&&std::abs(o.getVoltage(c))<=10.01f);
  }
  double dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  printf("8 x64 tracks @ %d Hz, 3 seconds DSP in %.3f seconds, %.2f%% realtime\n",hz,dt,dt*100/3);
 }
}
