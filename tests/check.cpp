#include "../src/drift/plugin.cpp"
#include <cstdio>
#include <cstdlib>
// Report a failing condition on stderr and exit without opening a Windows abort dialog.
static void checkCondition(bool passed,const char* expr,const char* path,int line){
 if(passed)return;
 std::fprintf(stderr,"%s:%d: check failed: %s\n",path,line,expr);
 std::exit(EXIT_FAILURE);
}
#undef assert
#define assert(expr) checkCondition(bool(expr),#expr,__FILE__,__LINE__)
#include "performance.hpp"
#include "form.hpp"
#include "register.hpp"
#include "steps.hpp"
#include "conditions.hpp"
#include "articulation.hpp"
#include "phrasing.hpp"
#include "music.hpp"
#include "phrases.hpp"
#include "ensemble.hpp"
int main(){
 random::init();
 {
  Drift test;
  test.params[trackParamId(0,Length)].setValue(10000);
  assert(test.val(trackParamId(0,Length))==64);
  test.params[trackParamId(0,Length)].setValue(16);
  test.inputs[4].channels=1;test.inputs[4].setVoltage(5.f);
  test.process({48000,1.f/48000,0});
  assert(test.val(trackParamId(0,Seed))==500);
  test.params[trackParamId(0,Seed)].setValue(73);
  test.resetPlayback();
  test.process({48000,1.f/48000,1});
  assert(test.val(trackParamId(0,Seed))==500);
 }
 performanceTests();formTests();registerTests();stepTests();conditionTests();articulationTests();phrasingTests();musicTests();phraseTests();ensembleTests();
 for(int d=0;d<15;d++)for(int n=1;n<=64;n++){
  Line a,b;a.p[Direction]=b.p[Direction]=d;a.p[Length]=b.p[Length]=n;
  for(int j=0;j<260;j++){
   a.advance(mix(j));b.advance(mix(j+13));
   assert(a.head>=0&&a.head<n);
   if(!a.freeWalk())assert(a.head==b.head);
   auto ev=a.event(a.head,a,j%13,0,0);
   auto sc=scales[j%13];assert(std::find(sc+1,sc+1+sc[0],wrap(ev.semi,12))!=sc+1+sc[0]);
  }
 }
 puts("walks and scales OK");fflush(stdout);
 for(int r=0;r<29;r++){
  Drift m;m.inputs[0].channels=1;m.params[trackParamId(0,Rate)].setValue(r);
  for(int frame=0;frame<=32000;frame++){
   m.inputs[0].setVoltage(frame%500==0?10:0);
   m.process({1000,.001f,frame});
   if(frame%500==0){
    int expected=int(std::floor(frame/500*rates[r]+1e-8))+1;
    int actual=m.v[0].line.pass*16+m.v[0].line.index;
    if(actual!=expected){printf("rate %d frame %d expected %d got %d\n",r,frame,expected,actual);return 1;}
   }
  }
 }
 puts("29 clock rates OK");
 Drift m;
 for(auto& o:m.outputs)o.channels=1;
 m.params[trackParamId(0,Chance)].setValue(100);
 m.params[trackParamId(0,Length)].setValue(2);
 for(int frame=0;frame<=48000;frame++){
  m.params[Roll].setValue(frame==10);
  m.process({48000,1.f/48000,frame});
  assert(m.v[0].line.head==frame/24000%2);
  assert((m.val(trackParamId(0,Seed))==73)==(frame<48000));
  assert(m.outputs[29].getChannels()==8);
  assert(m.outputs[29].getVoltage(0)==m.outputs[1].getVoltage());
 }
 m.params[Hold].setValue(1);
 for(int i=0;i<30000;i++){m.process({48000,1.f/48000,48001+i});assert(m.outputs[1].getVoltage()==10&&m.v[0].line.head==0);}
 m.params[trackParamId(0,Mute)].setValue(1);m.process({48000,1.f/48000,80000});assert(!m.outputs[1].getVoltage());
 puts("internal clock, reseed, poly, freeze, mute OK");
}
