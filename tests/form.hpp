#pragma once
static void chordTests(){
 static_assert(ChordIn==17&&FillIn==18&&InputCount==19);
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 auto& in=m.inputs[ChordIn];
 m.put(Scale,2);m.put(trackParamId(0,Chance),100);m.put(RoleAt,2);
 in.channels=4;
 int pitches[]={5,0,-15,9};
 for(int i=0;i<4;i++)in.setVoltage(pitches[i]/12.f,i);
 m.readMap();m.readControls(0);m.readChord();
 auto pitch=[&](){return m.sound(0,0,m.source(0)).event.semi;};
 assert(pitch()==-15);
 m.put(RoleAt,3);assert(pitch()==0);
 m.put(RoleAt,4);assert(pitch()==5);
 m.put(RoleAt,0);int freePitch=pitch();
 m.chordDegree=5;assert(pitch()==freePitch);
 m.put(RoleAt,1);assert(m.chord.voice(8,1,0)==9);
 m.pattern[0].cell[0]=Cell{132}.pack();assert(pitch()==4);
 m.pattern[0].cell[0]=0;m.put(RoleAt,2);
 in.channels=1;in.setVoltage(-.5f);m.readChord();
 assert(pitch()==-6&&m.chord.voice(0,4,0)==-6);
 in.channels=0;m.readChord();assert(wrap(pitch(),12)==7);
 in.channels=16;for(int i=0;i<16;i++)in.setVoltage((15-i)/12.f,i);
 m.readChord();assert(m.chord.count==16&&m.chord.note[0]==0&&m.chord.note[15]==15);
 m.storeScene(0);
 // A chord arriving several samples after the downbeat must still win.
 for(int i=0;i<100;i++){
  if(i==6){in.channels=1;in.setVoltage(-1.25f);}
  m.process({48000,1.f/48000,i});
  if(i<6)assert(!m.outputs[1].getVoltage());
 }
 assert(m.outputs[1].getVoltage()==10&&m.outputs[0].getVoltage()==-1.25f);
 in.setVoltage(1.f);for(int i=100;i<500;i++)m.process({48000,1.f/48000,i});
 assert(m.outputs[0].getVoltage()==-1.25f);
 m.launch(0);assert(m.val(RoleAt)==2&&m.val(trackParamId(0,Octave))==0);
 puts("CHORD inversion, roles, pins, 16 channels, clock settling, latch and fallback OK");
}
static void chordTimingTests(){
 static_assert(ChordTiming==358);
 for(int timing=0;timing<3;timing++){
  Drift m;
  assert(m.val(ChordTiming)==0);
  m.put(ChordTiming,timing);m.put(RoleAt,2);m.put(trackParamId(0,Chance),100);
  m.put(trackParamId(0,Rate),17);m.put(Bpm,120);
  for(auto& o:m.outputs)o.channels=1;
  auto& in=m.inputs[ChordIn];in.channels=1;
  for(int i=0;i<100000;i++){
   if(i==6)in.setVoltage(-1.f);
   if(i==6000)in.setVoltage(1.f);
   if(i==24006)in.setVoltage(2.f);
   if(i==96006)in.setVoltage(3.f);
   m.process({48000,1.f/48000,i});
   if(i==100)assert(m.outputs[0].getVoltage()==-1);
   if(i==12100)assert(m.outputs[0].getVoltage()==(timing==0?1:-1));
   if(i==24100)assert(m.outputs[0].getVoltage()==(timing==2?-1:2));
   if(i==96100)assert(m.outputs[0].getVoltage()==3);
  }
  in.channels=0;m.process({48000,1.f/48000,100000});
  assert(!m.chord.count&&!m.chordDisplay.load());
 }
 puts("CHRD note, beat, bar, delayed CV and unplug OK");
}
static void voiceLeadingTests(){
 static_assert(VoiceLeading==359);
 // Mercy Circuit: the two parts start on F and A. F/A keeps F while
 // the bass moves to A. On the final A7, D resolves down to C sharp.
 const int sizes[]={4,4,4,4,5,4,4,5};
 const int chords[][5]={{-10,-7,-3,4},{-14,-7,-3,2},{-15,-7,0,5},{-12,-5,2,7},
                         {-17,-10,-2,5,9},{-14,-7,-3,2},{-15,-8,-5,2},{-15,-8,-5,1,10}};
 for(int mode=0;mode<3;mode++){
  Drift m;
  assert(m.val(VoiceLeading)==0);
  m.put(VoiceLeading,1);m.put(ChordTiming,mode);
  for(auto& o:m.outputs)o.channels=1;
  for(int t=0;t<3;t++){
   m.put(RoleAt+t,2+t);m.put(trackParamId(t,Chance),100);m.put(trackParamId(t,Rate),13);
  }
  auto& in=m.inputs[ChordIn];in.channels=1;m.inputs[0].channels=1;
  int travel=0,direct=0,prev[2]{},frame=0;
  for(int beat=0;beat<32;beat++){
   int c=beat/4;
   for(int f=0;f<500;f++){
    m.inputs[0].setVoltage(f<10?10.f:0.f);
    if(f==6){
     in.channels=sizes[c];
     for(int i=0;i<in.channels;i++)in.setVoltage(chords[c][i]/12.f,i);
    }
    m.process({48000,1.f/48000,frame++});
   }
   auto pitch=[&](int t){return int(std::round(m.outputs[4*t].getVoltage()*12));};
   const int expected[][2]={{-7,-3},{-7,-3},{-7,0},{-5,2},{-7,2},{-7,2},{-8,2},{-8,1}};
   assert(pitch(1)==expected[c][0]&&pitch(2)==expected[c][1]);
   assert(pitch(0)==chords[c][0]&&pitch(1)<pitch(2));
   if(c<=2)assert(pitch(1)==-7);
   for(int t=0;t<2;t++){
    int p=pitch(t+1);bool found=false;
    for(int k=1;k<sizes[c];k++)found|=wrap(p-chords[c][k],12)==0;
    assert(found&&wrap(p-pitch(0),12));
    if(beat%4==0&&c){
     travel+=std::abs(p-prev[t]);
     direct+=std::abs(chords[c][1+t]-chords[c-1][1+t]);
    }
    prev[t]=p;
   }
  }
  assert(travel==11&&direct==23);
  m.pattern[1].cell[0]=Cell{128}.pack();
  assert(m.sound(1,0,m.source(1)).event.semi==m.map.root);
  m.pattern[1].cell[0]=0;
  m.put(Reset,1);m.inputs[0].setVoltage(10);
  for(int i=0;i<100;i++)m.process({48000,1.f/48000,frame++});
  assert(m.inner.ready&&m.inner.low==-8&&m.inner.high==-5);
  in.channels=0;m.process({48000,1.f/48000,frame++});
  assert(!m.inner.ready);
  in.channels=5;m.readChord();
  printf("Mercy Circuit mode %d: inner motion %d vs %d semitones\n",mode,travel,direct);
  m.put(VoiceLeading,0);m.process({48000,1.f/48000,frame++});
  assert(!m.inner.ready&&m.chordPitch(0,3,1)==4);
 }
 InnerVoices voices;
 InputChord c{{0,4,7},3};voices.follow(c);
 assert(voices.ready&&voices.low==4&&voices.high==7);
 c=InputChord{{-5,0,4},3};voices.follow(c);
 assert(voices.low==4&&voices.high==12);
 c=InputChord{{0,0,12,16},4};voices.follow(c);assert(!voices.ready);
 c=InputChord{{-12,0,4,7},4};voices.follow(c);
 assert(voices.ready&&voices.low<voices.high&&wrap(voices.low,12)&&wrap(voices.high,12));
 c.count=1;voices.follow(c);assert(!voices.ready);
}
static void formTests(){
 chordTests();chordTimingTests();voiceLeadingTests();
 static_assert(Page==307&&FormOn==308&&RoleAt==334&&PhraseAt==350);
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 assert(!m.val(FormOn)&&!m.val(ReplyAt)&&!m.val(RoleAt));
 m.put(Scale,2);m.put(trackParamId(0,Chance),100);m.readMap();m.readControls(0);
 auto pitch=[&](int j){return m.sound(0,j,m.source(0)).event.semi;};
 m.pattern[0].cell[0]=Cell{128}.pack();
 m.pattern[0].cell[1]=Cell{132}.pack();
 m.pattern[0].cell[3]=Cell{135}.pack();
 m.put(ReplyAt,1);assert(pitch(4)==0&&pitch(5)==4);
 m.put(ReplyAt,2);assert(pitch(4)==4&&pitch(5)==7);
 m.put(ReplyAt,3);assert(pitch(4)==-3);
 m.put(ReplyAt,4);assert(pitch(5)==-5);
 m.put(ReplyAt,5);assert(pitch(4)==7&&pitch(7)==0);
 m.chordDegree=5;
 for(int role=1;role<=4;role++){
  m.put(RoleAt,role);
  int pc=wrap(pitch(5),12);
  assert(role==1?(pc==7||pc==11||pc==2):pc==(role==2?7:role==3?11:2));
  assert(pitch(0)==0);
 }
 m.put(Scale,13);m.put(Mask,1);m.readMap();
 for(int i=1;i<=12;i++){m.chordDegree=i;assert(wrap(pitch(5),12)==0);}
 m.put(Scale,2);m.put(trackParamId(0,Seed),10);m.storeScene(0);
 m.put(trackParamId(0,Seed),20);m.storeScene(1);
 m.put(FormOn,1);m.put(SceneAt,1);m.put(BarsAt,2);m.put(ChordAt,1);
 m.put(SceneAt+1,8);m.put(SceneAt+2,2);m.put(ChordAt+2,5);
 int frame=0;
 m.inputs[0].channels=1;
 auto beat=[&](){
  for(float v:{0.f,10.f,0.f}){m.inputs[0].setVoltage(v);m.process({48000,1.f/48000,frame++});}
 };
 beat();assert(m.formPos==0&&m.formBar==1&&m.val(trackParamId(0,Seed))==10);
 m.put(Hold,1);for(int i=0;i<8;i++)beat();assert(m.formBar==1);
 m.put(Hold,0);for(int i=0;i<4;i++)beat();assert(m.formBar==2);
 for(int i=0;i<4;i++)beat();
 assert(m.formPos==2&&m.val(trackParamId(0,Seed))==20&&m.chordDegree==5);
 m.put(Reset,1);beat();assert(m.formPos==0&&m.formBar==1);
 m.put(Reset,0);for(int i=0;i<12;i++)beat();assert(m.formPos==0&&m.formBar==1);
 m.put(FormLoop,0);for(int i=0;i<12;i++)beat();
 assert(!m.val(FormOn)&&m.formPos<0&&!m.chordDegree&&m.val(Run));
 Drift internal;
 for(auto& o:internal.outputs)o.channels=1;
 internal.put(FormOn,1);internal.put(ChordAt,1);internal.put(ChordAt+1,4);
 for(int i=0;i<96000;i++)internal.process({48000,1.f/48000,i});
 assert(internal.formPos==0);
 internal.process({48000,1.f/48000,96000});assert(internal.formPos==1);
 puts("FORM replies, harmonies, pins, sparse scale, scene chain, skip, bars, loop, once, hold, reset and clocks OK");
}
