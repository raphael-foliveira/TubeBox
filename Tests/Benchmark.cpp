#include "../Source/TubeBox.cpp"
#include <chrono>
#include <random>
#include <iostream>
using namespace juce;

int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI init;
    constexpr int n=256, instances=8;
    std::mt19937 rng(491);
    std::uniform_real_distribution<float> noise(-.35f,.35f);
    AudioBuffer<float> src(2,n),buf(2,n);
    for(int k=0;k<2;++k)for(int i=0;i<n;++i)src.setSample(k,i,noise(rng));
    MidiBuffer midi;
    const bool bypass=argc>2 && std::string(argv[2])=="bypass";
    for(int mode=0;mode<4;++mode)for(int open=0;open<2;++open)for(int neutral=0;neutral<2;++neutral){
        std::vector<std::unique_ptr<TubeBox>> boxes;
        std::vector<std::unique_ptr<AudioProcessorEditor>> editors;
        for(int j=0;j<instances;++j){
            auto& p=*boxes.emplace_back(std::make_unique<TubeBox>());
            auto set=[&](const char* key,float v){
                if(auto* a=p.params.getParameter(key))a->setValueNotifyingHost(v);
            };
            set("oversampling",.5f*std::min(mode,2));set("autogain",1);
            set("bypass",bypass);set("zero",mode==3);set("hflift",!neutral);
            p.setPlayConfigDetails(2,2,48000,n);p.prepareToPlay(48000,n);
            if(open)editors.emplace_back(p.createEditorIfNeeded());
        }
        if((mode==3&&!boxes[0]->params.getParameter("zero"))||(neutral&&!boxes[0]->params.getParameter("hflift")))continue;
        auto render=[&](int count){
            auto start=std::chrono::steady_clock::now();
            for(int i=0;i<count;++i)for(auto& p:boxes){
                buf.makeCopyOf(src,true);
                p->processBlock(buf,midi);
            }
            return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/(count*n*instances);
        };
        render(32);
        std::cout<<mode<<","<<open<<","<<neutral;
        for(int run=0;run<(argc>1?std::atoi(argv[1]):5);++run)std::cout<<","<<render(96);
        std::cout<<std::endl;
        for(size_t i=0;i<editors.size();++i)boxes[i]->editorBeingDeleted(editors[i].get());
    }
}
