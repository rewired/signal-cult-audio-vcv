#pragma once
static void stepTests(){
 for(int shift=-7;shift<=7;shift++)for(int p=0;p<=15;p++)for(int g=0;g<=15;g++){
  Cell c{255,8,100,p,g,shift};
  assert(c.pack()>=0&&Cell::unpack(c.pack()).pack()==c.pack());
 }
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 m.put(trackParamId(0,Length),4);m.put(trackParamId(0,Chance),0);
 auto& cells=m.pattern[0].cell;
 cells[0]=Cell{0,0,0,15,5,0}.pack();
 cells[1]=Cell{132,0,0,15,5,-5}.pack();
 cells[2]=Cell{135,0,0,15,9,5}.pack();
 cells[3]=Cell{135,0,0,1,9,0}.pack();
 m.storeScene(0);
 auto data=m.dataToJson();m.perform(ClearEdits);assert(!cells[1]);
 m.dataFromJson(data);json_decref(data);
 int saved=cells[1];assert(Cell::unpack(saved).timing==-5);
 m.perform(CopyTrack);m.perform(PasteTrack|(1<<4));assert(m.pattern[1].cell[1]==saved);
 m.perform(ClearEdits);m.launch(0);assert(cells[1]==saved);
 // 120 BPM at 48 kHz. Count actual transitions, including the wrap.
 int edges[]={0,6000,20400,26400,51600,61800,96000};
 bool last=false;int count=0;
 for(int i=0;i<97000;i++){
  m.process({48000,1.f/48000,i});
  bool high=m.outputs[1].getVoltage()>0;
  if(high!=last){
   assert(count<7&&std::abs(i-edges[count])<=1);
   ++count;last=high;
  }
 }
 assert(count==7);
 cells[0]=Cell{1,0,0,15}.pack();
 assert(!m.sound(0,0,m.source(0)).event.hit);
 cells[0]=Cell{128,0,0,9}.pack();
 int hits=0;
 for(int i=0;i<100;i++){
  m.v[0].line.pass=i;
  hits+=m.sound(0,0,m.source(0)).event.hit;
 }
 assert(hits>25&&hits<75);
 // External pulses at 120 BPM. An early first step starts on reset,
 // then two ratchets straddle the next cycle without a boundary retrigger.
 Drift ext;
 for(auto& o:ext.outputs)o.channels=1;
 ext.inputs[0].channels=1;ext.put(trackParamId(0,Length),2);
 ext.pattern[0].cell[0]=Cell{128,2,0,15,5,-5}.pack();
 ext.pattern[0].cell[1]=Cell{1}.pack();
 int rises[]={0,12000,44400,56400};
 last=false;count=0;
 for(int i=0;i<70000;i++){
  ext.inputs[0].setVoltage(i%24000<10?10.f:0.f);
  ext.process({48000,1.f/48000,i});
  bool high=ext.outputs[1].getVoltage()>0;
  if(high&&!last){
   assert(count<4&&std::abs(i-rises[count])<=1);
   ++count;
  }
  last=high;
 }
 assert(count==4);
 puts("Step probability, gate edges, early/late timing, wrap, save, copy and scenes OK");
}
