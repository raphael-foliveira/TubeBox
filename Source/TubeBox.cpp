#include <juce_audio_processors/juce_audio_processors.h>
#include "AutoGain.h"
using namespace juce;
using Tree=AudioProcessorValueTreeState;
class TubeBox final: public AudioProcessor, private Tree::Listener {
public:
    static Tree::ParameterLayout layout() {
        Tree::ParameterLayout l;
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{"pentode",1},"Pentode",NormalisableRange<float>(0,100,.01f),50.f),
            std::make_unique<AudioParameterFloat>(ParameterID{"triode",1},"Triode",NormalisableRange<float>(0,100,.01f),50.f),
            std::make_unique<AudioParameterFloat>(ParameterID{"output",1},"Output",NormalisableRange<float>(-24,24,.01f),0.f,AudioParameterFloatAttributes().withLabel("dB")),
            std::make_unique<AudioParameterChoice>(ParameterID{"oversampling",1},"Oversampling",StringArray{"1x","2x","4x"},2),
            std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false),
            std::make_unique<AudioParameterFloat>(ParameterID{"input",1},"Input",NormalisableRange<float>(-24,24,.01f),0.f,AudioParameterFloatAttributes().withLabel("dB")),
            std::make_unique<AudioParameterBool>(ParameterID{"balance",1},"Balance link",false),
            std::make_unique<AudioParameterBool>(ParameterID{"autogain",1},"Auto gain",false),
            std::make_unique<AudioParameterBool>(ParameterID{"zero",1},"Zero latency",false,
                AudioParameterBoolAttributes().withAutomatable(false)),
            std::make_unique<AudioParameterBool>(ParameterID{"hflift",1},"HF Lift",true),
            std::make_unique<AudioParameterBool>(ParameterID{"pentodeOn",1},"Pentode enabled",true),
            std::make_unique<AudioParameterBool>(ParameterID{"triodeOn",1},"Triode enabled",true));
        return l;
    }
    Tree params{*this,nullptr,"TubeBox",layout()};
    std::atomic<float>* p=params.getRawParameterValue("pentode"), *t=params.getRawParameterValue("triode"),
        *trim=params.getRawParameterValue("output"), *os=params.getRawParameterValue("oversampling"), *bp=params.getRawParameterValue("bypass");
    // Only the editor consumes meters. Each new editor advances the epoch
    // even if it was closed and reopened between successive audio blocks.
    std::atomic<unsigned> meterEpoch{0};
    unsigned activeEpoch=0;
    int warming=0;
    std::atomic<float> peaks[2]{{0.f},{0.f}};
    tube::Channel channels[2];
    std::atomic<float> saturation[3]{{0.f},{0.f},{0.f}};
    std::atomic<unsigned> meterFrame{0};
    tube::Window measured;
    int windowFrames=1920;
    void clearSaturation() noexcept {
        measured={};
        for(auto& v:saturation)v.store(0.f,std::memory_order_relaxed);
        meterFrame.fetch_add(1,std::memory_order_release);
    }
    std::atomic<float>* input=params.getRawParameterValue("input"),
        *automatic=params.getRawParameterValue("autogain");
    std::atomic<float>* lift=params.getRawParameterValue("hflift");
    std::atomic<float>* pentodeOn=params.getRawParameterValue("pentodeOn"),
                       *triodeOn=params.getRawParameterValue("triodeOn");
    SmoothedValue<float> pa,tb,gain,wet,autoFade,neutral;
    SmoothedValue<float> pentodeGain,triodeGain,pentodeMix,triodeMix;
    SmoothedValue<float,ValueSmoothingTypes::Multiplicative> level,drive;
    int ramp=2400, untilUpdate=0;
    std::atomic<float>* zero=params.getRawParameterValue("zero");
    // Only an explicit mode selection or state restore may change PDC.
    // The VST3 wrapper dispatches the latency restart to the message thread.
    void parameterChanged(const String&,float value) override {
        setLatencySamples(value>.5f?0:tube::delay);
    }
    ~TubeBox() override {params.removeParameterListener("zero",this);}
    bool starting=true;
    TubeBox():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
        params.addParameterListener("zero",this);
        setLatencySamples(tube::delay);
    }
    bool isBusesLayoutSupported(const BusesLayout& x) const override {
        auto in=x.getMainInputChannelSet();
        return in==x.getMainOutputChannelSet() && (in==AudioChannelSet::stereo()||in==AudioChannelSet::mono());
    }
    AudioProcessorParameter* getBypassParameter() const override {return params.getParameter("bypass");}
    void prepareToPlay(double sr,int block) override {
        setLatencySamples(zero->load()>.5f?0:tube::delay);
        ignoreUnused(block);
        windowFrames=jmax(1,roundToInt(sr*.04));
        ramp=int(std::ceil(sr*.05));
        for(auto* v:{&pa,&tb,&gain,&pentodeGain,&triodeGain})v->reset(ramp);
        pentodeMix.reset(sr,.025);triodeMix.reset(sr,.025);
        neutral.reset(sr,.025);wet.reset(sr,.012);autoFade.reset(sr,.05);
        level.reset(sr,.025);drive.reset(sr,.025);
        starting=true;
    }
    void reset() override {starting=true;}
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& audio,MidiBuffer&) override {render(audio,bp->load()>.5f);}
    void processBlockBypassed(AudioBuffer<float>& audio,MidiBuffer&) override {render(audio,true);}
    void render(AudioBuffer<float>& audio,bool bypass) {
        const auto epoch=meterEpoch.load(std::memory_order_acquire);
        if(epoch&1u)process<true>(audio,bypass,epoch);
        else process<false>(audio,bypass,epoch);
    }
    template<bool monitor> void process(AudioBuffer<float>& audio,bool bypass,unsigned epoch) {
        ScopedNoDenormals no;
        int count=jmin(2,audio.getNumChannels()),n=audio.getNumSamples();
        if(!count||!n)return;
        const int mode=zero->load()>.5f?-1:jlimit(0,2,roundToInt(os->load()));
        const float pv=p->load(),tv=t->load();
        const auto target=tube::parameters(pv,tv);
        // The other tube's centre position is unity drive. Read only its
        // static trim from the gain map, without moving either host control.
        const float pGain=tube::parameters(pv,50.f).g;
        const float tGain=tube::parameters(50.f,tv).g;
        auto update=[this](auto& v,float x){if(starting)v.setCurrentAndTargetValue(x);else v.setTargetValue(x);};
        if constexpr(monitor){
            if(starting||activeEpoch!=epoch){
                clearSaturation();
                for(auto& path:channels)for(auto& e:path.engine)e.resetMeter();
                // Allow the 1.77 Hz reference high-pass to settle on reopen.
                warming=starting?0:windowFrames*7;
                activeEpoch=epoch;
            }else if(bypass)clearSaturation();
        }
        if(starting){
            untilUpdate=0;
            update(pentodeGain,pGain);update(triodeGain,tGain);
            update(pa,target.a);update(tb,target.b);update(gain,target.g);
        }
        update(pentodeMix,pentodeOn->load()>.5f?1.f:0.f);
        update(triodeMix,triodeOn->load()>.5f?1.f:0.f);
        float inDb=input->load();
        update(level,Decibels::decibelsToGain(trim->load()));
        update(drive,Decibels::decibelsToGain(inDb));
        const float nextNeutral=lift->load()>.5f?0.f:1.f;
        if(nextNeutral>0.f && neutral.getCurrentValue()==0.f && !starting)
            for(auto& path:channels)path.eq.reset();
        update(neutral,nextNeutral);
        update(wet,bypass?0.f:1.f);
        update(autoFade,automatic->load()>.5f?1.f:0.f);
        for(int ch=0;ch<count;++ch) {
            if(starting)channels[ch].prepare(getSampleRate(),mode);
            else channels[ch].setMode(mode);
        }
        starting=false;
        float m[2]{};
        auto buf=audio.getArrayOfWritePointers();
        // Match the block-quantised drive ramp without moving controls mid-block.
        if(untilUpdate<=0){
            int length=((ramp+n-1)/n)*n;
            for(auto* s:{&pa,&tb,&gain,&pentodeGain,&triodeGain})if(!s->isSmoothing())s->reset(length);
            pa.setTargetValue(target.a);tb.setTargetValue(target.b);gain.setTargetValue(target.g);
            pentodeGain.setTargetValue(pGain);triodeGain.setTargetValue(tGain);
            untilUpdate=ramp;
        }
        untilUpdate-=n;
        auto nextControls=[&]{
            auto smooth=[](float x){return x*x*(3.f-2.f*x);};
            return tube::route({pa.getNextValue(),tb.getNextValue(),gain.getNextValue()},
                pentodeGain.getNextValue(),triodeGain.getNextValue(),
                smooth(pentodeMix.getNextValue()),smooth(triodeMix.getNextValue()));
        };
        auto publishPeaks=[&]{
            if constexpr(monitor)
                for(int ch=0;ch<2;ch++)peaks[ch].store(jmax(peaks[ch].load(),m[ch]));
        };
        // Take the shortcut only for entirely dry blocks. The existing
        // crossfade and every mode transition keep their sample timing.
        if(bypass && !wet.isSmoothing()){
            // Resume the meter-only reference with the same warm-up as
            // reopening the editor. Output peaks remain live throughout.
            if constexpr(monitor){
                if(warming!=windowFrames*7)
                    for(auto& path:channels)for(auto& e:path.engine)e.resetMeter();
                warming=windowFrames*7;
            }
            for(int i=0;i<n;++i){
                const auto c=nextControls();
                const float in=drive.getNextValue(),correction=neutral.getNextValue();
                level.getNextValue();autoFade.getNextValue();
                for(int ch=0;ch<count;++ch){
                    auto& path=channels[ch];
                    const float x=buf[ch][i];
                    buf[ch][i]=path.drySample(x);
                    const float shaped=path.process<false,true>(x*in,c);
                    if(correction>0.f)path.eq.process(shaped,correction);
                    if constexpr(monitor)m[ch]=jmax(m[ch],std::abs(buf[ch][i]));
                }
            }
            publishPeaks();
            return;
        }
        const tube::AutoGainBlock fixed(
            pa.isSmoothing()||tb.isSmoothing()||gain.isSmoothing()||
                drive.isSmoothing()||pentodeMix.isSmoothing()||
                triodeMix.isSmoothing()||pentodeGain.isSmoothing()||triodeGain.isSmoothing(),
            autoFade.getCurrentValue()>0.f||autoFade.getTargetValue()>0.f,
            tube::route({pa.getTargetValue(),tb.getTargetValue(),gain.getTargetValue()},
                        pentodeGain.getTargetValue(),triodeGain.getTargetValue(),
                        pentodeMix.getTargetValue(),triodeMix.getTargetValue()),
            drive.getTargetValue());
        for(int i=0;i<n;++i) {
            const auto c=nextControls();
            const float w=wet.getNextValue(),out=level.getNextValue(),in=drive.getNextValue();
            const float correction=neutral.getNextValue();
            float ref[2]{},y[2]{};
            for(int ch=0;ch<count;ch++){
                float x=buf[ch][i];
                ref[ch]=channels[ch].drySample(x);
                float shaped=channels[ch].process<monitor>(x*in,c);
                if(correction>0.f)shaped=channels[ch].eq.process(shaped,correction);
                y[ch]=shaped;
                if constexpr(monitor)if(!bypass && !warming){
                    auto& path=channels[ch];
                    measured.add(ch,ref[ch]*in,path.engine[path.current].reading);
                }
            }
            if constexpr(monitor){
                if(warming)--warming;
                else if(!bypass && ++measured.frames>=windowFrames){
                    for(int k=0;k<3;++k)
                        saturation[k].store(measured.relative(k),std::memory_order_relaxed);
                    meterFrame.fetch_add(1,std::memory_order_release);
                    measured={};
                }
            }
            const float amount=autoFade.getNextValue();
            float applied=1.f;
            if(amount>0.f){
                float compensation=fixed.get(c,in);
                // Mean loss through the post-EQ on -18 dBFS pink noise is
                // 0.187 dB. Apply the fixed trim only with Auto Gain enabled.
                if(correction>0.f)compensation*=tube::mix(1.f,1.0217626f,correction);
                applied=tube::mix(1.f,compensation,amount);
            }
            for(int ch=0;ch<count;ch++){
                float value=w==1.f?y[ch]*applied*out:tube::mix(ref[ch],y[ch]*applied*out,w);
                buf[ch][i]=value;
                if constexpr(monitor)m[ch]=jmax(m[ch],std::abs(value));
            }
        }
        publishPeaks();
    }
    const String getName()const override{return "TubeBox";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 1.5;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return "Default";}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    void getStateInformation(MemoryBlock& dest)override{auto xml=params.copyState().createXml();copyXmlToBinary(*xml,dest);}
    void setStateInformation(const void* data,int size)override{
        auto xml=getXmlFromBinary(data,size);
        if(xml && xml->hasTagName("TubeBox")){
            auto state=ValueTree::fromXml(*xml);
            for(auto key:{"input","balance","autogain","zero","hflift","pentodeOn","triodeOn"}){
                if(!state.getChildWithProperty("id",key).isValid()){
                    ValueTree item("PARAM");item.setProperty("id",key,nullptr);
                    auto* param=params.getParameter(key);
                    item.setProperty("value",param->convertFrom0to1(param->getDefaultValue()),nullptr);
                    state.addChild(item,-1,nullptr);
                }
            }
            auto legacy=state.getChildWithProperty("id","iolink");
            if(legacy.isValid())state.removeChild(legacy,nullptr);
            params.replaceState(state);
        }
    }
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new TubeBox();}
#include "Panel.h"
