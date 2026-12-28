#pragma once
#include "DSP.h"
#include "FixedGain.h"
#include "StageGain.h"

namespace tube {
// Pure control law: no audio detector, envelope history or signal dependence.
inline float cascadeLoss(float a,float b) noexcept {
    float x=std::clamp(40.f*std::log10(a)+72.f,0.f,152.f);
    float y=std::clamp(40.f*b,0.f,80.f);
    int i=std::min(151,int(x)),j=std::min(79,int(y));
    auto row=[&](int k){
        return mix(calibration[k][j],calibration[k][j+1],y-j);
    };
    return mix(row(i),row(i+1),x-i);
}
inline float stageLoss(const float (&table)[297],float drive) noexcept {
    float pos=std::clamp(40.f*std::log10(drive)+216.f,0.f,296.f);
    int i=std::min(295,int(pos));
    return mix(table[i],table[i+1],pos-i);
}
inline float fixedGain(Controls c,float in,float link) noexcept {
    const float a=c.a*in;
    const float p=c.pentodeWet,t=c.triodeWet;
    // Crossfade the relevant calibrations along the same ramps as the audio.
    float loss;
    if(p==1.f && t==1.f)loss=cascadeLoss(a,c.b);
    else{
        float off=linearLoss,on=linearLoss;
        if(p<1.f && t>0.f)off=blend(linearLoss,stageLoss(triodeLoss,c.b*in),t);
        if(p>0.f){
            if(t<1.f)on=stageLoss(pentodeLoss,a);
            if(t>0.f)on=blend(on,cascadeLoss(a,c.b),t);
        }
        loss=blend(off,on,p);
    }
    // Include the compensation already supplied by I/O Link.
    return std::clamp(loss/std::max(a*c.b*c.g*link,1.e-10f),.00398107f,15.848932f);
}

// If the contributing controls have settled at the beginning of a block,
// evaluate the same gain law just once. While any drive ramp is moving,
// keep the original sample-by-sample calculation.
struct AutoGainBlock {
    bool varying;
    float settled;
    AutoGainBlock(bool changing,bool active,Controls target,float in,float link) noexcept
        : varying(changing),settled(!changing && active?fixedGain(target,in,link):1.f) {}
    float get(Controls c,float in,float link) const noexcept {
        return varying?fixedGain(c,in,link):settled;
    }
};
}
