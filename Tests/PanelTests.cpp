#include "../Source/TubeBox.cpp"
#include <iostream>
using namespace juce;

// Exercise the real processor, including host bypass and editor recreation.
static void checkProcessor(){
    auto check=[](bool ok,const char* what){
        if(!ok){std::cerr<<"FAIL "<<what<<std::endl;std::exit(1);}
    };
    auto set=[](TubeBox& p,const char* id,float x){p.params.getParameter(id)->setValueNotifyingHost(x);};
    MidiBuffer events;
    for(int channels:{1,2})for(int rate:{44100,48000,88200,96000,176400,192000}){
        TubeBox a,b;
        for(auto* p:{&a,&b}){
            p->setPlayConfigDetails(channels,channels,rate,512);
            p->prepareToPlay(rate,512);
        }
        check(!a.params.getParameter("zero")->isAutomatable(),"PDC cannot be automated");
        check(a.params.getParameter("hflift")->isAutomatable(),"lift is automatable");
        set(a,"zero",1);set(a,"hflift",0);
        set(a,"pentodeOn",0);set(a,"triodeOn",0);
        check(*b.pentodeOn==1 && *b.triodeOn==1,"independent tube switches");
        check(a.getLatencySamples()==0 && b.getLatencySamples()==80 && *b.lift==1,"per-instance state");
        MemoryBlock saved;a.getStateInformation(saved);
        set(a,"zero",0);set(a,"hflift",1);
        set(a,"pentodeOn",1);set(a,"triodeOn",1);
        a.setStateInformation(saved.getData(),int(saved.getSize()));
        check(a.getLatencySamples()==0 && *a.lift==0,"state recall");
        check(*a.pentodeOn==0 && *a.triodeOn==0,"stage state recall");
        for(auto id:{"pentodeOn","triodeOn"})
            check(a.params.getParameter(id)->isAutomatable(),"stage automation");
        AudioBuffer<float> x(channels,512);
        for(int mode=0;mode<4;++mode){
            set(a,"zero",mode==3);set(a,"oversampling",std::min(mode,2)*.5f);
            int delay=mode==3?0:80;
            check(a.getLatencySamples()==delay,"latency");
            for(bool dry:{true,false}){
                a.reset();x.clear();x.setSample(0,0,.01f);
                if(dry)a.processBlockBypassed(x,events);
                else a.processBlock(x,events);
                if(dry)for(int i=0;i<512;++i)
                    check(x.getSample(0,i)==(i==delay?.01f:0.f),"dry tap");
                else{
                    auto* data=x.getReadPointer(0);
                    if(delay==0)check(std::abs(data[0])>.0001f,"live first sample");
                    else check(std::abs(data[80])>.001f,"aligned wet impulse");
                }
                if(channels==2)check(x.getMagnitude(1,0,512)==0,"channel isolation");
            }
        }
        int pos=0;
        a.reset();b.reset();
        std::unique_ptr<panel::Editor> editor;
        auto close=[&]{a.editorBeingDeleted(editor.get());editor.reset();};
        for(int block=0;block<180;++block){
            if(block==0||block==55||block==83)
                editor.reset(static_cast<panel::Editor*>(a.createEditorIfNeeded()));
            if(block==31||block==82||block==160)close();
            const int n=std::array<int,5>{17,64,127,256,512}[block%5];
            AudioBuffer<float> left(channels,n),right(channels,n);
            for(int i=0;i<n;++i,++pos)for(int ch=0;ch<channels;++ch)
                left.setSample(ch,i,.3f*std::sin(float(pos)*(.06f+.02f*ch)));
            right.makeCopyOf(left);
            for(auto* p:{&a,&b}){
                set(*p,"zero",block>=70&&block<115);
                set(*p,"hflift",(block/21)%2);
                set(*p,"oversampling",.5f*((block/13)%3));
                set(*p,"pentodeOn",(block/14)%2);
                set(*p,"triodeOn",(block/23)%2);
                set(*p,"autogain",(block/17)%2);
                set(*p,"pentode",.4f+.1f*((block/16)%4));
                set(*p,"input",.45f+.03f*((block/11)%5));
                set(*p,"bypass",(block/27)%2);
                auto& buf=p==&a?left:right;
                if(block%19==0)p->processBlockBypassed(buf,events);
                else p->processBlock(buf,events);
            }
            for(int ch=0;ch<channels;++ch)
                check(std::memcmp(left.getReadPointer(ch),right.getReadPointer(ch),n*sizeof(float))==0,
                      "editor changed automated audio");
        }
        check(b.meterFrame.load()==0,"inactive meter");
    }
    TubeBox a;
    a.setPlayConfigDetails(2,2,48000,480);a.prepareToPlay(48000,480);
    AudioBuffer<float> buf(2,480);
    float last=0,largest=0;
    for(int block=0;block<120;++block){
        if(block%11==0)set(a,"pentodeOn",(block/11)%2);
        if(block%13==0)set(a,"triodeOn",(block/13)%2);
        if(block%20==5)set(a,"zero",(block/20)%2);
        if(block%17==0)set(a,"hflift",(block/17)%2);
        for(int i=0;i<480;++i)for(int ch=0;ch<2;++ch)
            buf.setSample(ch,i,.12f*float(std::sin(MathConstants<double>::twoPi*(block*480+i)*317/48000)));
        a.processBlock(buf,events);
        for(int i=0;i<480;++i){
            float v=buf.getSample(0,i);
            largest=std::max(largest,std::abs(v-last));last=v;
        }
    }
    std::cout<<"Peak adjacent-sample step on 317 Hz transitions "<<largest<<std::endl;
    check(largest<.009f,"mode switch discontinuity");
}

