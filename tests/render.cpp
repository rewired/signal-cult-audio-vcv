#include <common.hpp>
#include <cassert>
#include <plugin/Model.hpp>
#include <app/RackWidget.hpp>
#include <app/ModuleWidget.hpp>
#include <ui/Menu.hpp>
#include <engine/Module.hpp>
#include <asset.hpp>
#include <system.hpp>
#include <random.hpp>
#include <audio.hpp>
#include <rtaudio.hpp>
#include <midi.hpp>
#include <rtmidi.hpp>
#include <midiloopback.hpp>
#include <keyboard.hpp>
#include <gamepad.hpp>
#include <plugin.hpp>
#include <library.hpp>
#include <network.hpp>
#include <settings.hpp>
#include <context.hpp>
#include <engine/Engine.hpp>
#include <history.hpp>
#include <app/Browser.hpp>
#include <app/Scene.hpp>
#include <patch.hpp>
#include <ui/common.hpp>
#include <window/Window.hpp>
using namespace rack;
#ifdef DRIFT_CAPTURE
#include "../docs/drift/capture.hpp"
using Probe=ManualProbe;
#elif defined(DRIFT_UI_TEST)
#include "ui.hpp"
using Probe=UIProbe;
#else
struct Probe:widget::Widget {
 int frame=0;
 void step() override {
  frame++;
  if(frame==15)for(int i=1;i<=8;i++){
   auto m=APP->engine->getModule(i);if(!m)continue;
   for(int j=0;j<m->getNumInputs();j++)if(m->inputs[j].isConnected())fprintf(stderr,"connected %d %d %s\n",i,j,m->getInputInfo(j)->name.c_str());
  }
  if(frame==3){APP->scene->rackScroll->zoomToModules();settings::preferDarkPanels=true;}
  if(frame==30)APP->window->screenshot(asset::user("dark.png"));
  if(frame==40)settings::preferDarkPanels=false;
  if(frame==60)APP->window->screenshot(asset::user("light.png"));
  if(frame==72)APP->window->close();
 }
};
#endif
int main(int argc,char** argv){
 if(argc<4)return 1;
#ifdef DRIFT_CAPTURE
 if(argc==5)capturePatch=argv[4];
#endif
 settings::devMode=true;asset::systemDir=argv[1];asset::userDir=argv[2];
 system::init();system::resetFpuFlags();asset::init();logger::init();random::init();string::init();
 settings::init();settings::load();settings::showTipsOnLaunch=false;network::init();audio::init();rtaudioInit();midi::init();rtmidiInit();
 keyboard::init();gamepad::init();midiloopback::init();plugin::init();app::browserInit();library::init();ui::init();window::init();
 auto ctx=new Context;contextSet(ctx);
 ctx->midiLoopbackContext=new midiloopback::Context;
 ctx->engine=new engine::Engine;ctx->event=new widget::EventState;ctx->history=new history::State;
 ctx->scene=new app::Scene;ctx->event->rootWidget=ctx->scene;ctx->patch=new patch::Manager;
 try {ctx->window=new window::Window;} catch(const std::exception& e){fprintf(stderr,"Window init failed: %s\n",e.what());return 2;}ctx->window->setSize({1250,800});ctx->patch->launch(argv[3]);
#ifdef DRIFT_PATCH_TEST
 #undef assert
 #define assert(test) do { if(!(test)){ std::fprintf(stderr,"Host test failed at %d: %s\\n",__LINE__,#test);return 3; } } while(false)
 for(int file=3;file<argc;file++){
 if(file>3)ctx->patch->load(argv[file]);
 auto e=ctx->engine;
 json_t* patch=json_load_file(argv[file],0,nullptr);
 assert(patch);
 auto ids=e->getModuleIds();
 assert(ids.size()==json_array_size(json_object_get(patch,"modules")));
 assert(e->getCableIds().size()==json_array_size(json_object_get(patch,"cables")));
 json_decref(patch);
 e->setSampleRate(48000);
 e->stepBlock(512);
 int count=0;
 for(auto id:ids){
  auto m=e->getModule(id);
  if(m->model->slug!="Drift")continue;
  count++;
  assert(m->model->getManualUrl()=="https://rewired.github.io/signal-cult-audio-vcv/drift/#all");
  assert(m->getNumInputs()==19&&m->getNumOutputs()==41&&m->getNumParams()==682);
  ui::Menu menu;
  ctx->scene->rack->getModule(id)->appendContextMenu(&menu);
  assert(menu.children.size()>=14);
  auto state=m->toJson();
  auto before=m->dataToJson();
  float bpm=m->params[5].getValue();
  e->resetModule(m);
  assert(m->params[5].getValue()==120);
  m->fromJson(state);
  auto after=m->dataToJson();
  assert(json_equal(before,after)&&m->params[5].getValue()==bpm);
  json_decref(after);json_decref(before);json_decref(state);
 }
 assert(count);
 e->stepBlock(2048);
 fprintf(stderr,"PATCH PASS %d Drift, %zu modules, %zu cables\n",count,ids.size(),e->getCableIds().size());
 }
#else
#ifdef DRIFT_CAPTURE
 if(!capturePatch.empty())
#endif
  ctx->engine->startFallbackThread();
 ctx->scene->addChild(new Probe);ctx->window->run();
#endif
 delete ctx;contextSet(nullptr);window::destroy();ui::destroy();library::destroy();midi::destroy();audio::destroy();
 plugin::destroy();network::destroy();settings::destroy();logger::destroy();
}
