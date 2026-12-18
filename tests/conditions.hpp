#pragma once
static void conditionTests(){
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 auto& d=m.pattern[0];
 m.put(trackParamId(0,Length),6);
 for(int j=0;j<6;j++)d.cell[j]=Cell{128}.pack();
 d.rule[0]=FirstBar;d.rule[1]=Previous;d.rule[2]=OnFill;
 d.rule[3]=Previous;d.rule[4]=LastBar;d.rule[5]=EveryTwo+1;
 m.inputs[FillIn].channels=1;
 for(int i=0;i<48*500;i++){
  int pass=i/3000,j=(i/500)%6;
  m.inputs[FillIn].setVoltage(pass==1?1.f:.9f);
  m.put(FillButton,pass==4);
  m.process({1000,.001f,i});
  if(i%500==5){
   bool wanted[]={pass%4==0,pass%4==0,pass==1||pass==4,pass==1||pass==4,pass%4==3,(pass+1)%3==0};
   assert((m.outputs[1].getVoltage()>0)==wanted[j]);
  }
 }
 m.formPos=2;m.put(BarsAt+2,3);
 auto l=m.v[0].line;
 for(int bar=1;bar<=3;bar++){
  m.formBar=bar;l.head=0;assert(m.allows(0,l)==(bar==1));
  l.head=4;assert(m.allows(0,l)==(bar==3));
 }
 l.head=5;
 for(int n=2;n<=16;n++){
  d.rule[5]=EveryTwo+n-2;
  for(unsigned visit=0;visit<48;visit++){
   m.v[0].visits[5]=visit;
   assert(m.allows(0,l)==((visit+1)%n==0));
  }
 }
 m.perform(CaptureB);m.storeScene(0);
 auto root=m.dataToJson();m.perform(ClearEdits);assert(!d.rule[5]);
 m.dataFromJson(root);json_decref(root);assert(d.rule[5]==RuleCount-1);
 m.perform(ClearB);assert(d.rule[5]==RuleCount-1);
 m.perform(ClearEdits);m.launch(0);assert(d.rule[5]==RuleCount-1&&d.b[5]!=0);
 m.perform(CopyTrack);m.perform(PasteTrack|(1<<4));assert(m.pattern[1].rule[2]==OnFill);
 assert(!m.v[0].previous&&!m.v[0].visits[5]);
 // A gate arriving after an early attack cannot make it fire on the grid.
 Drift e;
 for(auto& o:e.outputs)o.channels=1;
 e.put(trackParamId(0,Length),3);
 e.pattern[0].cell[0]=1;
 e.pattern[0].cell[1]=Cell{128,0,0,15,5,-5}.pack();e.pattern[0].rule[1]=OnFill;
 e.pattern[0].cell[2]=128;e.pattern[0].rule[2]=Previous;
 for(int i=0;i<2900;i++){
  e.put(FillButton,(i>=450&&i<700)||(i>=1800&&i<1950));
  e.process({1000,.001f,i});
  if(i==510||i==1010)assert(!e.outputs[1].getVoltage());
  if(i==1930||i==2010||i==2510)assert(e.outputs[1].getVoltage()>0);
 }
 // Late FILL is sampled at its shifted onset, not at the grid edge.
 e.resetPlayback();e.pattern[0].cell[1]=Cell{128,0,0,15,5,5}.pack();
 for(int i=0;i<1400;i++){
  e.put(FillButton,i>=550&&i<600);
  e.process({1000,.001f,i});
  if(i==510)assert(!e.outputs[1].getVoltage());
  if(i==580||i==1010)assert(e.outputs[1].getVoltage()>0);
 }
 puts("Step rules, FORM, fill gate, early attacks, PREV, all visit counts, B, bank and save OK");
}