// Compare against a second instance kept continuously wet. Reconstruct
// the original 12 ms bypass envelope independently of the processor.
static void checkBypass(){
    auto check=[](bool ok,const char* what){
        if(!ok){std::cerr<<"FAIL "<<what<<std::endl;std::exit(1);}
    };
    MidiBuffer midi;
    // Recalled, already bypassed with a visible editor. Verify a peak
    // across a block boundary, then change latency while dry.
    {
        TubeBox p;
        p.setPlayConfigDetails(2,2,48000,512);
        auto* bypass=p.params.getParameter("bypass");
        bypass->setValueNotifyingHost(1);
        MemoryBlock saved;p.getStateInformation(saved);
        bypass->setValueNotifyingHost(0);
        p.setStateInformation(saved.getData(),int(saved.getSize()));
        p.prepareToPlay(48000,512);
        std::unique_ptr<AudioProcessorEditor> ui(p.createEditorIfNeeded());
        AudioBuffer<float> audio(2,512);
        audio.clear();audio.setSample(0,500,-.75f);
        p.processBlock(audio,midi);
        check(audio.getMagnitude(0,512)==0,"dry delay across blocks");
        audio.clear();p.processBlock(audio,midi);
        check(audio.getSample(0,68)==-.75f && p.peaks[0].exchange(0)==.75f,"dry peaks");
        p.params.getParameter("zero")->setValueNotifyingHost(1);
        audio.clear();p.processBlock(audio,midi);
        audio.clear();audio.setSample(1,0,.25f);p.processBlock(audio,midi);
        check(p.getLatencySamples()==0 && audio.getSample(1,0)==.25f && p.peaks[1].load()==.25f,
              "live dry peaks");
        p.editorBeingDeleted(ui.get());
    }
    for(int mode:{-1,0,1,2}){
        double worst=0;
        for(int sr:{44100,48000,88200,96000,176400,192000})for(int count:{1,2}){
            TubeBox test,reference;
            auto set=[](TubeBox& p,const char* id,float x){
                p.params.getParameter(id)->setValueNotifyingHost(x);
            };
            for(auto* p:{&test,&reference}){
                set(*p,"zero",mode<0);
                set(*p,"oversampling",.5f*std::max(0,mode));
                p->setPlayConfigDetails(count,count,sr,1024);
                p->prepareToPlay(sr,1024);
            }
            const int delay=mode<0?0:80;
            SmoothedValue<float> mix;
            mix.reset(sr,.012);
            mix.setCurrentAndTargetValue(1.f);
            std::vector<float> signal[2];
            for(int ch=0;ch<count;++ch)for(int i=0;i<sr/2+1024;++i){
                const double phase=MathConstants<double>::twoPi*i/sr;
                const double burst=(i%4093<450)?.31*std::sin(phase*9173):0.;
                signal[ch].push_back(float(.4*std::sin(phase*(37+ch))+.15*std::sin(phase*317)+burst));
            }
            int pos=0;
            for(int block=0;pos<sr/2;++block){
                const int n=std::array<int,7>{1,31,127,64,512,17,1024}[block%7];
                const bool dry=(pos>=sr/25 && pos<sr/4)||(pos>=sr/3 && pos<sr*2/5);
                const bool host=pos>=sr/3 && dry;
                for(auto* p:{&test,&reference}){
                    set(*p,"pentode",pos>sr/10?.77f:.4f);
                    set(*p,"input",pos>sr/8?.63f:.5f);
                    set(*p,"hflift",pos<sr/8);
                    set(*p,"triodeOn",pos<sr/8||pos>sr/5);
                    set(*p,"autogain",pos>sr/6);
                }
                set(test,"bypass",dry&&!host);
                mix.setTargetValue(dry?0.f:1.f);
                AudioBuffer<float> x(count,n),wet(count,n);
                for(int ch=0;ch<count;++ch)x.copyFrom(ch,0,signal[ch].data()+pos,n);
                wet.makeCopyOf(x);
                reference.processBlock(wet,midi);
                if(host)test.processBlockBypassed(x,midi);
                else test.processBlock(x,midi);
                check(test.getLatencySamples()==delay,"bypass changed PDC");
                for(int i=0;i<n;++i){
                    const float w=mix.getNextValue();
                    for(int ch=0;ch<count;++ch){
                        const float raw=pos+i<delay?0:signal[ch][pos+i-delay];
                        const float expected=tube::blend(raw,wet.getSample(ch,i),w);
                        const float actual=x.getSample(ch,i);
                        if(w==0)check(actual==raw,"dry null");
                        const double error=std::abs(actual-expected);
                        check(std::isfinite(error),"bypass transition");
                        worst=std::max(worst,error);
                    }
                }
                pos+=n;
            }
        }
        std::cout<<"Mode "<<mode<<" peak bypass error vs continuous "<<worst<<std::endl;
        check(worst<(mode<=0?1.e-7:2.e-5),"wet reactivation");
    }
}

