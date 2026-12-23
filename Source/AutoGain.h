#pragma once
#include "DSP.h"
#include "FixedGain.h"

namespace tube {
// Pure control law: no audio detector, envelope history or signal dependence.
inline float fixedGain(Controls c,float in,float link) noexcept {
    const float a=c.a*in;
    float x=std::clamp(40.f*std::log10(a)+72.f,0.f,152.f);
    float y=std::clamp(40.f*c.b,0.f,80.f);
    int i=std::min(151,int(x)),j=std::min(79,int(y));
    auto row=[&](int k){
        return mix(calibration[k][j],calibration[k][j+1],y-j);
    };
    float loss=mix(row(i),row(i+1),x-i);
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
