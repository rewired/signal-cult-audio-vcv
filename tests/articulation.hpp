#pragma once
static void articulationTests(){
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 auto& d=m.pattern[0];
 for(int dynamic=0;dynamic<=6;dynamic++)for(int flam=0;flam<=15;flam++){
  Articulation a{dynamic,flam};
  d.art[0]=a.pack();d.rule[0]=RuleCount-1;d.b[0]=Cell{132,8,100}.pack();
  int word=d.savedB(0);assert(word>=0);
  d.loadB(0,word);
  assert(d.art[0]==a.pack()&&d.rule[0]==RuleCount-1&&Cell::unpack(d.b[0]).velocity==100);
 }
 d.loadB(0,128|(OnFill<<19));assert(!d.art[0]&&d.rule[0]==OnFill);
 m.put(trackParamId(0,Length),4);m.put(trackParamId(0,Tie),100);
 d.cell[0]=Cell{128,2,70,15,9}.pack();d.rule[0]=Always;
 d.art[0]=Articulation{2,6}.pack();
 d.cell[1]=Cell{128,1,80,15,9,-2}.pack();d.art[1]=Articulation{5,4}.pack();
 d.cell[2]=Cell{128,1,90,15,9,2}.pack();d.art[2]=Articulation{3,5}.pack();
 d.cell[3]=128;d.art[3]=d.art[0].load();d.rule[3]=OnFill;
 // At 120 BPM the first beat includes one grace and two main ratchets.
 // Check actual VEL and GATE outputs on every rising edge.
 int frames[]={0,1440,12000,22560,23520,49440,50640};
 float velocity[]={3.6f,9,9,1.28f,3.2f,4,10};
 int rises=0;bool last=false;
 for(int i=0;i<95000;i++){
  m.process({48000,1.f/48000,i});
  bool high=m.outputs[1].getVoltage()>0;
  if(high&&!last){
   assert(rises<7&&std::abs(i-frames[rises])<=2);
   assert(std::abs(m.outputs[VelOut].getVoltage()-velocity[rises])<.001f);
   rises++;
  }
  last=high;
 }
 assert(rises==7);
 m.perform(CaptureB);assert(Cell::unpack(d.b[0]).velocity==70);
 m.storeScene(0);auto data=m.dataToJson();m.perform(ClearEdits);assert(!d.art[0]);
 m.dataFromJson(data);json_decref(data);int saved=d.art[0];assert(saved==50);
 m.perform(ClearB);assert(d.art[0]==saved);
 m.perform(ClearEdits);m.launch(0);assert(d.art[0]==saved&&d.rule[3]==OnFill);
 m.perform(CopyTrack);m.perform(PasteTrack|(1<<4));assert(m.pattern[1].art[0]==saved);
 // With an external clock, eight hits in 125 ms leave just 6.25 ms
 // for the grace interval. The remaining seven ratchets stay on their grid.
 Drift fast;
 for(auto& o:fast.outputs)o.channels=1;
 fast.inputs[0].channels=1;fast.inputs[0].setVoltage(10);
 fast.put(trackParamId(0,Rate),20);
 fast.pattern[0].cell[0]=Cell{128,8,80,15,9}.pack();
 fast.pattern[0].art[0]=Articulation{0,15}.pack();
 rises=0;last=false;
 for(int i=0;i<6000;i++){
  fast.process({48000,1.f/48000,i});
  bool high=fast.outputs[1].getVoltage()>0;
  if(high&&!last){
   int expected=rises==0?0:rises==1?300:(rises-1)*750;
   assert(std::abs(i-expected)<=1);
   ++rises;
  }
  last=high;
 }
 assert(rises==9);
 puts("Accents, ghosts, flam timing, ratchets, conditions, VEL, capture, scenes and copy OK");
}
