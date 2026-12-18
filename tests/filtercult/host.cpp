#include <engine/Engine.hpp>
#include <engine/Module.hpp>
#include <app/ModuleWidget.hpp>
#include <context.hpp>
#include <plugin.hpp>
#include <asset.hpp>
#include <random.hpp>
#include <system.hpp>
#include <settings.hpp>
#include <window/Window.hpp>
#include <widget/event.hpp>
#include <cstdio>
using namespace rack;
int main(int argc,char** argv){
    if(argc<3)return 1;
    asset::systemDir=argv[1];asset::userDir=argv[2];settings::devMode=true;
    system::init();asset::init();random::init();string::init();settings::init();
    plugin::init();
    auto ctx=new Context;contextSet(ctx);
    auto e=ctx->engine=new engine::Engine;
    e->setSampleRate(48000);
    if(argc==4){
        auto patch=json_load_file(argv[3],0,nullptr);
        if(!patch)return 11;
        // Passive stereo tap, so validation never opens a hardware device.
        auto modules=json_object_get(patch,"modules");
        size_t index; json_t* item;
        json_array_foreach(modules,index,item)if(json_integer_value(json_object_get(item,"id"))==11){
            json_object_set_new(item,"plugin",json_string("Fundamental"));
            json_object_set_new(item,"model",json_string("Mixer"));
            json_object_del(item,"data");
        }
        e->fromJson(patch);
        if(e->getModuleIds().size()!=json_array_size(modules)||e->getCableIds().size()!=json_array_size(json_object_get(patch,"cables")))return 12;
        json_decref(patch);
        auto transport=e->getModule(10),tap=e->getModule(11),filter=e->getModule(1);
        auto check=[&](bool run,int frames){
            double energy[2]={};
            for(int i=0;i<frames;i++){
                e->stepBlock(1);
                for(int ch=0;ch<2;ch++){
                    double x=tap->inputs[ch].getVoltage();
                    energy[ch]+=x*x;
                }
            }
            printf("RUN %d: energy %g %g, reset %g, gate %g\n",run,energy[0],energy[1],transport->params[1].getValue(),e->getModule(12)->outputs[10].getVoltage());
            return run?(energy[0]>1&&energy[1]>1):(energy[0]==0&&energy[1]==0);
        };
        if(transport->params[0].getValue()||transport->params[1].getValue()||!check(false,4096))return 13;
        transport->params[0].setValue(1);
        if(!check(true,4096))return 14;
        if(filter->inputs[10].isConnected()){
            double notes[]={0,4./12,7./12,1};
            if(filter->outputs[0].getChannels()!=4)return 15;
            for(int c=0;c<4;c++)if(fabs(filter->inputs[10].getVoltage(c)-notes[c])>.001)return 16;
        }
        transport->params[1].setValue(1);
        e->stepBlock(24);
        if(e->getModule(13)->outputs[2].getVoltage()<1)return 17;
        transport->params[1].setValue(0);
        transport->params[0].setValue(0);
        e->stepBlock(512);
        if(!check(false,1024))return 18;
        return 0;
    }

    auto model=plugin::getModel("SignalCultAudio","FilterCult");
    if(!model || !plugin::getModel("SignalCultAudio","Drift"))return 2;
    auto m=model->createModule();
    e->addModule(m);
    engine::Module::ProcessArgs args{48000,1.f/48000,0};
    m->inputs[7].channels=1;
    m->inputs[0].channels=1;
    m->params[7].setValue(1);
    m->params[0].setValue(0);
    for(int j=0;j<71;j++){
        m->inputs[0].setVoltage(10.f*j/70);
        double energy=0;
        for(int i=0;i<8192;i++){
            m->inputs[7].setVoltage(3*sin(i*.04));
            m->process(args);
            float a=m->outputs[0].getVoltage();
            if(!std::isfinite(a)||a!=m->outputs[1].getVoltage())return 3;
            energy+=a*a;
        }
        if(energy<1e-8)return 4;
    }
    m->inputs[8].channels=1;
    m->inputs[8].setVoltage(-1);
    m->params[6].setValue(0);
    m->process(args);
    if(m->outputs[1].getVoltage()!=-1)return 5;
    puts("Rack: 71 CV positions, mono normal and stereo dry passed");fflush(stdout);
    // 16 notes and gates, no external exciter. Verify the four lowest
    // plucked fundamentals against a C major chord using autocorrelation.
    for(int i:{0,7,8}){m->inputs[i].setVoltage(0);m->inputs[i].channels=0;}
    m->params[0].setValue(64);
    m->params[1].setValue(.6);
    m->params[2].setValue(.94);
    m->params[6].setValue(1);
    m->inputs[9].channels=m->inputs[10].channels=16;
    m->outputs[0].channels=m->outputs[1].channels=1;
    double pitches[]={0,4./12,7./12,1};
    for(int c=0;c<16;c++){
        m->inputs[9].setVoltage(c<15?10:0,c);
        m->inputs[10].setVoltage(pitches[c%4],c);
    }
    static double samples[4][8192];
    for(int i=0;i<8192;i++){
        m->process(args);
        if(m->outputs[0].getChannels()!=16||m->outputs[1].getChannels()!=16)return 6;
        if(m->outputs[0].getVoltage(15)!=0)return 7;
        for(int c=0;c<4;c++)samples[c][i]=m->outputs[0].getVoltage(c);
    }
    for(int c=0;c<4;c++){
        double hz=261.625565*exp2(pitches[c]),lag=48000/hz,best=1e20,period=0,energy=0;
        for(int i=2500;i<8000;i++)energy+=samples[c][i]*samples[c][i];
        if(energy<.001)return 8;
        for(double k=floor(lag)-5;k<=lag+5;k+=.05){
            double err=0;
            for(int i=2500;i<8000;i++){
                double d=samples[c][i]-samples[c][i-int(k)]*(1-(k-int(k)))-samples[c][i-int(k)-1]*(k-int(k));
                err+=d*d;
            }
            if(err<best){best=err;period=k;}
        }
        printf("Voice %d: %.2f Hz, target %.2f Hz\n",c+1,48000/period,hz);
        if(fabs(1200*log2(lag/period))>6)return 9;
    }
    m->inputs[9].channels=m->inputs[10].channels=1;
    m->inputs[7].channels=1;m->inputs[7].setVoltage(1.25);
    m->processBypass(args);
    if(m->outputs[0].getChannels()!=1||m->outputs[1].getVoltage()!=1.25)return 10;
    puts("16 voices, gate isolation, chord tuning, bypass passed");
    return 0;
}
