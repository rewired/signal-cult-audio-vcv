#pragma once
static void chordTests(){
 static_assert(ChordIn==17&&InputCount==18);
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 auto& in=m.inputs[ChordIn];
 m.put(Scale,2);m.put(pid(0,Chance),100);m.put(RoleAt,2);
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
 m.launch(0);assert(m.val(RoleAt)==2&&m.val(pid(0,Octave))==0);
 puts("CHORD inversion, roles, pins, 16 channels, clock settling, latch and fallback OK");
}
static void formTests(){
 chordTests();
 static_assert(Page==307&&FormOn==308&&RoleAt==334&&PhraseAt==350);
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 assert(!m.val(FormOn)&&!m.val(ReplyAt)&&!m.val(RoleAt));
 m.put(Scale,2);m.put(pid(0,Chance),100);m.readMap();m.readControls(0);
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
 m.put(Scale,2);m.put(pid(0,Seed),10);m.storeScene(0);
 m.put(pid(0,Seed),20);m.storeScene(1);
 m.put(FormOn,1);m.put(SceneAt,1);m.put(BarsAt,2);m.put(ChordAt,1);
 m.put(SceneAt+1,8);m.put(SceneAt+2,2);m.put(ChordAt+2,5);
 int frame=0;
 m.inputs[0].channels=1;
 auto beat=[&](){
  for(float v:{0.f,10.f,0.f}){m.inputs[0].setVoltage(v);m.process({48000,1.f/48000,frame++});}
 };
 beat();assert(m.formPos==0&&m.formBar==1&&m.val(pid(0,Seed))==10);
 m.put(Hold,1);for(int i=0;i<8;i++)beat();assert(m.formBar==1);
 m.put(Hold,0);for(int i=0;i<4;i++)beat();assert(m.formBar==2);
 for(int i=0;i<4;i++)beat();
 assert(m.formPos==2&&m.val(pid(0,Seed))==20&&m.chordDegree==5);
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
