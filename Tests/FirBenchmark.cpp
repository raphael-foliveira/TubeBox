#include "../Source/DSP.h"
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <vector>

// Standalone core-DSP comparison; intentionally excludes the JUCE wrapper,
// editor, auto gain and host. Build once normally and once with
// TUBEBOX_FORCE_SCALAR_FIR. Output digests are computed outside the timer.
int main(int argc,char** argv){
    const bool verify=argc>1 && std::string(argv[1])=="--verify";
    constexpr int frames=48000;
    std::vector<float> signal[2],output[2];
    std::mt19937 rng(22);
    std::uniform_real_distribution<float> d(-.35f,.35f);
    for(int ch=0;ch<2;++ch){
        signal[ch].resize(frames);output[ch].resize(frames);
        for(auto& x:signal[ch])x=d(rng);
    }
    for(float sr:tbdata::rates){
        if(!verify && sr!=48000.f)continue;
        for(int mode:{-1,0,1,2}){
            tube::Channel path[2];
            for(auto& p:path)p.prepare(sr,mode);
            const auto c=tube::parameters(50.f,50.f);
            auto render=[&](){
                const auto start=std::chrono::steady_clock::now();
                for(int i=0;i<frames;++i)
                    for(int ch=0;ch<2;++ch)
                        output[ch][i]=path[ch].process<false>(signal[ch][i],c);
                return std::chrono::duration<double,std::nano>(
                    std::chrono::steady_clock::now()-start).count()/frames;
            };
            render();
            std::cout<<sr<<","<<mode;
            for(int trial=0;trial<(verify?1:7);++trial){
                const auto timing=render();
                if(!verify)std::cout<<","<<timing;
            }
            std::uint64_t digest=14695981039346656037ull;
            for(const auto& ch:output)for(auto x:ch){
                if(!std::isfinite(x)){std::cerr<<"Nonfinite output\n";return 1;}
                std::uint32_t bits;
                static_assert(sizeof(bits)==sizeof(x));
                std::memcpy(&bits,&x,sizeof(bits));
                digest=(digest^bits)*1099511628211ull;
            }
            std::cout<<","<<std::hex<<digest<<std::dec<<"\n";
        }
    }
}
