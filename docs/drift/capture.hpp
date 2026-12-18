static std::string capturePatch;
struct ManualProbe:widget::Widget {
 int frame=0;
 void step() override {
  ++frame;
  auto m=APP->engine->getModule(1);
  if(!m){APP->window->close();return;}
  if(frame==3){
   settings::preferDarkPanels=true;
   if(capturePatch.empty())APP->scene->rackScroll->zoomToBound(APP->scene->rack->getModule(1)->box);
   else APP->scene->rackScroll->zoomToModules();
   if(capturePatch.empty()){
    for(auto id:APP->engine->getModuleIds())if(id!=1)APP->scene->rack->getModule(id)->hide();
    APP->scene->rack->getCableContainer()->hide();
    APP->scene->rack->getPlugContainer()->hide();
   }
  }
  if(!capturePatch.empty()){
   if(frame==35)APP->window->screenshot(asset::user(capturePatch+".png"));
   if(frame==41)APP->window->close();
   return;
  }
  // Advance the panel fixture only between views so dark and light match.
  auto panel=APP->scene->rack->getModule(1);
  if(frame==5)APP->engine->stepBlock(32000);
  if(frame==15){
   auto p=panel->getAbsoluteOffset({0,0}),b=panel->getAbsoluteOffset(panel->box.size);
   fprintf(stderr,"Panel bounds %g %g %g %g\n",p.x,p.y,b.x,b.y);
  }
  if(frame>=10&&frame<130){
   int shot=(frame-10)/10;
   int i=shot/2+(shot%2)*6;
   if(frame%10==0){
    settings::preferDarkPanels=i<6;
    if(i==5){
     for(int k=0;k<4;k++){
      int degrees[]={1,6,4,5};
      m->params[310+k].setValue(k<2?1:2);
      m->params[318+k].setValue(2);m->params[326+k].setValue(degrees[k]);
     }
     m->params[334].setValue(1);m->params[342].setValue(2);
    }else if(i<5){
     m->params[334].setValue(0);m->params[342].setValue(0);
    }
    m->params[307].setValue(i%6);
    if(i<6)APP->engine->stepBlock(1024);
   }
   if(i==3&&frame%10==3){
    // Show an actual queued scene and its CANCEL control in BANK.
    auto click=[&](float x,float y){
     widget::Widget::ButtonEvent e{};widget::EventContext ctx;
     e.context=&ctx;e.button=GLFW_MOUSE_BUTTON_LEFT;e.action=GLFW_PRESS;
     e.pos=math::Vec(x,y);panel->onButton(e);
    };
    for(int k=3;k>=0;k--){
     m->params[5].setValue(120-4*k);
     APP->engine->stepBlock(64);
     click(266,269);click(266+116*(k%2),119+38*(k/2));
     APP->engine->stepBlock(64);
    }
    click(382,119);
   }
   if(frame%10==8)APP->window->screenshot(asset::user("page"+std::to_string(i)+".png"));
  }
  if(frame==135)APP->window->close();
 }
};
