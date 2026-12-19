#pragma once
#include "oxo/FilterModels.hpp"
#include "freeze.hpp"

namespace cult {
using namespace oxo::s2;
enum NewMode {
    K35=kFilterModeCount,Wasp,Steiner,Dispersive,Modal,Pluck,ShiftFeedback,
    Freeze,DynamicNotch,Chaos,Fractal,Sideband,ModeCount
};
struct Description {const char* title;const char* shape;const char* detail;};
inline constexpr Description newModes[]={
    {"Soft Clip 2-Pole","LP to HP","Clip"},
    {"CMOS Buzz","LP to HP","Bias"},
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

// Independent two-integrator sections. Bound the frequency below Nyquist
// and use energy-preserving state updates during parameter modulation.
struct Section {
    double z1=0,z2=0;
    struct Tap {double lp,bp,hp;};
    Tap run(double x,double f,double damping){
        double g=std::tan(M_PI*std::clamp(f,1e-6,.435));
        double bp=(z1+g*(x-z2))/(1+g*(g+damping));
        double lp=z2+g*bp;
        z1=2*bp-z1;z2=2*lp-z2;
        return {lp,bp,x-lp-damping*bp};
    }
};

// Quadrature pair of second-order allpass cascades, coefficients
// after Olli Niemitalo. The two paths differ by one sample.
struct Quadrature {
    double mem[2][8]{},last=0,phase=0;
    int slot=0;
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
        phase+=step;phase-=std::floor(phase);
        return i*std::cos(2*M_PI*phase)+side*q*std::sin(2*M_PI*phase);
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
    double rate=48000;
    SpectralFreeze spectral;
    std::vector<float> delay;
    void prepare(double sr){
        rate=sr;delay.resize(size_t(sr/12)+4);
        spectral.prepare();reset();
    }
    void reset(){z={};spectral.reset();}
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
        double f=std::min(.43,18*std::exp2(safeCut/12.7)/rate);
        double r=p.resonance/127.,a=p.shape/127.,b=p.detail/127.;
        x=FilterModel::Drive(x,p.drive);
        switch(p.mode){
        case K35:{
            // Cascaded low passes with a high-passed positive feedback path.
            double g=std::tan(M_PI*f);g/=1+g;
            double first=pole(x,g,z.a);
            double gain=1+6*b;
            double k=2.15*r;
            double u=(first+k*(1-g)*((1-g)*z.b-z.c))/(1-k*g*(1-g));
            double low=pole(std::tanh(gain*u)/gain,g,z.b);
            pole(low,g,z.c);
            return std::lerp(low,x-2*first+low,a);
        }
        case Wasp:{
            // Biased inverter-like saturation in a two-integrator loop.
            double bias=(b-.5)*1.6;
            auto inv=[&](double v){return std::tanh(2.4*v+bias)-std::tanh(bias);};
            double g=std::min(1.,2*std::sin(M_PI*f*.5));
            double hp=0;
            for(int j=0;j<2;j++){
                hp=inv(x-z.b-(1.25-1.42*r)*z.a)*.55;
                z.a=std::clamp(z.a+g*(hp-.08*z.a*z.a*z.a),-2.,2.);
                z.b=std::clamp(z.b+g*.55*inv(z.a),-2.,2.);
            }
            return std::lerp(z.b,hp,a);
        }
        case Steiner:{
            // LP, BP and HP injection points with a nonlinear diode return.
            double g=std::tan(M_PI*f),k=1.6-1.53*r;
            double d=1+5*b;
            double lp=std::max(0.,1-2*a),hp=std::max(0.,2*a-1);
            double bp=1-lp-hp;
            double drive=std::asinh(d*(x+.42*r*z.c))/d;
            double v=(z.a+g*(drive-z.b))/(1+g*(k+g));
            double low=z.b+g*v;
            z.a=2*v-z.a;z.b=2*low-z.b;
            double high=drive-low-k*v;
            z.c=std::tanh(lp*low+bp*v+hp*high);
            return z.c;
        }
        case Dispersive:{
            double v=read(1/f);
            double k=.02+.94*a;
            for(double& s:z.ap){
                double y=s-k*v;s=v+k*y;v=y;
            }
            z.a+=(1-.96*b)*(v-z.a);
            write(std::tanh(x+.992*r*z.a));
            return .5*(x+v);
        }
        case Modal:{
            double sum=0;
            for(int i=1;i<=8;i++){
                double partial=f*i*std::sqrt(1+.12*a*a*(i*i-1));
                if(partial>.435)break;
                double damp=.001+(1-r)*(.012+.27*(1-b))*(1+.12*i);
                auto y=z.bank[i-1].run(x,partial,damp);
                sum+=y.bp*(.05+std::sqrt(damp))/i;
            }
            return std::tanh(sum);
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
            double y=z.bank[0].run(x+.98*r*std::tanh(shifted),f,.85).lp;
            write(y);return y+.4*shifted;
        }
        case Freeze:
            return spectral.tick(x,f,r,b,patched?held:a>.75);
        case DynamicNotch:{
            double level=std::abs(x);
            double tau=level>z.env?.002:.01+.65*b*b;
            z.env+=(level-z.env)/(1+tau*rate);
            double center=f*std::exp2((a-.5)*8*std::min(1.,z.env));
            auto y=z.bank[0].run(x,center,1.8-1.77*r);
            return y.lp+y.hp;
        }
        case Chaos:{
            z.time+=(.4+250*b*b)/rate;
            if(z.time>=1){
                z.time-=1;z.wander=3.97*z.wander*(1-z.wander);
            }
            z.a+=(z.wander-z.a)*std::min(1.,(.4+250*b*b)*5/rate);
            auto y=z.bank[0].run(std::tanh(x+.6*r*z.b),f*std::exp2(5*a*(z.a-.5)),1.6-1.53*r);
            z.b=std::tanh(y.bp);
            return std::tanh(y.lp);
        }
        case Fractal:{
            // Three levels of a binary self-similar tree in log frequency.
            double sum=0,damp=.04+1.1*(1-r);
            for(int i=0;i<15;i++){
                int node=i+1;double oct=0,step=.3+1.7*a,weight=1;
                while(node>1){
                    oct+=(node&1?step:-step);step*=.38;weight*=.22+.48*b;node/=2;
                }
                double freq=f*std::exp2(oct);
                if(freq<.435)sum+=weight*z.bank[i].run(x,freq,damp).bp;
            }
            return std::tanh(sum*std::sqrt(damp));
        }
        case Sideband:{
            auto y=z.bank[0].run(x,f,1.5-1.45*r);
            return z.iq.shift(std::tanh(y.bp),f*b,2*a-1);
        }
        default:return x;
        }
    }
};
}
