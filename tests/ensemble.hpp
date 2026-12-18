#pragma once
static void ensembleTests(){
 static_assert(Ensemble==610&&ArpMode==618&&Journey==674&&paramCount==682);
 for(int n=1;n<=48;n++)for(int j=0;j<79;j++)for(int mode=0;mode<16;mode++){
  int k=arpIndex(mode,j,n,999999);
  assert(k>=0&&k<n);
 }
 Drift m;
 m.put(trackParamId(0,Chance),100);m.put(trackParamId(0,Rate),20);m.put(Scale,3);m.put(Root,2);
 m.readMap();m.readControls(0);
 auto step=[&](int j){return m.sound(0,j,m.source(0));};
 m.put(Ensemble,5);m.put(ArpSpan,3);
 assert(step(0).event.semi==2&&step(1).event.semi==5&&step(2).event.semi==9&&step(3).event.semi==14);
 m.chord.count=3;m.chord.note[0]=-3;m.chord.note[1]=0;m.chord.note[2]=5;
 m.put(ArpMode,1);assert(step(0).event.semi==29);
 m.pattern[0].cell[0]=1;assert(!step(0).event.hit);
 m.pattern[0].cell[0]=128;assert(step(0).event.semi==2);
 m.pattern[0].cell[0]=0;m.put(Breath,100);m.put(PhraseAt,1);
 assert(step(3).why==BreathRest);
 m.put(Memory,80);m.put(Journey,1);m.storeScene(0);
 auto data=m.dataToJson();m.dataFromJson(data);m.put(Ensemble,0);m.launch(0);
 assert(m.val(Ensemble)==5&&m.val(Memory)==80&&m.val(Journey)==1);
 auto g=json_array_get(json_object_get(data,"sceneGrooves"),0);
 while(json_array_size(g)>64)json_array_remove(g,json_array_size(g)-1);
 m.dataFromJson(data);json_decref(data);m.launch(0);
 assert(!m.val(Ensemble)&&!m.val(Breath)&&m.val(ArpSpan)==1);
 m.put(Journey,1);m.formPos=0;m.formBar=1;m.clockCount=1;m.put(BarsAt,2);
 assert(m.energyAt(0)==0);m.formBar=2;m.clockCount=0;assert(m.energyAt(0)==100);
 m.resetHistory();m.barStart=64;m.recordedBars=4;m.barNumber=4;
 for(int k=0;k<4;k++){
  m.tape[0][16*k]=Cell{130}.pack();
  m.tape[0][16*k+1]=Cell{130}.pack();
 }
 m.scoreBars(0);assert(m.finds[0][0].end==4&&m.finds[0][2].end==4);
 m.takeCommand(0,10);assert(m.takes[0].ready);
 m.resetHistory();assert(m.finds[0][0].end==-1);
 puts("Ensemble, arp bounds, overlays, scene compatibility, Journey and take markers OK");
}
