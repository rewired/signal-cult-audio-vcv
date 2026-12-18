#pragma once
static void registerTests(){
 static_assert(RangeLow==360&&RangeHigh==368&&FillButton==376&&GrooveSource==377&&ComposeBase==417&&paramCount==682);
 assert(registerName(0)=="C4"&&registerName(-1)=="B3"&&registerName(-23)=="C#2");
 for(int lo=-120;lo<=120;lo++)for(int hi=lo;hi<=120;hi++)for(int p=-120;p<=120;p++){
  int result=p;
  bool fits=fitRegister(result,lo,hi);
  assert(fits==(lo+wrap(p-lo,12)<=hi));
  if(fits){
   assert(result>=lo&&result<=hi&&!wrap(p-result,12));
   if(p>=lo&&p<=hi)assert(p==result);
  }
 }
 Drift m;
 for(int t=0;t<8;t++){
  assert(m.val(RangeLow+t)==-120&&m.val(RangeHigh+t)==120);
  assert(!m.getParamQuantity(RangeLow+t)->randomizeEnabled);
 }
 m.put(Scale,2);m.put(trackParamId(0,Chance),100);m.readMap();m.readControls(0);
 auto first=[&](){return m.sound(0,0,m.source(0)).event;};
 m.pattern[0].cell[0]=Cell{132}.pack();
 m.storeScene(0);
 m.put(RangeLow,-24);m.put(RangeHigh,-13);
 assert(first().hit&&first().semi==-20&&m.pattern[0].cell[0]==132);
 m.launch(0);assert(first().semi==-20&&m.val(RangeLow)==-24);
 m.perform(CopyTrack);m.perform(PasteTrack|(1<<4));
 assert(m.val(RangeLow+1)==-24&&m.val(RangeHigh+1)==-13);
 m.put(RangeHigh,-22);assert(!first().hit);
 m.perform(CaptureB);assert(Cell::unpack(m.pattern[0].b[0]).pitch==132);
 m.put(RangeLow,-120);m.put(RangeHigh,120);assert(first().semi==4);
 m.pattern[0].cell[0]=0;m.put(RoleAt,3);
 m.chord=InputChord{{-10,-7,-3,4},4};m.inner.follow(m.chord);
 m.put(RangeLow,0);m.put(RangeHigh,11);
 assert(first().semi==5);
 m.put(RoleAt,2);assert(first().semi==2);
 m.put(RangeHigh,0);assert(!first().hit);
 m.put(RangeLow,7);assert(!first().hit);
 // Verify real gate/pitch behavior with octave CV from an external module.
 Drift d;
 for(auto& o:d.outputs)o.channels=1;
 d.put(trackParamId(0,Chance),100);d.put(RangeLow,-24);d.put(RangeHigh,-13);
 d.inputs[OctaveIn].channels=1;d.inputs[OctaveIn].setVoltage(5.f);
 d.process({48000,1.f/48000,0});
 float pitch=d.outputs[0].getVoltage()*12;
 assert(pitch>=-24&&pitch<=-13&&d.outputs[1].getVoltage()>0);
 puts("Register limits, pins, scenes, clipboard, capture, Smooth and external octave CV OK");
}
