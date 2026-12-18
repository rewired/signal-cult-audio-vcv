#include "../../src/filtercult/channel.hpp"
#include <cstdio>
#include <cstdlib>
using namespace cult;
int main() {
    Channel a,b;
    Setting s;
    for (double rate : {44100.,48000.,96000.}) {
        a.prepare(rate);
        b.prepare(rate);
        for (int m=0;m<ModeCount;m++) {
            s.p.mode=m;
            double power=0;
            for (int i=0;i<16384;i++) {
                s.cutoff=i<8192?90.:127.*(i-8192)/8191.;
                s.p.resonance=i<8192?35:127;
                s.p.drive=i<8192?0:127;
                s.held=i<12000;
                double x=.45*sin(i*.078)+.2*sin(i*.54);
                double y=a.tick(x,s);
                if (!std::isfinite(y)||a.mode!=m||fabs(y)>100) return printf("unstable %d %d %g\n",m,i,y),1;
                if(i<8192)power+=y*y;
                s.mix=0;
                if (b.tick(x,s)!=x) return 2;
                s.mix=1;
            }
            if(power<1e-10)return printf("silent %d\n",m),3;
        }
        printf("%g Hz: %d models passed\n",rate,ModeCount);
    }
}
