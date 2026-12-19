#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>

namespace cult {
// 50% overlap, sine analysis/synthesis windows. Frozen bins retain their
// instantaneous phase increment rather than looping a time-domain buffer.
// Uses a real-to-complex half-size (N/2 = 256) radix-2 FFT with scalar floats
// (avoiding std::complex __mulsc3 overhead under -fno-finite-math-only).
class SpectralFreeze {
    static constexpr int N=512, H=N/2, Q=H/2;
    struct Plan {
        float cosH[Q], sinH[Q];     // twiddles for H-point complex FFT
        float cosN[H], sinN[H];     // twiddles for real-FFT unpack/pack
        float window[N];
        int reverseH[H]{};
        Plan(){
            for(int i=0;i<N;i++)
                window[i]=std::sin(float(M_PI)*(i+.5f)/N);
            for(int i=0;i<H;i++){
                float a=float(-2*M_PI*i/N);
                cosN[i]=std::cos(a);
                sinN[i]=std::sin(a);
                int r=0;
                for(int bit=1;bit<H;bit*=2)r=2*r+!!(i&bit);
                reverseH[i]=r;
            }
            for(int i=0;i<Q;i++){
                float a=float(-2*M_PI*i/H);
                cosH[i]=std::cos(a);
                sinH[i]=std::sin(a);
            }
        }
    };
    static const Plan& plan(){static const Plan p;return p;}

    float re[H]{}, im[H]{};
    float specRe[H+1]{}, specIm[H+1]{};
    float prevRe[H+1]{}, prevIm[H+1]{};
    float frozenRe[H+1]{}, frozenIm[H+1]{};
    float rotRe[H+1]{}, rotIm[H+1]{};
    float frozenMag[H+1]{};
    float input[N]{}, overlap[H]{}, output[H]{};
    int initialPhase=0, pos=0, frames=0;
    bool latched=false;

    void fftH(bool inverse){
        const auto& p=plan();
        for(int i=0;i<H;i++){
            int r=p.reverseH[i];
            if(i<r){
                std::swap(re[i],re[r]);
                std::swap(im[i],im[r]);
            }
        }
        const float sign=inverse?-1.f:1.f;
        for(int len=2;len<=H;len*=2){
            const int half=len>>1;
            const int step=H/len;
            for(int j=0;j<H;j+=len){
                for(int k=0;k<half;k++){
                    const int idx=k*step;
                    const float wr=p.cosH[idx];
                    const float wi=sign*p.sinH[idx];
                    const int u=j+k, v=u+half;
                    const float br=re[v]*wr-im[v]*wi;
                    const float bi=re[v]*wi+im[v]*wr;
                    const float ar=re[u], ai=im[u];
                    re[u]=ar+br; im[u]=ai+bi;
                    re[v]=ar-br; im[v]=ai-bi;
                }
            }
        }
    }

    void rfftForward(const float* x){
        const auto& p=plan();
        for(int k=0;k<H;k++){
            re[k]=x[2*k];
            im[k]=x[2*k+1];
        }
        fftH(false);
        specRe[0]=re[0]+im[0];
        specIm[0]=0.f;
        specRe[H]=re[0]-im[0];
        specIm[H]=0.f;
        for(int k=1;k<Q;k++){
            const int mk=H-k;
            const float er=0.5f*(re[k]+re[mk]);
            const float ei=0.5f*(im[k]-im[mk]);
            const float or_=0.5f*(im[k]+im[mk]);
            const float oi=-0.5f*(re[k]-re[mk]);
            const float wr=p.cosN[k], wi=p.sinN[k];
            const float tr=or_*wr-oi*wi;
            const float ti=or_*wi+oi*wr;
            specRe[k]=er+tr;  specIm[k]=ei+ti;
            specRe[mk]=er-tr; specIm[mk]=-ei+ti;
        }
        specRe[Q]=re[Q];
        specIm[Q]=-im[Q];
    }

