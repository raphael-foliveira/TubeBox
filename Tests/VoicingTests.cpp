#include "../Source/DSP.h"
#include <complex>
#include <iostream>

// Compare an unfiltered monitoring prototype with the two shipped 1x paths.
// A unit impulse at index 80 selects the current sample from History<81>.
int main(){
    float direct[81]{};
    direct[80]=1;
    constexpr double tau=6.283185307179586;
    std::cout<<"rate,drive,mode,tone_Hz,fold_dBc,20k_rel_1k_dB\n";
    for(auto sr:tbdata::rates)for(float drive:{35.f,50.f,75.f}){
        double reference=0;
        for(int mode=0;mode<3;++mode){
            tube::Channel path;
            path.prepare(sr,mode==0?0:-1);
            if(mode==1)path.engine[0].up=&direct;
            const auto* taps=path.engine[0].up[0];
            auto magnitude=[&](double hz){
                std::complex<double> sum{};
                for(int i=0;i<81;++i)sum+=std::polar(1.,tau*i*hz/sr)*double(taps[i]);
                return std::abs(sum);
            };
            double response=20*std::log10(magnitude(20000)/magnitude(1000));
            if(mode==0)reference=response;
            if(mode==2 && std::abs(response-reference)>.001)return 1;
            const int n=int(sr)/5;
            const int f=std::min(16975,5*int(.365*sr/5));
            const int alias=std::abs(int(sr)-(int(sr/(2*f))+1)*f);
            const auto ctl=tube::parameters(drive,drive);
            std::complex<double> fundamental{},fold{};
            for(int i=0;i<3*n;++i){
                double phase=tau*i/sr;
                double v=path.process<false>(float(.5*std::sin(phase*f)),ctl);
                if(i>=2*n){
                    fundamental+=v*std::polar(1.,phase*f);
                    fold+=v*std::polar(1.,phase*alias);
                }
            }
            double ratio=20*std::log10(std::abs(fold/fundamental));
            if(!std::isfinite(ratio))return 2;
            std::cout<<sr<<","<<drive<<","<<(mode==0?"1x":mode==1?"direct":"Zero")
                     <<","<<f<<","<<ratio<<","<<response<<"\n";
        }
    }
}
