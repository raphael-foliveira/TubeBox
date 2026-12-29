#pragma once
#include "Data.h"
#include "Voicing.h"
#include <cmath>
#include <algorithm>
#include <array>

// SSE2 is part of the x86-64 baseline, and only use it on other
// architectures when the compiler explicitly targets it.
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
 #include <emmintrin.h>
 #define TUBEBOX_HAS_SSE2_FIR 1
#else
 #define TUBEBOX_HAS_SSE2_FIR 0
#endif

namespace tube {
using namespace tbdata;
constexpr int delay=80;
inline float mix(float x,float y,float t) noexcept {return x+(y-x)*t;}
// Exact endpoints preserve the existing two-stage render and eliminate all
// dependence on a parked knob. Only transitions need the interpolation.
inline float blend(float off,float on,float amount) noexcept {
    return amount==1.f?on:amount==0.f?off:mix(off,on,amount);
}
struct Controls {
    float a,b,g;
    float pentodeWet=1.f,triodeWet=1.f;
};
inline Controls route(Controls both,float pGain,float tGain,float pWet,float tWet) noexcept {
    if(pWet==1.f && tWet==1.f)return both;
    const float g=blend(blend(1.f,tGain,tWet),blend(pGain,both.g,tWet),pWet);
    return {blend(1.f,both.a,pWet),blend(1.f,both.b,tWet),g,pWet,tWet};
}
inline Controls parameters(float p,float t) {
    p=std::clamp(p,0.f,100.f); t=std::clamp(t,0.f,100.f);
    int i=std::min(99,int(p)), j=std::min(99,int(t));
    const float u=p-i,v=t-j;
    auto g=[&](int k){return mix(gains[k][j],gains[k][j+1],v);};
    const float a=mix(pentode[i],pentode[i+1],u),b=mix(triode[j],triode[j+1],v);
    return {a,b,mix(g(i),g(i+1),u)/(a*b)};
}
inline float stageOne(float x) noexcept {
    if(std::abs(x)>1.75f){
        double pos=std::clamp(24000.+1000.*x,0.,48000.);
        int i=std::min(47999,int(pos));
        return mix(extended[i],extended[i+1],float(pos-i));
    }
    return x*(1+x*(.05094756f+x*(-.01561894f+x*(.00102832f-.000034114f*x))));
}
inline float stageTwo(float x) noexcept {
    const double position=std::clamp(6500.+1000.*x,0.,13000.);
    const int i=std::min(12999,int(position));
    // Interpolation relative to the nearest knot avoids a bias near zero.
    return mix(curve[i],curve[i+1],float(position-i));
}
struct HP {
    double memory=0,alpha=0;
    void set(double sr,double hz) {
        double z=std::tan(3.141592653589793*hz/sr);
        alpha=z/(1+z);
    }
    float run(float x) noexcept {
        const double a=x-memory;
        const double b=alpha*a;
        memory+=2*b;
        return float(a-b);
    }
};
template<int N> struct History {
    float data[2*N]{};
    int pos=0;
    const float* put(float x) noexcept {
        data[pos]=data[pos+N]=x;
        if(++pos==N)pos=0;
        return data+pos;
    }
};
template<int N> inline float dotScalar(const float* a,const float* b) noexcept {
    static_assert(N % 4 == 1, "FIR dot expects groups of four plus the final tap");
    float s0=0,s1=0,s2=0,s3=0;
    for(int i=0;i<N-1;i+=4){
        s0+=a[i]*b[i];s1+=a[i+1]*b[i+1];
        s2+=a[i+2]*b[i+2];s3+=a[i+3]*b[i+3];
    }
    return (s0+s1)+(s2+s3)+a[N-1]*b[N-1];
}
#if TUBEBOX_HAS_SSE2_FIR
template<int N> inline float dotSse2(const float* a,const float* b) noexcept {
    static_assert(N % 4 == 1, "FIR dot expects groups of four plus the final tap");
    // Keep exactly the scalar lane accumulation and reduction order. The
    // circular history and coefficient rows may start at any float alignment.
    __m128 sum=_mm_setzero_ps();
    for(int i=0;i<N-1;i+=4)
        sum=_mm_add_ps(sum,_mm_mul_ps(_mm_loadu_ps(a+i),_mm_loadu_ps(b+i)));
    alignas(16) float lane[4];
    _mm_store_ps(lane,sum);
    return (lane[0]+lane[1])+(lane[2]+lane[3])+a[N-1]*b[N-1];
}
#endif
template<int N> inline float dot(const float* a,const float* b) noexcept {
#if TUBEBOX_HAS_SSE2_FIR && !defined(TUBEBOX_FORCE_SCALAR_FIR)
    return dotSse2<N>(a,b);
#else
    return dotScalar<N>(a,b);
#endif
}
// Parallel first-order shelves. The inverse pair pre-emphasises the input
// so the product remains flat for infinitesimal signals.
struct ColourFilter {
    float state[5]{}, step[5]{}, weight[5]{}, direct=1, reciprocal=1;
    void set(double sr,int index){
        direct=1;
        for(int k=0;k<5;k++){
            double z=3.141592653589793*frequencies[k]/sr;
            step[k]=float(2*z/(1+z));
            weight[k]=float(filterWeights[index][k]/(1+z));
            direct+=weight[k];
        }
        reciprocal=1/direct;
    }
    template<bool inverse> float tick(float x) noexcept {
        float offset=0;
        for(int k=0;k<5;k++)offset+=weight[k]*state[k];
        float in=inverse?(x+offset)*reciprocal:x;
        for(int k=0;k<5;k++)state[k]+=(in-state[k])*step[k];
        return inverse?in:in*direct-offset;
    }
};
// Meter-only taps, taken at the same phase of each host sample. The
// comparison path uses the same drive and interstage filters with unity
// waveshapers. No meter data is ever fed back into audio or gain control.
struct TubeReadings {
    float pentodeIn=0, pentodeOut=0, triodeIn=0, triodeOut=0, linearOut=0;
};
struct Window {
    struct Power {
        double sum=0,square=0;
        void add(double x) noexcept {sum+=x;square+=x*x;}
        double ac(int n)const noexcept {return std::max(0.,square-sum*sum/n);}
    };
    struct Pair {
        Power reference,error;
        void add(float x,float y) noexcept {reference.add(x);error.add(y-x);}
    };
    Pair readings[2][3];
    double signalPower=0;
    int frames=0;
    void add(int ch,float in,const TubeReadings& s) noexcept {
        signalPower+=double(in)*in;
        readings[ch][0].add(s.pentodeIn,s.pentodeOut);
        readings[ch][1].add(s.triodeIn,s.triodeOut);
        readings[ch][2].add(s.linearOut,s.triodeOut);
    }
    float relative(int k)const noexcept {
        if(frames==0||signalPower<frames*1.e-9)return 0;
        double numerator=0,denominator=0;
        for(auto& channel:readings){
            numerator+=channel[k].error.ac(frames);
            denominator+=channel[k].reference.ac(frames);
        }
        if(denominator<frames*1.e-15)return 0;
        return float(std::sqrt(numerator/denominator));
    }
};
struct Engine {
    TubeReadings reading;
    ColourFilter linearBetween;
    HP linearMid;
    ColourFilter pre1,pre2,between,after;
    bool live=false;
    int factor=4;
    HP mid;
    History<321> down;
    const float (*up)[81]=nullptr; const float *lp=nullptr;
    void setup(double sr,int os) {
        live=os<0;
        factor=live?1:1<<os;
        int s=0;
        for(int j=1;j<6;j++) if(std::abs(sr-rates[j])<std::abs(sr-rates[s]))s=j;
        mid.set(sr*factor,1.76867);
        linearMid.set(sr*factor,1.76867);linearBetween.set(sr*factor,0);
        pre1.set(sr*factor,0);pre2.set(sr*factor,1);
        between.set(sr*factor,0);after.set(sr*factor,1);
        up=live?&minimumPhase[s]:os==2?up4[s]:os==1?up2[s]:up1[s];
        lp=os==2?down4:os==1?down2:down1;
    }
    // The muted path needs the low-frequency component for the 0.775 Hz
    // post high-pass. A centred triangular average has the same DC gain
    // and delay and zeros at each image of DC. Keep filling the actual
    // decimator history so the first audible frame uses every original tap.
    template<int F> static float trackDC(const float* history) noexcept {
        const auto* p=history+320-40*F;
        if constexpr(F==2)return .25f*(p[-1]+2.f*p[0]+p[1]);
        else return .0625f*((p[-3]+p[3])+2.f*(p[-2]+p[2])+3.f*(p[-1]+p[1])+4.f*p[0]);
    }
    template<int F,bool metering,bool dryOnly> float tick(const float* input,const Controls& c) noexcept {
        float out=0;
        for(int ph=0;ph<F;ph++) {
            float a=dot<81>(input,up[ph]);
            a=pre1.tick<true>(pre2.tick<true>(a));
            const float x1=a*c.a;
            const float y1=c.pentodeWet==0.f?x1:blend(x1,stageOne(x1),c.pentodeWet);
            const float x2=between.tick<false>(mid.run(y1))*c.b;
            const float y2=c.triodeWet==0.f?x2:blend(x2,stageTwo(x2),c.triodeWet);
            float y=after.tick<false>(y2);
            if constexpr(metering){
                const float linear=linearBetween.tick<false>(linearMid.run(x1))*c.b;
                if(!ph)reading={x1,y1,x2,y2,linear};
            }
            if constexpr(F==1)out=live?y:down.put(y)[280];
            else {
                auto ptr=down.put(y);
                if(!ph){
                    if constexpr(dryOnly)out=trackDC<F>(ptr);
                    else out=dot<F*80+1>(ptr+320-F*80,lp);
                }
            }
        }
        return out;
    }
    void resetMeter() noexcept {
        linearMid.memory=0;
        for(auto& v:linearBetween.state)v=0;
        reading={};
    }
    template<bool metering,bool dryOnly=false> float run(const float* x,const Controls& c) noexcept {
        return factor==4?tick<4,metering,dryOnly>(x,c):factor==2?tick<2,metering,dryOnly>(x,c):tick<1,metering,dryOnly>(x,c);
    }
};
// Post-shaper, cut-only correction. No change to the drive spectrum,
// nonlinear stages, meter taps or the anti-alias filters.
struct Presence {
    const float (*bank)[5]=nullptr;
    double z[3][2]{};
    void reset() noexcept {for(auto& section:z)section[0]=section[1]=0;}
    void set(double sr) noexcept {
        int s=0;
        for(int j=1;j<6;++j)if(std::abs(sr-rates[j])<std::abs(sr-rates[s]))s=j;
        bank=neutralEQ[s];
    }
    float process(float original,float amount) noexcept {
        double x=original;
        for(int k=0;k<3;++k){
            auto b=bank[k];
            double y=b[0]*x+z[k][0];
            z[k][0]=b[1]*x-b[3]*y+z[k][1];
            z[k][1]=b[2]*x-b[4]*y;
            x=y;
        }
        return mix(original,float(x),amount);
    }
};
struct Channel {
    Presence eq;
    HP pre,extra,post;
    History<81> in,dry;
    Engine engine[2]; int current=0,remaining=0;
    double rate=48000;
    void prepare(double sr,int os) {
        *this=Channel{}; rate=sr;eq.set(sr);
        pre.set(sr,.77487); extra.set(sr,.35573); post.set(sr,.77487);
        engine[0].setup(sr,os);
    }
    void setMode(int os) {
        if(remaining)return;
        auto& old=engine[current];
        if(os<0?old.live:!old.live && old.factor==(1<<os))return;
        auto& next=engine[1-current];
        next=Engine{};
        next.setup(rate,os);
        next.mid.memory=engine[current].mid.memory;
        next.linearMid.memory=engine[current].linearMid.memory;
        remaining=336;
    }
    // Crossfade the dry tap in sync with the two wet paths on mode changes.
    float drySample(float x) noexcept {
        const float delayed=dry.put(x)[0];
        float a=engine[current].live?x:delayed;
        if(!remaining || engine[current].live==engine[1-current].live)return a;
        return mix(a,engine[1-current].live?x:delayed,std::max(0.f,1.f-remaining/256.f));
    }
    template<bool metering,bool dryOnly=false> float process(float x,const Controls& c) noexcept {
        auto buf=in.put(pre.run(extra.run(x)));
        float shaped=engine[current].run<metering,dryOnly>(buf,c);
        if(remaining) {
            float second=engine[1-current].run<metering,dryOnly>(buf,c);
            shaped=mix(shaped,second,std::max(0.f,1.f-remaining/256.f));
            if(!--remaining)current=1-current;
        }
        return post.run(shaped)*c.g;
    }
};
}