    void rfftInverse(float* y){
        const auto& p=plan();
        re[0]=0.5f*(specRe[0]+specRe[H]);
        im[0]=0.5f*(specRe[0]-specRe[H]);
        for(int k=1;k<Q;k++){
            const int mk=H-k;
            const float ar=specRe[k], ai=specIm[k];
            const float br=specRe[mk], bi=specIm[mk];
            const float er=0.5f*(ar+br);
            const float ei=0.5f*(ai-bi);
            const float dr=0.5f*(ar-br);
            const float di=0.5f*(ai+bi);
            // Multiply (dr + i*di) by i * conj(W_N^k) = (sinN[k] + i*cosN[k]) -> Wait:
            // W_N^k = cosN[k] + i*sinN[k], conj = cosN[k] - i*sinN[k],
            // -i * conj(W_N^k) = (-sinN[k]) - i*cosN[k], so +i*... let's use exact inverse of rfftForward:
            // Forward had: X[k] = E[k] + W*O[k], X*[H-k] = E[k] - W*O[k]
            // => E[k] = 0.5*(X[k] + X*[H-k]) = (er, ei)
            // => W*O[k] = 0.5*(X[k] - X*[H-k]) = (dr, di)
            // => O[k] = conj(W) * (dr, di) = (dr*wr + di*wi, di*wr - dr*wi)
            // => Z[k] = E[k] + i*O[k] = (er - oIm, ei + oRe)
            // => Z[H-k] = E*[k] + i*O*[k] = (er + oIm, -ei + oRe)
            const float wr=p.cosN[k], wi=p.sinN[k];
            const float oRe=dr*wr+di*wi;
            const float oIm=di*wr-dr*wi;
            re[k]=er-oIm;  im[k]=ei+oRe;
            re[mk]=er+oIm; im[mk]=-ei+oRe;
        }
        re[Q]=specRe[Q];
        im[Q]=-specIm[Q];
        fftH(true);
        const float scale=1.f/H;
        for(int k=0;k<H;k++){
            y[2*k]=re[k]*scale;
            y[2*k+1]=im[k]*scale;
        }
    }

public:
    void setPhase(int phase){
        initialPhase=((phase%H)+H)%H;
        pos=initialPhase;
    }
    void prepare(){(void)plan();reset();}
    void reset(){
        pos=initialPhase;
        frames=0;
        latched=false;
        std::memset(input,0,sizeof(input));
        std::memset(overlap,0,sizeof(overlap));
        std::memset(output,0,sizeof(output));
    }
    double tick(double x,double f,double res,double tilt,bool hold){
        if(!hold)latched=false;
        float y=frames?output[pos]:0.f;
        input[H+pos]=float(x);
        if(++pos<H)return y;
        pos=0;
        const auto& p=plan();
        float windowed[N];
        float peak=0.f;
        for(int i=0;i<N;i++){
            float v=(!frames&&i<H)?0.f:input[i];
            windowed[i]=v*p.window[i];
            peak=std::max(peak,std::abs(v));
        }
        rfftForward(windowed);
        bool capture=hold&&!latched&&frames&&peak>1e-6f;
        const float nf=float(N*f);
        const float invNf=1.f/std::max(1.f,nf);
        const float resFactor=float(1+res*res*200);
        const float tiltScale=float((tilt-.5)*1.8);
        const bool normFrame=(frames&63)==0;
        for(int i=0;i<=H;i++){
            const float lr=specRe[i], li=specIm[i];
            if(capture){
                const float dr=lr*prevRe[i]+li*prevIm[i];
                const float di=li*prevRe[i]-lr*prevIm[i];
                const float a=std::sqrt(dr*dr+di*di);
                if(a>1e-9f){
                    rotRe[i]=dr/a;
                    rotIm[i]=di/a;
                }else{
                    rotRe[i]=(i&1)?-1.f:1.f;
                    rotIm[i]=0.f;
                }
                frozenRe[i]=lr;
                frozenIm[i]=li;
                frozenMag[i]=std::sqrt(lr*lr+li*li);
            }else if(latched){
                float nr=frozenRe[i]*rotRe[i]-frozenIm[i]*rotIm[i];
                float ni=frozenRe[i]*rotIm[i]+frozenIm[i]*rotRe[i];
                if(normFrame&&frozenMag[i]>0.f){
                    float mag=std::sqrt(nr*nr+ni*ni);
                    if(mag>1e-9f){
                        float s=frozenMag[i]/mag;
                        nr*=s; ni*=s;
                    }
                }
                frozenRe[i]=nr;
                frozenIm[i]=ni;
                specRe[i]=nr;
                specIm[i]=ni;
            }
            prevRe[i]=lr;
            prevIm[i]=li;
            const float offset=(i-nf)*invNf;
            const float gain=1.f/std::sqrt(1.f+offset*offset*resFactor);
            const float g=gain*(1.f+tiltScale*std::clamp(offset,-1.f,1.f));
            specRe[i]*=g;
            specIm[i]*=g;
        }
        latched|=capture;
        rfftInverse(windowed);
        for(int i=0;i<H;i++){
            output[i]=(frames?overlap[i]:0.f)+windowed[i]*p.window[i];
            overlap[i]=windowed[H+i]*p.window[H+i];
            input[i]=input[H+i];
        }
        frames=frames%1024+1;
        return y;
    }
};
}
