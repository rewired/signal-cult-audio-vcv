#pragma once
static void musicTests(){
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 m.put(trackParamId(0,Length),2);m.put(trackParamId(1,Length),2);
 auto& a=m.pattern[0];auto& b=m.pattern[1];
 a.cell[0]=Cell{128,0,40}.pack();a.cell[1]=Cell{140,0,60}.pack();
 b.cell[0]=Cell{135,0,80,0,5,3}.pack();b.cell[1]=Cell{135,0,100,0,5,-3}.pack();
 m.put(GrooveSource,2);m.put(GrooveVel,50);m.put(GrooveGate,100);m.put(GrooveSource+1,1);
 int edges[]={2160,7620,21840,27840};int count=0;bool last=false;
 for(int i=0;i<47000;i++){
  m.process({48000,1.f/48000,i});
  bool high=m.outputs[1].getVoltage()>0;
  if(high!=last){
   assert(count<4&&std::abs(i-edges[count])<3);
   if(high){
    assert(std::abs(m.outputs[33].getVoltage()-(count?8:6))<.01);
    assert(std::abs(m.outputs[0].getVoltage()-(count?1:0))<.01);
   }
   count++;last=high;
  }
 }
 assert(count==4);
 for(int style=0;style<5;style++){
  m.resetPlayback();m.put(GrooveSource,0);m.put(FillStyle,style);m.put(FillButton,1);
  count=0;last=false;
  for(int i=0;i<23000;i++){
   m.process({48000,1.f/48000,i});bool high=m.outputs[1].getVoltage()>0;
   if(high&&!last)++count;
   last=high;
  }
  int expected[]={1,2,4,2,0};assert(count==expected[style]);
 }
 m.put(trackParamId(0,Seed),999999);m.readControls(0);assert(m.v[0].line.p[Seed]==999999);
 m.perform(SaveIdea);assert(m.motifs[0].length==2);
 a.cell[0]=a.cell[1]=0;m.put(music(0,Idea),3);
 assert(m.sound(0,0,m.source(0)).event.semi==12);
 m.storeScene(0);auto data=m.dataToJson();m.dataFromJson(data);json_decref(data);
 m.perform(EraseIdea);m.launch(0);assert(m.motifs[0].length==2&&m.val(music(0,Idea))==3);
 m.put(music(0,ReturnAfter),1);assert(m.sound(0,0,m.source(0)).event.semi==0);
 m.put(trackParamId(0,Follow),2);m.put(music(0,Idea),0);m.put(music(0,Relation),3);m.readControls(0);
 b.cell[0]=1;assert(m.sound(0,0,m.source(0)).event.hit);
 b.cell[0]=128;assert(!m.sound(0,0,m.source(0)).event.hit);
 Drift f;f.put(ChordAt,1);f.put(ChordAt+1,3);f.put(BarsAt,1);f.put(RepeatsAt,2);
 f.advanceForm();f.advanceForm();assert(f.formPos==0&&f.partRepeat==2);
 f.advanceForm();assert(f.formPos==1);
 f.put(TransitionAt+1,3);f.put(BarsAt+1,1);f.advanceForm();assert(!f.val(Run));
 Drift h;h.put(RecordExternal,1);h.inputs[ChordIn].channels=1;h.inputs[ChordIn].setVoltage(.5f);
 h.inputs[FillIn].channels=1;
 for(int i=0;i<2010;i++){
  h.inputs[FillIn].setVoltage(i%250<10?10.f:0.f);
  h.process({1000,.001f,i});
 }
 assert(h.recordedBars==1);h.recallBars(0);
 assert(Cell::unpack(h.pattern[0].cell[0]).pitch==134&&h.pattern[0].cell[1]==1);
 assert(h.val(trackParamId(0,Length))==16&&h.val(trackParamId(0,Rate))==20);
 Drift lead,slave;
 lead.rightExpander.module=&slave;slave.leftExpander.module=&lead;
 slave.put(LinkLeft,1);lead.storeScene(3);slave.storeScene(3);
 lead.requested=3;
 lead.process({48000,1.f/48000,0});
 auto& link=slave.leftExpander;
 assert(link.messageFlipRequested);
 std::swap(link.consumerMessage,link.producerMessage);
 slave.process({48000,1.f/48000,1});
 assert(slave.activeScene==3&&slave.v[0].started);
 lead.put(Run,0);lead.process({48000,1.f/48000,2});
 std::swap(link.consumerMessage,link.producerMessage);
 slave.process({48000,1.f/48000,3});assert(slave.outputs[1].getVoltage()==0);
 lead.rightExpander.module=nullptr;slave.leftExpander.module=nullptr;
 lead.inputs[4].channels=1;lead.inputs[4].setVoltage(5.f);lead.process({48000,1.f/48000,4});
 assert(lead.v[0].pending==500);lead.put(WideSeed,1);lead.process({48000,1.f/48000,5});
 assert(lead.v[0].pending==500000);
 lead.inputs[WeightIn].channels=1;lead.inputs[WeightIn].setVoltage(7.5f);lead.put(MacroInput,4);
 lead.process({48000,1.f/48000,6});assert(lead.requested==6);
 lead.put(music(0,Tension),100);lead.put(PhraseAt,1);
 lead.chordDegree=1;assert(wrap(lead.sound(0,3,lead.source(0)).event.semi,12)==0);
 h.resetHistory();h.clockCount=1;
 for(int i=0;i<70;i++){
  h.stepHistory(true,false);h.recordHit(0,false,0,0);
  h.inputs[ChordIn].setVoltage(i/12.f);h.inputs[FillIn].setVoltage(10.f);
  h.recordHit(0,true,0,0);h.inputs[FillIn].setVoltage(0);h.recordHit(0,false,0,0);
 }
 assert(h.recordedBars==64);
 h.put(CaptureBack,63);h.recallBars(0);
 assert(Cell::unpack(h.pattern[0].cell[0]).pitch==133);
 puts("Link, scene CV, legacy and wide seed CV, tension and 64-bar wrap OK");
 puts("Groove, fills, large seeds, motifs, relations, scene restore, repeats, stop and external capture OK");
}
