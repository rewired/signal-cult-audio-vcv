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
 if(argc!=6)return 1;
 asset::systemDir=argv[1];asset::userDir=argv[2];settings::devMode=true;
 system::init();asset::init();random::init();string::init();settings::init();
 plugin::init();
 auto ctx=new Context;contextSet(ctx);
 auto e=ctx->engine=new engine::Engine;
 e->setSampleRate(48000);

 // Read model metadata for routing, or bounce one of the stereo arrangements.
 if(std::string(argv[3])=="--ports"){
  auto model=plugin::getModel(argv[4],argv[5]);
  if(!model)return 2;
  auto m=model->createModule();
  for(auto p:m->inputInfos)if(p)printf("in %d %s\n",p->portId,p->name.c_str());
  for(auto p:m->outputInfos)if(p)printf("out %d %s\n",p->portId,p->name.c_str());
  for(auto p:m->paramQuantities)if(p&&p->paramId<20)printf("param %d %s %g [%g,%g]\n",p->paramId,p->name.c_str(),p->defaultValue,p->minValue,p->maxValue);
  delete m;
 }else{
  auto patch=json_load_file(argv[3],0,nullptr);
  if(!patch)return 3;
  auto mods=json_object_get(patch,"modules");
  size_t index;json_t* obj;
  json_array_foreach(mods,index,obj)if(json_integer_value(json_object_get(obj,"id"))==8){
   json_object_set_new(obj,"plugin",json_string("Fundamental"));json_object_set_new(obj,"model",json_string("Mixer"));
   json_object_del(obj,"data");
  }
  e->fromJson(patch);
  if(auto run=e->getModule(601))run->params[0].setValue(1);
  if(e->getModuleIds().size()!=json_array_size(mods)||e->getCableIds().size()!=json_array_size(json_object_get(patch,"cables")))return 4;
  for(int i=100;i<108;i++){
   if(!e->getModule(i)||!e->getModule(i+1))return 5;
   e->getModule(i)->rightExpander.moduleId=i+1;
   e->getModule(i+1)->leftExpander.moduleId=i;
  }
  auto master=e->getModule(8),drift=e->getModule(1);
  if(!master||!drift||master->getNumInputs()<2)return 6;
  std::ofstream out(argv[5],std::ios::binary);
  if(!out)return 7;
  double peak=0,sum=0;
  int samples=std::lround(48000*atof(argv[4]));
  for(int i=0;i<samples;i++){
   e->stepBlock(1);
   if(i%48000==0){
    printf("%ds chord",i/48000);
    auto& port=drift->inputs.at(17);
    for(int j=0;j<port.channels;j++)printf(" %.0f",port.getVoltage(j)*12);
    printf(" voices");
    for(int j=0;j<7;j++)printf(" %.0f",drift->outputs[j*4].getVoltage()*12);
    printf(" energy %.2f\n",drift->inputs[14].getVoltage());fflush(stdout);
   }
   float lr[]={master->inputs[0].getVoltage()*.1f,master->inputs[1].getVoltage()*.1f};
   for(double x:lr){if(!std::isfinite(x))return 8;peak=std::max(peak,std::abs(x));sum+=x*x;}
   out.write((char*)lr,sizeof(lr));
  }
  out.close();if(!out||peak<1e-5)return 9;
  printf("Peak %g RMS %g\n",peak,std::sqrt(sum/(2*samples)));
  json_decref(patch);
 }
 delete ctx;contextSet(nullptr);plugin::destroy();return 0;
} catch(const std::exception& e){fprintf(stderr,"%s",e.what());return 2;}
