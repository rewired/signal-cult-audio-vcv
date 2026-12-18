#pragma once
static void phrasingTests(){
 Articulation a{0,0,2,6,1,1,7};
 int mask=0;
 for(unsigned visit=0;visit<128;visit++){
  int count=a.count(1,17,0,visit);
  assert(count>=2&&count<=6);mask|=1<<count;
 }
 assert(mask==124);
 for(int shape=0;shape<3;shape++){
  Drift m;
  for(auto& o:m.outputs)o.channels=1;
  auto& d=m.pattern[0];
  m.put(trackParamId(0,Length),3);
  d.cell[0]=Cell{128,0,80,15,9}.pack();
  d.cell[1]=Cell{140,1,80,15,9}.pack();
  d.cell[2]=1;
  d.art[0]=Articulation{0,0,3,3,shape,1,7}.pack();
  d.art[1]=Articulation{0,0,0,0,0,0,7}.pack();
  int edges[]={0,8000+3200*(shape==1?1:shape==2?-1:0),16000+3200*(shape==1?1:shape==2?-1:0)};
  int count=0;bool last=false;
  for(int i=0;i<50000;i++){
   m.process({48000,1.f/48000,i});
   bool gate=m.outputs[1].getVoltage()>0;
   if(gate&&!last){assert(count<3&&std::abs(i-edges[count])<=1);count++;}
   if(i>=23000&&i<35000)assert(gate);
   if(i>36500)assert(!gate);
   if(i==24000||i==26400||i==28800){
    float pitch=m.outputs[0].getVoltage();
    assert(std::abs(pitch-(i-24000)/4800.f)<.001f);
   }
   last=gate;
  }
  assert(count==3);
  d.art[0]=a.pack();m.storeScene(0);
  auto root=m.dataToJson();m.perform(ClearEdits);m.dataFromJson(root);
  assert(d.art[0]==a.pack());m.perform(ClearEdits);m.launch(0);assert(d.art[0]==a.pack());
  m.perform(CopyTrack);m.perform(PasteTrack|(1<<4));assert(m.pattern[1].art[0]==a.pack());
  json_object_del(root,"phrasing");json_object_del(root,"scenePhrasing");
  m.dataFromJson(root);assert(!d.art[0]);m.launch(0);assert(!d.art[0]);json_decref(root);
 }
 puts("Variable hits, ratchet spacing, legato, pitch ramp, scenes, clipboard and older patches OK");
}
