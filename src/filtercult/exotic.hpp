#pragma once
#include "oxo/FilterModels.hpp"
#include "freeze.hpp"
#include <memory>

namespace cult {
using namespace oxo::s2;
enum NewMode {
    K35=kFilterModeCount,Wasp,Steiner,Dispersive,Modal,Pluck,ShiftFeedback,
    Freeze,DynamicNotch,Chaos,Fractal,Sideband,ModeCount
};
struct Description {const char* title;const char* shape;const char* detail;};
inline constexpr Description newModes[]={
    {"K-35 / MS-20 style","LP to HP","Clip"},
    {"Wasp style","LP to HP","Bias"},
    {"Steiner-Parker style","Mode","Diodes"},
    {"Dispersive Comb","Disperse","Damping"},
    {"Modal Resonator","Material","Decay"},
    {"Karplus-Strong","Damping","Pluck"},
    {"Shift Feedback","Shift","Delay"},
    {"Spectral Freeze","Freeze","Tilt"},
    {"Dynamic Notch","Follow","Release"},
    {"Chaotic Filter","Chaos","Speed"},
    {"Fractal Bank","Spread","Balance"},
    {"Hilbert Sideband","Sideband","Shift"}
};
static_assert(std::size(newModes)+kFilterModeCount==ModeCount);

// Fast rational Padé approximation of tanh (matches Lambert's continued fraction, |err| < 1e-5).
inline double fastTanh(double x) {
    const double x2=x*x;
    if(x2>24.7)return x>0?1.:-1.;
    return x*(135135.+x2*(17325.+x2*(378.+x2)))/(135135.+x2*(62370.+x2*(3150.+28.*x2)));
}

// Independent two-integrator sections. Bound the frequency below Nyquist
// and use energy-preserving state updates during parameter modulation.
struct Section {
    double z1=0,z2=0;
    struct Tap {double lp,bp,hp;};
    static inline double coeffG(double f){
        return std::tan(M_PI*std::clamp(f,1e-6,.435));
    }
    inline Tap runG(double x,double g,double invDenom,double damping){
        double bp=(z1+g*(x-z2))*invDenom;
        double lp=z2+g*bp;
        z1=2*bp-z1;z2=2*lp-z2;
        return {lp,bp,x-lp-damping*bp};
    }
    inline double runBp(double x,double g,double invDenom){
        double bp=(z1+g*(x-z2))*invDenom;
        double lp=z2+g*bp;
        z1=2*bp-z1;z2=2*lp-z2;
        return bp;
    }
    Tap run(double x,double f,double damping){
        double g=coeffG(f);
        return runG(x,g,1./(1+g*(g+damping)),damping);
    }
};

// Quadrature pair of second-order allpass cascades, coefficients
// after Olli Niemitalo. The two paths differ by one sample.
struct Quadrature {
    double mem[2][8]{},last=0;
    double oscRe=1,oscIm=0,cosStep=1,sinStep=0,lastStep=-1e9;
    int slot=0,normCount=0;
    double shift(double x,double step,double side){
        static constexpr double c[]={.479400835,.876218494,.976597590,.997499256,
                                     .161758498,.733028932,.945349700,.990599157};
        auto branch=[&](int start){
            double v=x;
            for(int j=start;j<start+4;j++){
                double y=c[j]*v+mem[slot][j];
                mem[slot][j]=c[j]*y-v;
                v=y;
            }
            return v;
        };
        double i=last;last=branch(0);
        double q=branch(4);slot^=1;
        if(step!=lastStep){
            lastStep=step;
            const double angle=2*M_PI*step;
            cosStep=std::cos(angle);
            sinStep=std::sin(angle);
        }
        const double nr=oscRe*cosStep-oscIm*sinStep;
        const double ni=oscRe*sinStep+oscIm*cosStep;
        oscRe=nr;oscIm=ni;
        if((++normCount&255)==0){
            const double inv=1./std::sqrt(oscRe*oscRe+oscIm*oscIm);
            oscRe*=inv;oscIm*=inv;
        }
        return i*oscRe+side*q*oscIm;
    }
};

struct Exotic {
    struct State {
        Section bank[15];
        Quadrature iq;
        double a=0,b=0,c=0,env=0,ap[4]{},wander=.3127,time=0;
        int write=0,valid=0,burst=0;
        bool high=false;
        uint32_t seed=0x9e3779b9u;
    } z;
    struct Cache {
        double lastCut=-1e9,f=0.01;
        double k35F=-1,k35G=0;
        double waspF=-1,waspG=0;
        double steinerF=-1,steinerR=-1,steinerG=0,steinerInv=1;
        double shiftF=-1,shiftG=0,shiftInv=1;
        double sideF=-1,sideR=-1,sideG=0,sideInv=1;
        double dispB=-1,dispAlpha=1;
        double modalF=-1,modalR=-1,modalA=-1,modalB=-1;
        int modalCount=0;
        double modalG[8]{},modalInv[8]{},modalW[8]{};
        double fracF=-1,fracR=-1,fracA=-1,fracB=-1,fracNorm=1;
        int fracCount=0,fracIdx[15]{};
        double fracG[15]{},fracInv[15]{},fracW[15]{};
    } cache;
    double rate=48000;
    int freezePhase=0;
    std::unique_ptr<SpectralFreeze> spectral;
    std::vector<float> delay;
    Exotic() : spectral(std::make_unique<SpectralFreeze>()) {}
    void setFreezePhase(int phase){
        freezePhase=phase;
        if(spectral)spectral->setPhase(phase);
    }
    void prepare(double sr){
        rate=sr;delay.resize(size_t(sr/12)+4);
        if(!spectral)spectral=std::make_unique<SpectralFreeze>();
        spectral->setPhase(freezePhase);
        spectral->prepare();
        cache={};
        reset();
    }
    void reset(){z={};cache={};if(spectral)spectral->reset();}
    double read(double n){
        if(delay.size()<4)return 0;
        n=std::isfinite(n)?std::clamp(n,1.,double(delay.size()-2)):1.;
        int a=int(n);
        auto at=[&](int lag){
            if(lag>z.valid)return 0.f;
            int k=z.write-lag;
            return delay[k<0?k+int(delay.size()):k];
        };
        return std::lerp(double(at(a)),double(at(a+1)),n-a);
    }
    void write(double x){
        if(delay.empty())return;
        delay[z.write]=float(x);
        if(++z.write==int(delay.size()))z.write=0;
        z.valid=std::min(z.valid+1,int(delay.size()));
    }
    static double pole(double x,double g,double& s){
        double y=s+g*(x-s);
        s=2*y-s;
        return y;
    }
    double tick(double x,double cutoff,const FilterSlotSettings& p,bool held,bool patched){
        double safeCut=std::isfinite(cutoff)?std::clamp(cutoff,0.,127.):0.;
        if(safeCut!=cache.lastCut){
            cache.lastCut=safeCut;
            cache.f=std::min(.43,18*std::exp2(safeCut/12.7)/rate);
        }
        const double f=cache.f;
        const double r=p.resonance/127.,a=p.shape/127.,b=p.detail/127.;
        x=FilterModel::Drive(x,p.drive);
        switch(p.mode){
        case K35:{
            // Cascaded low passes with a high-passed positive feedback path.
            if(f!=cache.k35F){
                cache.k35F=f;
                double t=std::tan(M_PI*f);
                cache.k35G=t/(1+t);
            }
            const double g=cache.k35G;
            double first=pole(x,g,z.a);
            double gain=1+6*b;
            double k=2.15*r;
            double u=(first+k*(1-g)*((1-g)*z.b-z.c))/(1-k*g*(1-g));
            double low=pole(fastTanh(gain*u)/gain,g,z.b);
            pole(low,g,z.c);
            return std::lerp(low,x-2*first+low,a);
        }
        case Wasp:{
            // Biased inverter-like saturation in a two-integrator loop.
            const double bias=(b-.5)*1.6;
            const double tanhBias=fastTanh(bias);
            auto inv=[&](double v){return fastTanh(2.4*v+bias)-tanhBias;};
            if(f!=cache.waspF){
                cache.waspF=f;
                cache.waspG=std::min(1.,2*std::sin(M_PI*f*.5));
            }
            const double g=cache.waspG;
            const double damp=1.25-1.42*r;
            double hp=0;
            for(int j=0;j<2;j++){
                hp=inv(x-z.b-damp*z.a)*.55;
                z.a=std::clamp(z.a+g*(hp-.08*z.a*z.a*z.a),-2.,2.);
                z.b=std::clamp(z.b+g*.55*inv(z.a),-2.,2.);
            }
            return std::lerp(z.b,hp,a);
        }
        case Steiner:{
            // LP, BP and HP injection points with a nonlinear diode return.
            const double k=1.6-1.53*r;
            if(f!=cache.steinerF||r!=cache.steinerR){
                if(f!=cache.steinerF){
                    cache.steinerF=f;
                    cache.steinerG=std::tan(M_PI*f);
                }
                cache.steinerR=r;
                cache.steinerInv=1./(1+cache.steinerG*(k+cache.steinerG));
            }
            const double g=cache.steinerG;
            const double d=1+5*b;
            const double lp=std::max(0.,1-2*a),hp=std::max(0.,2*a-1);
            const double bp=1-lp-hp;
            const double drive=std::asinh(d*(x+.42*r*z.c))/d;
            const double v=(z.a+g*(drive-z.b))*cache.steinerInv;
            const double low=z.b+g*v;
            z.a=2*v-z.a;z.b=2*low-z.b;
            const double high=drive-low-k*v;
            z.c=fastTanh(lp*low+bp*v+hp*high);
            return z.c;
        }
        case Dispersive:{
            double v=read(1/f);
            double k=.02+.94*a;
            for(double& s:z.ap){
                double y=s-k*v;s=v+k*y;v=y;
            }
            if(b!=cache.dispB){
                cache.dispB=b;
                cache.dispAlpha=b>0?1.-std::pow(.96*b,48000./rate):1.;
            }
            z.a+=cache.dispAlpha*(v-z.a);
            write(fastTanh(x+.992*r*z.a));
            return .5*(x+v);
        }
        case Modal:{
            if(f!=cache.modalF||r!=cache.modalR||a!=cache.modalA||b!=cache.modalB){
                cache.modalF=f;cache.modalR=r;cache.modalA=a;cache.modalB=b;
                int count=0;
                const double baseDamp=(1-r)*(.012+.27*(1-b));
                for(int i=1;i<=8;i++){
                    double partial=f*i*std::sqrt(1+.12*a*a*(i*i-1));
                    if(partial>.435)break;
                    double damp=.001+baseDamp*(1+.12*i);
                    double g=Section::coeffG(partial);
                    cache.modalG[count]=g;
                    cache.modalInv[count]=1./(1+g*(g+damp));
                    cache.modalW[count]=(.05+std::sqrt(damp))/i;
                    ++count;
                }
                cache.modalCount=count;
            }
            double sum=0;
            for(int i=0;i<cache.modalCount;i++)
                sum+=z.bank[i].runBp(x,cache.modalG[i],cache.modalInv[i])*cache.modalW[i];
            return fastTanh(sum);
        }
        case Pluck:{
            if(patched&&held&&!z.high)z.burst=std::max(2,int(1/f));
            z.high=held;
            double excitation=0;
            if(z.burst>0){
                z.seed=z.seed*1664525u+1013904223u;
                excitation=(double(z.seed)/2147483648.-1)*b;
                --z.burst;
            }
            double y=read(1/f-.5*a);
            double loss=std::lerp(y,z.a,.5*a);z.a=y;
            double value=x+excitation+(.68+.318*r)*loss;
            write(value/(1+.08*std::abs(value)));
            return y;
        }
        case ShiftFeedback:{
            double echo=read(1+b*b*rate*.045);
            double shift=a<.5?-1:1;
            double shifted=z.iq.shift(echo,(.005+std::abs(2*a-1))*f,shift);
            if(f!=cache.shiftF){
                cache.shiftF=f;
                cache.shiftG=Section::coeffG(f);
                cache.shiftInv=1./(1+cache.shiftG*(cache.shiftG+.85));
            }
            double y=z.bank[0].runG(x+.98*r*fastTanh(shifted),cache.shiftG,cache.shiftInv,.85).lp;
            write(y);return y+.4*shifted;
        }
        case Freeze:
            return spectral?spectral->tick(x,f,r,b,patched?held:a>.75):x;
        case DynamicNotch:{
            double level=std::abs(x);
            double tau=level>z.env?.002:.01+.65*b*b;
            z.env+=(level-z.env)/(1+tau*rate);
            double center=f*std::exp2((a-.5)*8*std::min(1.,z.env));
            auto y=z.bank[0].run(x,center,1.8-1.77*r);
            return y.lp+y.hp;
        }
        case Chaos:{
            const double rateStep=(.4+250*b*b)/rate;
            z.time+=rateStep;
            if(z.time>=1){
                z.time-=1;z.wander=3.97*z.wander*(1-z.wander);
            }
            z.a+=(z.wander-z.a)*std::min(1.,rateStep*5);
            auto y=z.bank[0].run(fastTanh(x+.6*r*z.b),f*std::exp2(5*a*(z.a-.5)),1.6-1.53*r);
            z.b=fastTanh(y.bp);
            return fastTanh(y.lp);
        }
        case Fractal:{
            // Three levels of a binary self-similar tree in log frequency.
            if(f!=cache.fracF||r!=cache.fracR||a!=cache.fracA||b!=cache.fracB){
                cache.fracF=f;cache.fracR=r;cache.fracA=a;cache.fracB=b;
                const double damp=.04+1.1*(1-r);
                cache.fracNorm=std::sqrt(damp);
                int count=0;
                for(int i=0;i<15;i++){
                    int node=i+1;double oct=0,step=.3+1.7*a,weight=1;
                    while(node>1){
                        oct+=(node&1?step:-step);step*=.38;weight*=.22+.48*b;node/=2;
                    }
                    double freq=f*std::exp2(oct);
                    if(freq<.435){
                        double g=Section::coeffG(freq);
                        cache.fracIdx[count]=i;
                        cache.fracG[count]=g;
                        cache.fracInv[count]=1./(1+g*(g+damp));
                        cache.fracW[count]=weight;
                        ++count;
                    }
                }
                cache.fracCount=count;
            }
            double sum=0;
            for(int k=0;k<cache.fracCount;k++)
                sum+=cache.fracW[k]*z.bank[cache.fracIdx[k]].runBp(x,cache.fracG[k],cache.fracInv[k]);
            return fastTanh(sum*cache.fracNorm);
        }
        case Sideband:{
            const double damp=1.5-1.45*r;
            if(f!=cache.sideF||r!=cache.sideR){
                if(f!=cache.sideF){
                    cache.sideF=f;
                    cache.sideG=Section::coeffG(f);
                }
                cache.sideR=r;
                cache.sideInv=1./(1+cache.sideG*(cache.sideG+damp));
            }
            double bp=z.bank[0].runBp(x,cache.sideG,cache.sideInv);
            return z.iq.shift(fastTanh(bp),f*b,2*a-1);
        }
        default:return x;
        }
    }
};
}
