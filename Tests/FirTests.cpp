#include "../Source/DSP.h"
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <stdexcept>

static bool sameBits(float a,float b) noexcept {
    return std::memcmp(&a,&b,sizeof(float))==0;
}

template<int N> void check(const float (&taps)[N],std::mt19937& rng) {
    std::uniform_real_distribution<float> signal(-4.f,4.f);
    alignas(16) float input[N+3]{};
    for(int trial=0;trial<512;++trial){
        for(auto& x:input)x=signal(rng);
        if(trial==0)for(auto& x:input)x=0.f;
        // A history ring can expose all four offsets relative to a 16-byte
        // boundary. Coefficients likewise need not be aligned.
        for(int offset=0;offset<4;++offset){
            const auto expected=tube::dotScalar<N>(input+offset,taps);
            const auto actual=tube::dot<N>(input+offset,taps);
            if(!sameBits(expected,actual))
                throw std::runtime_error("Selected FIR differs from scalar");
#if TUBEBOX_HAS_SSE2_FIR
            if(!sameBits(expected,tube::dotSse2<N>(input+offset,taps)))
                throw std::runtime_error("SSE2 FIR differs from scalar");
#endif
        }
    }
}

int main(){
    try{
        std::mt19937 rng(1847);
        for(int rate=0;rate<6;++rate){
            check(tbdata::up1[rate][0],rng);
            for(const auto& taps:tbdata::up2[rate])check(taps,rng);
            for(const auto& taps:tbdata::up4[rate])check(taps,rng);
            check(tube::minimumPhase[rate],rng);
        }
        check(tbdata::down2,rng);
        check(tbdata::down4,rng);
        std::cout<<"All FIR coefficient banks and history alignments match scalar bit for bit\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL "<<e.what()<<'\n';
        return 1;
    }
}
