#pragma once
#include <complex>

// Match Display::updateCurve and Display::transform without linking the Rack host.
inline void response(std::ostream& out, cult::Channel& probe, cult::Setting s) {
    constexpr int n=4096, width=410;
    constexpr double rate=48000;
    using Complex=std::complex<double>;
    std::vector<Complex> bins(n);
    probe.reset();
    // Isolate the external impulse from the internal pluck and freeze triggers.
    s.patched=false;
    s.held=true;
    int wait=0;
    if(IsGateFilter(s.p.mode)||s.p.mode==kVowelXY)wait=int(rate*.012);
    if(s.p.mode==kSampleHold)wait=int(ceil(rate/(36*exp2(s.cutoff/12.7))))-1;
    for(int i=0;i<wait;i++)probe.tick(0,s);
    for(int i=0;i<n;i++)bins[i]=probe.tick(i==0?.1:0,s);

    // In-place radix-2 FFT, unscaled forward transform.
    for(int i=1,j=0;i<n;i++){
        int bit=n/2;
        for(;j&bit;bit>>=1)j^=bit;
        j^=bit;
        if(i<j)std::swap(bins[i],bins[j]);
    }
    for(int half=1;half<n;half*=2){
        auto step=std::polar(1.,-std::acos(-1.)/half);
        for(int i=0;i<n;i+=2*half){
            Complex w=1.;
            for(int j=i;j<i+half;j++,w*=step){
                auto t=bins[j+half]*w;
                bins[j+half]=bins[j]-t;
                bins[j]+=t;
            }
        }
    }
    double bin=20*n/rate;
    for(int x=0;x<=width;x++){
        double next=20*n/rate*std::pow(1000.,double(x+1)/width);
        int k=int(bin);
        double amp=std::lerp(std::abs(bins[k]),std::abs(bins[k+1]),bin-k);
        for(int j=k+1;j<next;j++)amp=std::max(amp,std::abs(bins[j]));
        double db=20*std::log10(std::max(1e-6,10*amp));
        out<<std::lround(100*std::clamp(db,-48.,12.))<<(x==width?'\n':' ');
        bin=next;
    }
}
