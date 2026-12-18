#include <engine/Engine.hpp>
#include <engine/Cable.hpp>
#include <engine/Module.hpp>
#include <context.hpp>
#include <plugin.hpp>
#include <asset.hpp>
#include <random.hpp>
#include <system.hpp>
#include <settings.hpp>
#include <fstream>
#include <cmath>
using namespace rack;
int main(int argc,char** argv) try {
 if(argc!=5)return 1;
 asset::systemDir=argv[1];asset::userDir=argv[2];settings::devMode=true;
 system::init();asset::init();random::init();string::init();settings::init();
 plugin::init();
 auto ctx=new Context;contextSet(ctx);
 auto e=ctx->engine=new engine::Engine;
 e->setSampleRate(48000);
 auto patch=json_load_file(argv[3],0,nullptr);
 auto mods=json_object_get(patch,"modules");
 size_t index;json_t* obj;
 // Replace the hardware device with a passive stereo tap during offline rendering.
 json_array_foreach(mods,index,obj)if(json_integer_value(json_object_get(obj,"id"))==8){
  json_object_set_new(obj,"plugin",json_string("Fundamental"));json_object_set_new(obj,"model",json_string("Mixer"));
  json_object_del(obj,"data");
 }
 e->fromJson(patch);
  if(auto run=e->getModule(601))run->params[0].setValue(1);
 if(e->getModuleIds().size()!=json_array_size(mods)||e->getCableIds().size()!=json_array_size(json_object_get(patch,"cables")))return 3;
 for(int i=100;i<108;i++){
  e->getModule(i)->rightExpander.moduleId=i+1;
  e->getModule(i+1)->leftExpander.moduleId=i;
 }
 auto master=e->getModule(8),drift=e->getModule(1);
 std::ofstream out("build/relay.f32",std::ios::binary);
 for(int i=0;i<48000*atoi(argv[4]);i++){
  if(i==48000*7)e->getModule(2)->params[376].setValue(1);
  if(i==48000*9)e->getModule(2)->params[376].setValue(0);
  e->stepBlock(1);
  if(i%27429==300){
   auto& port=drift->inputs.at(17);
   printf("%.2f chord",i/48000.);
   for(int j=0;j<port.channels;j++)printf(" %.0f",port.getVoltage(j)*12);
   printf(" voices");
   for(int j=0;j<7;j++)printf(" %.0f",drift->outputs[j*4].getVoltage()*12);
   printf(" energy %.2f oct %.2f\n",drift->inputs[14].getVoltage(),drift->inputs[15].getVoltage());fflush(stdout);
   if(port.channels!=4)return 4;
   if(drift->outputs[1].getVoltage()>0){
    int bass=std::lround(12*drift->outputs[0].getVoltage());
    if(bass< -30||bass> -19||(bass-int(std::lround(12*port.getVoltage())))%12)return 5;
   }
  }
  float lr[]={master->inputs[0].getVoltage()*.1f,master->inputs[1].getVoltage()*.1f};
  out.write((char*)lr,sizeof(lr));
 }
 out.close();
 engine::ParamHandle handle;
 e->addParamHandle(&handle);e->updateParamHandle(&handle,1,385);
 bool mapped=handle.module==drift&&e->getParamHandle(1,385)==&handle;
 e->removeParamHandle(&handle);
 if(!mapped)return 7;
 engine::Cable* chordCable=nullptr;
 for(auto id:e->getCableIds()){
  auto c=e->getCable(id);
  if(c->inputModule==drift&&c->inputId==17)chordCable=c;
 }
 if(!chordCable)return 8;
 e->removeCable(chordCable);e->stepBlock(48000);
 if(drift->inputs[17].isConnected())return 9;
 e->addCable(chordCable);e->stepBlock(120000);
 if(drift->inputs[17].getChannels()!=4)return 10;
 auto saved=drift->toJson();auto before=drift->dataToJson();
 drift->fromJson(saved);auto after=drift->dataToJson();
 if(!json_equal(before,after))return 6;
 puts("Rack parameter handle, CHRD unplug/reconnect and state restore OK");
 json_decref(before);json_decref(after);json_decref(saved);
 json_decref(patch);delete ctx;contextSet(nullptr);plugin::destroy();
 return 0;
} catch(const std::exception& e){fprintf(stderr,"%s",e.what());return 2;}
