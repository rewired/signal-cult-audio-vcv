#include "../../src/filtercult/channel.hpp"
#include <cassert>
#include <cstdio>
using namespace cult;
int main(){
    Channel c;
    c.prepare(48000);
    Setting s;
    s.p.mode=Freeze;
    s.patched=true;s.held=false;
    s.cutoff=12.7*log2(750./18.);
    double energy=0;
    for(int i=0;i<96000;i++){
        s.held=i>=8192;
        double y=c.tick(i<16384?.4*sin(2*M_PI*i*750/48000):0,s);
        if(i>48000)energy+=y*y;
    }
    printf("Frozen RMS %.5f\n",sqrt(energy/48000));
    assert(energy>100);
    s.held=false;
    for(int i=0;i<2048;i++)c.tick(0,s);
    assert(fabs(c.tick(0,s))<1e-6);
    s.p.mode=Sideband;
    s.p.detail=127;
    for(int side:{0,127}){
        c.reset();
        s.p.shape=side;
        std::complex<double> lo{},hi{};
        for(int i=0;i<96000;i++){
            double t=2*M_PI*i/48000;
            double y=c.tick(.1*cos(1000*t),s);
            if(i>=48000){
                lo+=std::polar(1.,t*250)*y;
                hi+=std::polar(1.,t*1750)*y;
            }
        }
        printf("Side %d lower/upper %.3f %.3f\n",side,abs(lo),abs(hi));
        assert(side==0?abs(lo)>10*abs(hi):abs(hi)>10*abs(lo));
    }
    for(int mode=K35;mode<ModeCount;mode++){
        s.p.mode=mode;s.held=true;
        double peak=0;
        for(int i=0;i<96000;i++){
            s.cutoff=63.5+63.5*sin(.063*i);
            s.p.resonance=127;
            s.p.shape=(i/31)%128;
            s.p.detail=(i/37)%128;
            double y=c.tick(sin(i*.23),s);
            assert(std::isfinite(y)&&c.mode==mode);
            peak=std::max(peak,fabs(y));
        }
        printf("%d peak %.3f\n",mode,peak);
    }
}
