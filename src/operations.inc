 // Commands from the display are executed on the engine thread at control rate.
 PatternData pattern[8];
 SceneSlot bank[8];
 ScaleMap map;
 InputChord chord;
 InnerVoices inner;
 int chordPitch(int pitch,int role,int octave) const {
  if(inner.ready&&(role==3||role==4))
   return std::clamp((role==3?inner.low:inner.high)+12*octave,-120,120);
  return chord.voice(pitch,role,octave);
 }
 int chordLatchWait=0;
 std::atomic<unsigned> chordDisplay{0};
 void readChord(){
  chord.read(inputs[ChordIn]);
  unsigned display=chord.count;
  for(int i=0;i<std::min(chord.count,6);i++)display|=unsigned(wrap(chord.note[i],12))<<(5+4*i);
  chordDisplay.store(display,std::memory_order_relaxed);
 }
 int clipboard[perTrack+5]{},clipPhrasing[64]{};
 std::atomic<int> copied{-1},requested{-1},activeScene{-1},liveRoot{0},liveWeight{0};
 dsp::RingBuffer<int,32> commands;
 int clockCount=0;
 std::atomic<int> formPos{-1},formBar{0},chordDegree{0};
 void rewindForm(){formPos=-1;formBar=0;chordDegree=0;}
 // Called once on the downbeat. Empty or missing scenes never erase the live pattern.
 int advanceForm(){
  int pos=formPos.load();
  if(pos>=0&&formBar<val(BarsAt+pos)){++formBar;return -1;}
  for(int k=0;k<8;k++){
   if(++pos==8){
    if(!val(FormLoop)){put(FormOn,0);break;}
    pos=0;
   }
   int scene=val(SceneAt+pos)-1,degree=val(ChordAt+pos);
   bool saved=scene>=0&&bank[scene].valid;
   if(!saved&&!degree)continue;
   formPos=pos;formBar=1;chordDegree=degree;
   return saved?scene:-1;
  }
  rewindForm();return -1;
 }
 void send(int op,int t,int arg=0){if(!commands.full())commands.push((arg<<8)|(t<<4)|op);}
 void resetPerformance(){
  for(auto& d:pattern)d.clear();
  for(auto& scene:bank)scene.valid=false;
  requested=-1;activeScene=-1;copied=-1;commands.clear();clockCount=0;rewindForm();
  elapsed=0;period=.5;seedCV=seedTrack=-1;
 }
 void configureExtras(){
  configInput(FillIn,"Fill gate (1 V or higher enables FILL steps)");
  configButton(FillButton,"Hold for fill");
  configInput(ChordIn,"CHRD - Chord in (polyphonic 1 V/oct, assign roles on FORM)");
  configInput(RootIn,"ROOT - Root note (1 V/oct, global)");configInput(WeightIn,"WT - Weight - favor chord tones (0 to 10 V, global)");
  configInput(OctaveIn,"OCT - Octave (+/-5 V, CV target)");configInput(HumanizeIn,"HMNZ - Humanize - delay note starts (0 to 10 V, CV target)");
  auto number=[&](int i,int lo,int hi,int def,std::string name){
   auto q=configParam(i,lo,hi,def,name);q->snapEnabled=true;return q;
  };
  configSwitch(Page,0,5,0,"Display",{"All","Edit","Play","Bank","Key","Form"})->randomizeEnabled=false;
  configSwitch(VoiceLeading,0,1,0,"Chord voice leading",{"Direct","Smooth"});
  configSwitch(ChordTiming,0,2,0,"Chord input timing",{"Note","Beat","Bar"});
  configSwitch(FormOn,0,1,0,"Arrangement",{"Off","On"});
  configSwitch(FormLoop,0,1,1,"Arrangement playback",{"Once","Loop"});
  for(int i=0;i<8;i++){
   auto part="Part "+std::to_string(i+1)+" / ";
   auto trk="Track "+std::to_string(i+1)+" / ";
   configParam<RegisterQuantity>(RangeLow+i,-120,120,-120,trk+"Lowest note")->snapEnabled=true;
   configParam<RegisterQuantity>(RangeHigh+i,-120,120,120,trk+"Highest note")->snapEnabled=true;
   number(SceneAt+i,0,8,0,part+"Scene (0 = keep)");
   number(BarsAt+i,1,16,1,part+"Bars");
   number(ChordAt+i,0,12,0,part+"Scale degree (0 = free)");
   configSwitch(RoleAt+i,0,4,0,trk+"Chord role",{roles,roles+5});
   configSwitch(ReplyAt+i,0,5,0,trk+"Motif reply",{replies,replies+6});
   configSwitch(PhraseAt+i,0,3,1,trk+"Motif steps",{"2","4","8","16"});
  }
  for(int id=FormOn;id<paramCount;id++)getParamQuantity(id)->randomizeEnabled=false;
  number(GlobalSwing,0,45,0,"Master swing %");
  number(Mask,1,4095,1193,"Custom scale mask")->randomizeEnabled=false;
  configSwitch(Quant,0,1,1,"Scene launch",{"Beat","Bar (4 beats)"})->randomizeEnabled=false;
  for(int t=0;t<8;t++){
   auto prefix=std::to_string(t+1)+" / ";
   configOutput(VelOut+t,prefix+"VEL - Velocity (0 to 10 V)");
   for(int c=0;c<ExtraCount;c++){
    auto s=extraSpec[c];
    auto q=number(extra(t,c),s.lo,s.hi,s.initial,prefix+s.name);
    if(c==Protect||c==Morph)q->randomizeEnabled=false;
   }
  }
 }
 void readMap(){
  map.mode=val(Scale);map.set(val(Mask));
  map.root=inputs[RootIn].isConnected()?wrap(int(std::round(clamp(inputs[RootIn].getVoltage(),-10.f,10.f)*12)),12):val(Root);
  map.weight=std::clamp(val(Weight)+int(std::round(clamp(inputs[WeightIn].getVoltage(),-10.f,10.f)*10)),0,100);
  liveRoot=map.root;liveWeight=map.weight;
 }
 void storeTrack(int t,int* dest){
  for(int i=0;i<trackParamCount;i++)*dest++=val(pid(t,i));
  for(int i=0;i<ExtraCount;i++)*dest++=val(extra(t,i));
  for(auto& cell:pattern[t].cell)*dest++=cell.load();
  for(int j=0;j<64;j++)*dest++=pattern[t].savedB(j);
 }
 void put(int i,int value){
  auto q=getParamQuantity(i);
  params[i].setValue(clamp(float(value),q->minValue,q->maxValue));
 }
 void loadTrack(int t,const int* src){
  if(val(extra(t,Protect)))return;
  for(int i=0;i<trackParamCount;i++)put(pid(t,i),*src++);
  for(int i=0;i<ExtraCount;i++){
   if(i!=Protect)put(extra(t,i),*src);
   ++src;
  }
  for(auto& cell:pattern[t].cell)cell=Cell::unpack(*src++).pack();
  for(int j=0;j<64;j++)pattern[t].loadB(j,*src++);
  v[t].resetRules();
  v[t].pending=-1;v[t].line.lastSeed=-1;
 }
 void storeScene(int slot){
  auto& s=bank[slot];s.valid=false;
  int data[sceneSize];
  for(int t=0;t<8;t++)storeTrack(t,data+t*perTrack);
  for(int i=0;i<10;i++)data[8*perTrack+i]=val(currentGlobals[i]);
  for(int i=0;i<sceneSize;i++)s.data[i].store(data[i],std::memory_order_relaxed);
  for(int t=0;t<8;t++)for(int j=0;j<64;j++)
   s.phrasing[t*64+j]=pattern[t].art[j].load()>>7;
  s.valid=true;activeScene=slot;
 }
 void launch(int slot){
  auto& s=bank[slot];if(!s.valid)return;
  int data[sceneSize];
  for(int i=0;i<sceneSize;i++)data[i]=s.data[i].load(std::memory_order_relaxed);
  for(int t=0;t<8;t++){
   if(val(extra(t,Protect)))continue;
   loadTrack(t,data+t*perTrack);
   for(int j=0;j<64;j++)pattern[t].loadPhrasing(j,s.phrasing[t*64+j]);
   v[t].started=false;v[t].count=0;v[t].phase=0;v[t].ev={};
  }
  for(int i=0;i<10;i++)put(currentGlobals[i],data[8*perTrack+i]);
  activeScene=slot;
 }
 bool allows(int t,const Line& line) {
  const auto& x=v[t];
  int rule=pattern[t].rule[line.head].load();
  switch(rule){
   case Always:return true;
   case FirstBar:case LastBar:{
    int pos=formPos.load();
    if(pos>=0)return formBar.load()==(rule==FirstBar?1:int(params[BarsAt+pos].getValue()));
    unsigned pass=line.pass-(!line.index&&line.pass?1u:0u);
    return pass%4==(rule==FirstBar?0u:3u);
   }
   case OnFill:return filling.load();
   case Previous:return x.previous;
   default:return (x.visits[line.head]+1)%(rule-EveryTwo+2)==0;
  }
 }
 Sound sound(int t,int j,const Line& src,bool playback=true,const Line* preview=nullptr,bool display=false){
  auto& x=v[t];const auto& l=preview?*preview:x.line;auto& d=pattern[t];
  auto notes=map.notes();
  auto ev=l.event(j,src,map.mode,map.root,map.weight,notes);
  int reply=val(ReplyAt+t),span=phraseSteps[val(PhraseAt+t)];
  if(reply&&(j/span)%2){
   // Pair adjacent blocks. Only pitch is borrowed; the answer keeps its own rhythm.
   int start=j/(2*span)*(2*span);
   auto pitchAt=[&](int i){
    int pin=Cell::unpack(d.cell[i]).pitch;
    return pin>1?map.snap(pin-128):l.event(i,src,map.mode,map.root,map.weight,notes).semi;
   };
   int p=pitchAt(start+(reply==5?span-1-j%span:j%span));
   if(reply==2||reply==3)p=shiftDegree(notes,map.root,p,reply==2?2:-2);
   if(reply==4)p=map.snap(2*pitchAt(start)-p-map.root);
   ev.semi=p;
  }
  int n=l.p[Length],hits=std::min(n,x.fx[Pulses]);
  auto cell=Cell::unpack(d.cell[j].load());
  if(playback&&cell.probability)ev.hit=true;
  if(hits)ev.hit=wrap((j-x.fx[Rotation]+l.p[Shift])*hits,n)<hits;
  int rat=x.fx[Repeats];
  int vel=std::clamp(x.fx[Velocity]+(int(mix(991u*l.p[Seed]+j)%201)-100)*x.fx[Spread]/100,1,100);
  int amount=playback?x.fx[Morph]:0;
  if(amount){
   auto b=Cell::unpack(d.b[j].load());
   if(b.pitch){
    if(b.pitch>1)ev.semi=map.snap(int(std::round(((ev.semi-map.root)*(100-amount)+(b.pitch-128)*amount)/100.f)));
    if(int(mix(7907+j)%100)<amount){ev.hit=b.pitch!=1;rat=std::max(1,b.repeats);}
    vel=(vel*(100-amount)+b.velocity*amount+50)/100;
   }
  }
  int degree=chordDegree.load(),role=val(RoleAt+t);
  if(chord.count&&role)ev.semi=chordPitch(ev.semi,role,l.p[Octave]);
  else if(degree&&role)ev.semi=voiceChord(notes,map.root,ev.semi,degree-1,role);
  if(cell.pitch){
   ev.hit=cell.pitch!=1;
   if(ev.hit)ev.semi=map.snap(cell.pitch-128);
  }
  // A local probability replaces generated chance. Rhythm masks, B rests
  // and explicit rests remain silent. Roll once per visit, before ratchets.
  if(playback&&!display&&cell.probability){
   unsigned visit=l.pass*unsigned(l.period())+l.index;
   unsigned roll=mix(0xb871u+l.p[Seed]*101u+j*997u+visit*65537u);
   ev.hit=ev.hit&&int(roll%100)<Cell::chances[cell.probability];
  }
  // SET B captures the phrase before output limiting. Never bake a temporary
  // octave shift or an out-of-range rest into the stored pattern.
  if(playback&&ev.hit&&!fitRegister(ev.semi,val(RangeLow+t),val(RangeHigh+t))){
   ev.hit=false;ev.tied=false;
  }
  if(cell.velocity)vel=cell.velocity;
  if(cell.repeats)rat=cell.repeats;
  // Keep B neutral so recalling a capture cannot apply the accent twice.
  auto art=Articulation::unpack(playback?d.art[j].load():0);
  vel=art.velocity(vel);
  rat=art.count(rat,l.p[Seed],j,x.visits[j]);
  if(rat>1||cell.gate||art.flam)ev.tied=false;
  return {ev,rat,vel,Cell::lengths[cell.gate],cell.timing,5*art.flam,art};
 }
 void perform(int code){
  int t=(code>>4)&7,arg=code>>8;
  auto& d=pattern[t];
  switch(code&15){
   case CopyTrack:
    storeTrack(t,clipboard);
    for(int j=0;j<64;j++)clipPhrasing[j]=pattern[t].art[j].load()>>7;
    clipboard[perTrack]=val(RoleAt+t);clipboard[perTrack+1]=val(ReplyAt+t);clipboard[perTrack+2]=val(PhraseAt+t);
    clipboard[perTrack+3]=val(RangeLow+t);clipboard[perTrack+4]=val(RangeHigh+t);
    copied=t;break;
   case PasteTrack:
    if(copied>=0&&!val(extra(t,Protect))){
     loadTrack(t,clipboard);
     for(int j=0;j<64;j++)pattern[t].loadPhrasing(j,clipPhrasing[j]);
     put(RoleAt+t,clipboard[perTrack]);put(ReplyAt+t,clipboard[perTrack+1]);put(PhraseAt+t,clipboard[perTrack+2]);
     put(RangeLow+t,clipboard[perTrack+3]);put(RangeHigh+t,clipboard[perTrack+4]);
     if(val(pid(t,Follow))==t+1)params[pid(t,Follow)].setValue(0);
    }
    break;
   case CaptureB:{
    auto& src=source(t);
    for(int j=0;j<v[t].line.p[Length];j++){
     auto s=sound(t,j,src,false);
     d.b[j]=Cell{s.event.hit?std::clamp(s.event.semi-map.root+128,2,255):1,s.repeats,s.velocity}.pack();
    }
    for(int j=v[t].line.p[Length];j<64;j++)d.b[j]=d.b[j%v[t].line.p[Length]].load();
    params[extra(t,Morph)].setValue(0);
    break;
   }
   case ClearB:for(auto& b:d.b)b=0;params[extra(t,Morph)].setValue(0);break;
   case RecallSeed:if(arg<=999)v[t].pending=arg;break;
   case SaveScene:storeScene(t);break;
   case ClearEdits:for(auto& cell:d.cell)cell=0;for(auto& rule:d.rule)rule=Always;for(auto& art:d.art)art=0;break;
  }
 }
 void writePerformance(json_t* root){
  auto tracks=json_array(),phrasing=json_array(),scenePhrasing=json_array();
  for(auto& d:pattern){
   auto a=json_array();
   for(auto& x:d.cell)json_array_append_new(a,json_integer(x.load()));
   for(int j=0;j<64;j++)json_array_append_new(a,json_integer(d.savedB(j)));
   for(auto& x:d.history)json_array_append_new(a,json_integer(x.load()));
   json_array_append_new(tracks,a);
   auto p=json_array();
   for(auto& art:d.art)json_array_append_new(p,json_integer(art.load()>>7));
   json_array_append_new(phrasing,p);
  }
  json_object_set_new(root,"steps",tracks);
  auto scenes=json_array();
  for(auto& slot:bank){
   auto a=json_array();
   if(slot.valid)for(auto& x:slot.data)json_array_append_new(a,json_integer(x.load()));
   json_array_append_new(scenes,a);
   auto p=json_array();
   if(slot.valid)for(auto& x:slot.phrasing)json_array_append_new(p,json_integer(x.load()));
   json_array_append_new(scenePhrasing,p);
  }
  json_object_set_new(root,"scenes",scenes);
  json_object_set_new(root,"phrasing",phrasing);
  json_object_set_new(root,"scenePhrasing",scenePhrasing);
 }
 void readPerformance(json_t* root){
  resetPerformance();
  for(int t=0;t<8;t++){
   auto a=json_array_get(json_object_get(root,"steps"),t);
   if(json_array_size(a)==136){
    auto phrasing=json_array_get(json_object_get(root,"phrasing"),t);
    auto get=[&](int i){return int(json_integer_value(json_array_get(a,i)));};
    for(int i=0;i<64;i++){
     pattern[t].cell[i]=Cell::unpack(get(i)).pack();
     pattern[t].loadB(i,get(i+64));
     pattern[t].loadPhrasing(i,json_integer_value(json_array_get(phrasing,i)));
    }
    for(int i=0;i<8;i++)pattern[t].history[i]=std::clamp(get(i+128),-1,999);
   }
   auto scene=json_array_get(json_object_get(root,"scenes"),t);
   if(json_array_size(scene)==sceneSize){
    for(int i=0;i<sceneSize;i++)bank[t].data[i]=json_integer_value(json_array_get(scene,i));
    auto p=json_array_get(json_object_get(root,"scenePhrasing"),t);
    for(int i=0;i<512;i++)bank[t].phrasing[i]=json_integer_value(json_array_get(p,i))&32767;
    bank[t].valid=true;
   }
  }
 }
