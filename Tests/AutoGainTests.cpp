#include "../Source/AutoGain.h"
#include <iostream>
#include <random>
#include <stdexcept>

int main(){
    auto check=[](bool ok,const char* message){
        if(!ok)throw std::runtime_error(message);
    };
    try{
        std::mt19937 rng(1729);
        std::uniform_real_distribution<float> knob(0.f,100.f),db(-24.f,24.f),fade(0.f,1.f);
        for(int i=0;i<4096;++i){
            const auto c=tube::parameters(knob(rng),knob(rng));
            const float in=std::pow(10.f,db(rng)/20.f);
            const float link=(i%2)?1.f:1.f/in;
            const tube::AutoGainBlock settled(false,true,c,in,link);
            // Automation may move the Auto Gain fade while the drive
            // controls remain settled. Only the correction is cached.
            for(int n=0;n<16;++n){
                const float amount=fade(rng);
                check(tube::mix(1.f,settled.get(c,in,link),amount)
                      ==tube::mix(1.f,tube::fixedGain(c,in,link),amount),
                      "settled gain changed");
            }
            const tube::AutoGainBlock changing(true,true,c,in,link);
            for(int n=0;n<16;++n){
                const auto moving=tube::parameters(knob(rng),knob(rng));
                const float movingIn=std::pow(10.f,db(rng)/20.f);
                const float movingLink=(n%2)?1.f:1.f/movingIn;
                check(changing.get(moving,movingIn,movingLink)
                      ==tube::fixedGain(moving,movingIn,movingLink),
                      "per-sample gain changed during ramp");
            }
            const tube::AutoGainBlock disabled(false,false,c,in,link);
            check(disabled.get(c,in,link)==1.f,"disabled gain");
        }
        std::cout<<"Settled and varying Auto Gain agree exactly with the sample-wise law\n";
        return 0;
    } catch(const std::exception& e){
        std::cerr<<"FAIL "<<e.what()<<'\n';
        return 1;
    }
}
