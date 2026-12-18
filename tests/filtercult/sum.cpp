#include <engine/Engine.hpp>
#include <context.hpp>
#include <random.hpp>
#undef PRIVATE
#include "../../src/filtercult/plugin.cpp"
#include <cassert>
int main(){
    rack::random::init();
    auto ctx=new Context;
    contextSet(ctx);
    ctx->engine=new engine::Engine;
    ctx->engine->setSampleRate(48000);
    auto test=new FilterCult;
    auto reference=new FilterCult;
    for(auto m:{test,reference}){
        ctx->engine->addModule(m);
        m->inputs[LEFT].channels=m->inputs[RIGHT].channels=4;
        m->outputs[0].channels=m->outputs[1].channels=1;
    }
    engine::Module::ProcessArgs args{48000,1.f/48000,0};
    for(int mask=0;mask<16;mask++){
        test->hidden=mask;
        for(int i=0;i<512;i++){
            for(int ch=0;ch<4;ch++){
                float x=(ch+1)*std::sin((i+1)*.025*(ch+1));
                for(auto m:{test,reference}){
                    m->inputs[LEFT].setVoltage(x,ch);
                    m->inputs[RIGHT].setVoltage(-x*.5f,ch);
                }
            }
            test->process(args);
            reference->process(args);
            auto sample=test->scope.shift();
            float dry=0,wet=0;
            for(int ch=0;ch<4;ch++){
                for(int side=0;side<2;side++)
                    assert(test->outputs[side].getVoltage(ch)==reference->outputs[side].getVoltage(ch));
                if(!(mask&(1<<ch))){
                    dry+=test->inputs[LEFT].getVoltage(ch);
                    wet+=reference->outputs[0].getVoltage(ch);
                }
            }
            assert(sample.dry==dry&&sample.wet==wet&&sample.channel==sumTag(4,mask));
        }
    }
    puts("16 visibility masks: both analyzer sums correct, all stereo outputs bit-identical");
}