int main(){
    ScopedJuceInitialiser_GUI init;
    checkProcessor();
    checkBypass();
    std::unique_ptr<TubeBox> proc(new TubeBox());
    proc->setPlayConfigDetails(2,2,48000,480);
    proc->prepareToPlay(48000,480);
    std::unique_ptr<panel::Editor> editor(static_cast<panel::Editor*>(proc->createEditorIfNeeded()));
    auto snapshot=[&](String name){
        auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.0f);
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(name+".png"));
        out.setPosition(0);out.truncate();
        PNGImageFormat().writeImageToStream(image,out);
    };
    auto click=[](Component& c) {
        auto now=Time::getCurrentTime();
        auto pt=c.getLocalBounds().toFloat().getCentre();
        MouseEvent e(Desktop::getInstance().getMainMouseSource(),pt,ModifierKeys(ModifierKeys::ctrlModifier|ModifierKeys::leftButtonModifier),1.f,0,0,0,0,&c,&c,now,pt,now,1,false);
        c.mouseDown(e);c.mouseDrag(e);c.mouseUp(e);
    };
    auto check=[](bool b,const char* what){if(!b){std::cerr<<"FAIL "<<what<<std::endl;std::exit(1);}};
    auto& k=editor->knobs;
    auto& p=k[1];auto& t=k[2];
    // All real controls must fit the editor and not cover one another.
    Component* controls[]={&k[0],&k[1],&k[2],&k[3],&editor->os,&editor->bypass,
                            &editor->balance,&editor->autoGain,&editor->zero,&editor->lift,&editor->pentodePower,&editor->triodePower,&editor->satLabel};
    for(size_t i=0;i<std::size(controls);++i){
        check(editor->getLocalBounds().contains(controls[i]->getBounds()),"control inside editor");
        for(size_t j=i+1;j<std::size(controls);++j)
            check(!controls[i]->getBounds().intersects(controls[j]->getBounds()),"control overlap");
    }
    // Validate transformed mouse targets as well as the design-space layout.
    editor->setVisible(true); // JUCE excludes hidden components from hit testing.
    check(editor->isResizable(),"host resizing");
    for(int width:{720,1080,1296,1728,panel::panelWidth}){
        editor->setSize(width,width/2);
        for(auto* control:controls){
            const auto box=editor->getLocalArea(control,control->getLocalBounds());
            check(editor->getLocalBounds().contains(box),"scaled bounds");
            auto* target=editor->getComponentAt(box.getCentre());
            check(target==control || control->isParentOf(target),"scaled mouse target");
        }
        for(auto& key:editor->os.keys){
            auto centre=editor->getLocalPoint(&key,key.getLocalBounds().getCentre());
            check(editor->getComponentAt(centre)==&key,"oversampling mouse target");
        }
    }
    check(editor->lift.getTooltip().isEmpty(),"HF Lift has no tooltip");
    check(!editor->autoGain.getTooltip().isEmpty(),"Auto Gain tooltip");
    check(!proc->params.getParameter("iolink") && proc->params.getParameter("autogain"),"gain controls");
    snapshot("TubeBox-idle");
    editor->balance.setToggleState(true,sendNotificationSync);
    p.setValue(63,sendNotificationSync);
    check(std::abs(t.getValue()-37)<.001,"paired edit");
    click(p);
    check(std::abs(p.getValue()-50)<.001 && std::abs(t.getValue()-37)<.001,"independent reset");
    editor->triodePower.setToggleState(false,sendNotificationSync);
    check(!t.isEnabled() && p.isEnabled() && !editor->balance.isEnabled(),"Balance paused");
    p.setValue(61,sendNotificationSync);
    check(std::abs(t.getValue()-37)<.001,"parked Triode stays put");
    click(editor->triodePower);
    check(t.isEnabled() && editor->balance.isEnabled() && editor->balance.getToggleState(),"Balance restored");
    p.setValue(60,sendNotificationSync);
    check(std::abs(t.getValue()-38)<.001,"link resumes without resetting the sum");
    editor->pentodePower.setToggleState(false,sendNotificationSync);
    t.setValue(51,sendNotificationSync);
    check(!p.isEnabled() && std::abs(p.getValue()-60)<.001,"parked Pentode stays put");
    click(editor->pentodePower);
    check(p.isEnabled() && proc->pentodeOn->load()==1 && proc->triodeOn->load()==1,"both Ctrl resets");
    for(auto* sw:{&editor->balance,&editor->autoGain,&editor->bypass,&editor->zero}){
        sw->setToggleState(true,sendNotificationSync);click(*sw);
        check(!sw->getToggleState()&&sw->parameter->getValue()==0,"switch reset");
        click(*sw);check(!sw->getToggleState(),"switch remains off");
    }
    editor->lift.setToggleState(false,sendNotificationSync);
    click(editor->lift);
    check(editor->lift.getToggleState() && proc->lift->load()==1,"HF Lift reset");
    editor->zero.setToggleState(true,sendNotificationSync);
    check(proc->getLatencySamples()==0 && !editor->os.isEnabled(),"zero latency panel");
    click(editor->zero);
    check(editor->os.isEnabled() && proc->getLatencySamples()==80,"restore latency");
    auto* factor=proc->params.getParameter("oversampling");
    factor->setValueNotifyingHost(.5f);
    check(editor->os.keys[1].getToggleState(),"host OS selection");
    editor->zero.setToggleState(true,sendNotificationSync);
    check(!editor->os.keyPressed(KeyPress(KeyPress::rightKey)),"OS keys disabled");
    click(editor->zero);
    check(editor->os.keys[1].getToggleState() && factor->getValue()==.5f,"remember OS");
    check(editor->os.keyPressed(KeyPress(KeyPress::leftKey)) && factor->getValue()==0,"OS keyboard");
    for(int i=0;i<3;++i){
        auto& key=editor->os.keys[i];
        key.onClick();
        check(key.getToggleState() && proc->os->load()==i,"OS choice");
        click(key);
        check(editor->os.keys[2].getToggleState() && proc->os->load()==2,"OS default");
    }
    for(auto& s:k){
        auto val=s.getMinimum()<0?0:50;
        s.setValue(18,sendNotificationSync);click(s);
        check(std::abs(s.getValue()-val)<.001,"dial reset");
        s.setValue(17,sendNotificationSync);
        for(auto* child:s.getChildren())if(dynamic_cast<Label*>(child))click(*child);
        check(std::abs(s.getValue()-val)<.001,"text reset");
    }
    for(auto* q:proc->getParameters())check(std::abs(q->getValue()-q->getDefaultValue())<.0001,"default");
    std::cout<<"Ctrl+click all twelve controls, four value boxes and Balance isolation passed"<<std::endl;
    AudioBuffer<float> buf(2,480);MidiBuffer events;
    auto run=[&](float x){
        for(int i=0;i<100;++i){
            for(int ch=0;ch<2;ch++)for(int j=0;j<480;j++)buf.setSample(ch,j,float(x*std::sin(MathConstants<double>::twoPi*j/48)));
            proc->processBlock(buf,events);
            if(editor && i%4==3)editor->timerCallback();
        }
        if(editor)std::cout<<"Amplitude "<<x<<" P "<<editor->knobs[1].getValue()<<" T "<<editor->knobs[2].getValue()<<" percent:";
        for(auto& v:proc->saturation)std::cout<<" "<<v.load()*100;
        std::cout<<std::endl;
        return proc->saturation[2].load();
    };
    check(run(0)==0,"silence");
    auto low=run(.025f),mid=run(.25f),high=run(.9f);
    check(high>mid && mid>low,"increasing distortion");
    t.setValue(36,sendNotificationSync);run(.25f);
    p.setValue(60,sendNotificationSync);t.setValue(65,sendNotificationSync);
    editor->autoGain.setToggleState(true,sendNotificationSync);
    auto normal=run(.32f);
    check(editor->sat[2]==normal && normal!=editor->sat[0] && normal!=editor->sat[1],"combined reading");
    snapshot("TubeBox-active");
    editor->triodePower.setToggleState(false,sendNotificationSync);
    check(editor->sat[2]==editor->sat[0],"immediate Pentode reading");
    run(.32f);
    check(editor->sat[0]>0 && editor->sat[1]==0 && editor->sat[2]==editor->sat[0],"Pentode only");
    snapshot("TubeBox-pentode");
    for(int i=0;i<8;++i){
        editor->timerCallback();
        check(editor->sat[2]==editor->sat[0],"single-stage idle decay");
    }
    editor->pentodePower.setToggleState(false,sendNotificationSync);
    check(editor->sat[2]==0,"immediate zero when both stages are off");
    run(.32f);
    check(editor->sat[0]==0 && editor->sat[1]==0 && editor->sat[2]==0 && editor->meter[0]>-80,"linear meters");
    snapshot("TubeBox-linear");
    editor->triodePower.setToggleState(true,sendNotificationSync);
    run(.32f);
    check(editor->sat[0]==0 && editor->sat[1]>0 && editor->sat[2]==editor->sat[1],"Triode only");
    snapshot("TubeBox-triode");
    editor->pentodePower.setToggleState(true,sendNotificationSync);
    const float restored=run(.32f);
    check(editor->sat[2]==restored,"combined reading restored");
    auto before=editor->sat[2];
    proc->editorBeingDeleted(editor.get());editor.reset();
    run(.32f);
    editor.reset(static_cast<panel::Editor*>(proc->createEditorIfNeeded()));
    editor->timerCallback();
    check(editor->sat[2]==0 && editor->meter[0]==-80,"no stale readings");
    check(std::abs(run(.32f)-before)<.0001f,"meter reconvergence");
    editor->lift.setToggleState(false,sendNotificationSync);
    check(std::abs(run(.32f)-normal)<.0001f,"HF Lift does not affect SAT");
    editor->lift.setToggleState(true,sendNotificationSync);
    editor->knobs[3].setValue(-18,sendNotificationSync);
    editor->autoGain.setToggleState(false,sendNotificationSync);
    check(std::abs(normal-run(.32f))<.00001,"trim and AG independence");
    editor->knobs[0].setValue(6,sendNotificationSync);
    auto more=run(.32f);
    editor->autoGain.setToggleState(true,sendNotificationSync);
    check(std::abs(more-run(.32f))<.00001 && more>normal,"input drive and Auto Gain independence");
    check(run(0)==0 && editor->sat[0]==0 && editor->sat[1]==0 && editor->sat[2]==0,"silent stage and combined decay");
    run(.32f);
    editor->bypass.setToggleState(true,sendNotificationSync);
    check(run(.32f)==0 && editor->sat[0]==0 && editor->sat[1]==0 && editor->sat[2]==0,"bypass clears all saturation meters");
    proc->editorBeingDeleted(editor.get());editor.reset();proc->releaseResources();
}
