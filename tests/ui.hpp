#include <app/ModuleWidget.hpp>
#include <app/Switch.hpp>
#include <app/PortWidget.hpp>
#include <ui/MenuItem.hpp>
#include <cassert>
struct UIProbe:widget::Widget {
 int frame=0;
 void step() override {
  frame++;
  auto panel=APP->scene->rack->getModule(1);
  if(!panel){APP->window->close();return;}
  auto m=panel->module;
  auto click=[&](float x,float y){
   widget::Widget::ButtonEvent e{};widget::EventContext ctx;
   e.context=&ctx;e.button=GLFW_MOUSE_BUTTON_LEFT;e.action=GLFW_PRESS;e.mods=0;
   e.pos=math::Vec(x+60,y);panel->onButton(e);
  };
  auto check=[&](const char* name,bool ok){fprintf(stderr,"verify %s %s\n",name,ok?"PASS":"failed");};
  auto screenshot=[&](const char* f){APP->window->screenshot(asset::user(std::string(f)+".png"));};
  if(frame==3){APP->scene->rackScroll->zoomToModules();settings::preferDarkPanels=true;}
  if(frame==10){
   auto button=[&](int id,int x,int y,bool momentary){
    auto b=dynamic_cast<app::Switch*>(panel->getParam(id));
    return b&&b->box.getCenter()==math::Vec(x,y)&&b->momentary==momentary;
   };
   check("RUN RST HOLD FILL ALL positions and modes",button(0,187,15,false)&&button(2,238,15,true)
    &&button(1,289,15,false)&&button(376,340,15,true)&&button(4,412,15,true));
   check("ROLL beside SEED",button(3,520,71,true));
   check("FILL IN in left bank",panel->getInput(18)->box.getCenter()==math::Vec(36,15));
   ui::Menu menu;
   panel->appendContextMenu(&menu);
   int found=0;
   for(auto child:menu.children){
    auto item=dynamic_cast<ui::MenuItem*>(child);
    if(item&&item->text=="Open visual manual"){
     ++found;
#ifdef DRIFT_OPEN_MANUAL
     item->onAction({});
#endif
    }
   }
   check("manual menu",found==1);
   check("Rack manual target",m->model->getManualUrl()=="https://rewired.github.io/signal-cult-audio-vcv/drift/#all");
  }
  if(frame==18)screenshot("overview");
  if(frame==22)click(375,367);
  if(frame==26){
   check("EDIT",m->params[307].getValue()==1);
   click(210,62);check("track label inert",m->params[9].getValue()==0);
   click(258,62);check("next track",m->params[9].getValue()==1);
   click(163,62);check("previous track",m->params[9].getValue()==0);
   click(278,62);check("TRACK LOCK left edge",m->params[250].getValue()==1);
   click(347,62);check("TRACK LOCK right edge",m->params[250].getValue()==0);
   float length=m->params[25].getValue();
   m->params[25].setValue(7);
   click(191,142);click(163,88);click(258,88);
   m->params[25].setValue(length);
  }
  if(frame==29){click(200,329);click(300,329);}
  if(frame==34){
   auto j=m->dataToJson();
   auto steps=json_array_get(json_object_get(j,"steps"),0);
   check("step write",json_integer_value(json_array_get(steps,1))>4096);
   json_decref(j);screenshot("editor");
  }
  if(frame==36){
   float length=m->params[25].getValue();
   m->params[25].setValue(21);
   click(210,88);click(258,88);click(258,88);click(200,329);
   click(163,88);click(200,329);
   auto j=m->dataToJson();
   auto steps=json_array_get(json_object_get(j,"steps"),0);
   auto hits=[&](int i){return (json_integer_value(json_array_get(steps,i))>>8)&15;};
   check("step pages and limits",hits(17)==1&&hits(1)==2);
   json_decref(j);
   m->params[25].setValue(length);
  }
  if(frame==37){
   auto readStep=[&](){
    auto j=m->dataToJson();
    int step=json_integer_value(json_array_get(json_array_get(json_object_get(j,"steps"),0),1));
    json_decref(j);return step;
   };
   int original=readStep();
   click(265,307);check("REST keeps hits and velocity",readStep()==((original&~255)|1));
   click(303,307);check("button gap inert",readStep()==((original&~255)|1));
   click(342,307);check("CLEAR STEP removes overrides",readStep()==0);
  }
  if(frame==38)click(408,367);
  if(frame==41){check("PLAY",m->params[307].getValue()==2);click(336,231);}
  if(frame==44)click(170,230);
  if(frame==47)click(258,61);
  if(frame==50)click(259,231);
  if(frame==56){
   auto j=m->dataToJson();
   check("copy paste + capture",json_integer_value(json_array_get(json_array_get(json_object_get(j,"steps"),1),64))>0);
   json_decref(j);screenshot("play");
  }
  if(frame==57)click(160,88);
  if(frame==59)check("rhythm preview opens EDIT",m->params[307].getValue()==1);
  if(frame==60)click(440,367);
  if(frame==64){click(205,268);click(170,130);}
  if(frame==70){
   auto j=m->dataToJson();check("scene store",json_array_size(json_array_get(json_object_get(j,"scenes"),0))>0);
   json_decref(j);screenshot("scenes");
  }
  if(frame==74){settings::preferDarkPanels=false;click(475,367);}
  if(frame==79)click(270,141);
  if(frame==81){
   click(186,292);check("black key C#",m->params[6].getValue()==1);
   click(202,330);check("white key D",m->params[6].getValue()==2);
   click(167,330);check("white key C",m->params[6].getValue()==0);
  }
  if(frame==85){check("custom",m->params[7].getValue()==13);screenshot("scale");}
  if(frame==90)click(341,368);
  if(frame==98){check("overview",m->params[307].getValue()==0);screenshot("silver");}
  if(frame==99)click(504,367);
  if(frame==101){
   check("FORM tab",m->params[307].getValue()==5);
   click(198,136);click(198,161);click(198,186);
   click(183,260);click(265,260);click(341,260);click(192,90);
   auto value=[&](int i){return int(m->params[i].getValue());};
   check("arrangement edit",value(308)==1&&value(310)==1&&value(318)==2&&value(326)==1);
   check("track roles and replies",value(335)==1&&value(343)==1&&value(351)==2);
  }
  if(frame==105)click(408,367);
  if(frame==109){click(200,335);click(185,113);click(251,282);}
  if(frame==114){
   check("live groove and rush",m->params[378].getValue()==1&&m->params[410].getValue()==2);
   screenshot("groove");
  }
  if(frame==119)click(375,367);
  if(frame==122){click(260,288);click(305,302);}
  if(frame==126)screenshot("phrasing");
  if(frame==130)APP->window->close();
 }
};
