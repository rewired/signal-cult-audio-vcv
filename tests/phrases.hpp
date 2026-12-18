#pragma once
static void phraseTests(){
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 m.put(Scale,3);m.put(Root,2);m.put(PhraseAt,1);m.put(Landing,2);
 m.put(trackParamId(0,Chance),100);m.put(trackParamId(0,Length),8);
 m.put(trackParamId(1,Length),2);
 m.readMap();for(int i=0;i<8;i++)m.readControls(i);
 auto s=[&](int j){return m.sound(0,j,m.source(0));};
 auto& d=m.pattern[0];
 assert(wrap(s(3).event.semi,12)==5);
 m.chord.count=2;m.chord.note[0]=0;m.chord.note[1]=7;
 assert(wrap(s(3).event.semi,12)==7);
 m.chord.count=0;m.put(Landing,3);
 assert(s(3).why==LandingRest&&!s(3).event.hit);
 d.cell[3]=Cell{128}.pack();assert(s(3).event.hit);
 m.put(SpaceFrom,2);m.put(SpaceFrom+1,1);
 m.pattern[1].cell[0]=Cell{128}.pack();m.pattern[1].cell[1]=1;
 assert(s(0).why==SpaceRest&&s(1).event.hit&&s(3).event.hit);
 m.put(SpaceDepth,0);assert(s(0).event.hit);
 m.put(SpaceDepth,100);m.storeScene(0);
 auto saved=m.dataToJson();m.dataFromJson(saved);json_decref(saved);
 m.put(SpaceFrom,0);m.put(Landing,0);m.launch(0);
 assert(m.val(Landing)==3&&m.val(SpaceFrom)==2&&m.val(SpaceDepth)==100);
 m.put(SpaceFrom,0);d.rule[0]=Previous;
 m.process({48000,1.f/48000,0});
 assert(m.view[0].why[0]==RuleMiss+Previous);
 m.resetPlayback();d.cell[0]=1;m.process({48000,1.f/48000,1});
 assert(m.view[0].why[0]==WrittenRest);
 m.takeCommand(0,Grab);assert(!m.takes[0].ready);
 m.clockCount=1;
 for(int i=0;i<3;i++){
  m.stepHistory(true,false);m.recordHit(0,false,0,0);m.recordHit(0,true,2.f/12,7);
 }
 m.takeCommand(0,Grab);auto& a=m.takes[0];
 assert(a.ready&&!a.playing);m.switchTakes();m.readControls(0);
 assert(a.playing&&s(0).event.hit&&m.v[0].line.p[Length]==32&&d.cell[0]==1);
 m.takeCommand(0,Original);assert(a.playing);m.switchTakes();m.readControls(0);
 assert(!a.playing&&!s(0).event.hit&&m.v[0].line.p[Length]==8);
 m.put(extra(0,Protect),1);m.takeCommand(0,Keep);assert(a.ready&&d.cell[0]==1);
 m.put(extra(0,Protect),0);m.takeCommand(0,Keep);
 assert(a.undo&&d.rule[0]==Always&&m.val(trackParamId(0,Length))==32);
 m.takeCommand(0,UndoTake);assert(!a.undo&&d.cell[0]==1&&d.rule[0]==Previous&&m.val(trackParamId(0,Length))==8);
 puts("Step diagnostics, landing, leave space and non-destructive take comparison OK");
}
