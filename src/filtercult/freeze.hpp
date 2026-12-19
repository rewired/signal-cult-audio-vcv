#pragma once
#include <complex>
#include <array>
#include <cmath>

namespace cult {
// 50% overlap, sine analysis/synthesis windows. Frozen bins retain their
// instantaneous phase increment rather than looping a time-domain buffer.
class SpectralFreeze {
    static constexpr int N=512,H=N/2;
    using C=std::complex<float>;
    struct Plan {
        C twiddle[H];
        float window[N];
        int reverse[N]{};
        Plan(){
            for(int i=0;i<N;i++){
                if(i<H)twiddle[i]=std::polar(1.f,float(-2*M_PI*i/N));
                window[i]=std::sin(M_PI*(i+.5)/N);
                for(int bit=1;bit<N;bit*=2)reverse[i]=2*reverse[i]+!!(i&bit);
            }
        }
    };
    static const Plan& plan(){static const Plan p;return p;}
    C frame[N],prev[H+1],frozen[H+1],rotation[H+1];
    float frozenMag[H+1]{};
    float input[N],overlap[H],output[H];
    int pos=0,frames=0;
    bool latched=false;
    void fft(bool inverse){
        const auto& p=plan();
        for(int i=0;i<N;i++)if(i<p.reverse[i])std::swap(frame[i],frame[p.reverse[i]]);
        for(int n=2;n<=N;n*=2)
            for(int j=0;j<N;j+=n)
                for(int k=0;k<n/2;k++){
                    C w=p.twiddle[k*N/n];
                    C a=frame[j+k],b=frame[j+k+n/2]*(inverse?std::conj(w):w);
                    frame[j+k]=a+b;frame[j+k+n/2]=a-b;
                }
    }
public:
    void prepare(){(void)plan();reset();}
    void reset(){pos=frames=0;latched=false;}
    double tick(double x,double f,double res,double tilt,bool hold){
        if(!hold)latched=false;
        float y=frames?output[pos]:0;
        input[H+pos]=x;
        if(++pos<H)return y;
        pos=0;
        float peak=0;
        for(int i=0;i<N;i++){
            float v=(!frames&&i<H)?0:input[i];
            frame[i]=v*plan().window[i];
            peak=std::max(peak,std::abs(v));
        }
        fft(false);
        bool capture=hold&&!latched&&frames&&peak>1e-6f;
        for(int i=0;i<=H;i++){
            C live=frame[i];
            if(capture){
                C delta=live*std::conj(prev[i]);
                float a=std::abs(delta);
                rotation[i]=a>1e-9f?delta/a:C(i%2?-1.f:1.f,0);
                frozen[i]=live;
                frozenMag[i]=std::abs(live);
            }else if(latched){
                // Normalize the frozen bin magnitude periodically to avoid long-term gain drift.
                C next=frozen[i]*rotation[i];
                if((frames&63)==0){
                    float mag=std::abs(next);
                    if(mag>1e-9f&&frozenMag[i]>0.f)next*=frozenMag[i]/mag;
                }
                frozen[i]=next;
                frame[i]=next;
            }
            prev[i]=live;
            double offset=(i-N*f)/std::max(1.,N*f);
            double gain=1/std::sqrt(1+offset*offset*(1+res*res*200));
            frame[i]*=float(gain*(1+(tilt-.5)*1.8*std::clamp(offset,-1.,1.)));
            if(i&&i<H)frame[N-i]=std::conj(frame[i]);
        }
        latched|=capture;
        fft(true);
        for(int i=0;i<H;i++){
            output[i]=(frames?overlap[i]:0)+frame[i].real()*plan().window[i]/N;
            overlap[i]=frame[H+i].real()*plan().window[H+i]/N;
            input[i]=input[H+i];
        }
        frames=frames%1024+1;
        return y;
    }
};
}
