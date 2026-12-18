struct ManualProbe:widget::Widget {
 int frame=0;
 void step() override {
  ++frame;
  auto m=APP->engine->getModule(1);
  if(!m){APP->window->close();return;}
  if(frame==3)APP->scene->rackScroll->zoomToModules();
  if(frame>=10&&frame<130){
   int i=(frame-10)/10;
   if(frame%10==0){
    settings::preferDarkPanels=i<6;
    if(i%6==5){
     for(int k=0;k<4;k++){
      int degrees[]={1,6,4,5};
      m->params[310+k].setValue(k<2?1:2);
      m->params[318+k].setValue(2);m->params[326+k].setValue(degrees[k]);
     }
     m->params[334].setValue(1);m->params[342].setValue(2);
    }else{
     m->params[334].setValue(0);m->params[342].setValue(0);
    }
    m->params[307].setValue(i%6);
   }
   if(frame%10==8)APP->window->screenshot(asset::user("page"+std::to_string(i)+".png"));
  }
  if(frame==135)APP->window->close();
 }
};
