#include "../Source/TubeBox.cpp"
#include <iostream>
using namespace juce;
int main(){
    ScopedJuceInitialiser_GUI init;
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
                            &editor->io,&editor->balance,&editor->autoGain,&editor->satLabel};
    for(size_t i=0;i<std::size(controls);++i){
        check(editor->getLocalBounds().contains(controls[i]->getBounds()),"control inside editor");
        for(size_t j=i+1;j<std::size(controls);++j)
            check(!controls[i]->getBounds().intersects(controls[j]->getBounds()),"control overlap");
    }
    snapshot("TubeBox-idle");
    editor->balance.setToggleState(true,sendNotificationSync);
    p.setValue(63,sendNotificationSync);
    check(std::abs(t.getValue()-37)<.001,"paired edit");
    click(p);
    check(std::abs(p.getValue()-50)<.001 && std::abs(t.getValue()-37)<.001,"independent reset");
    for(auto* sw:{&editor->balance,&editor->io,&editor->autoGain,&editor->bypass}){
        sw->setToggleState(true,sendNotificationSync);click(*sw);
        check(!sw->getToggleState()&&sw->parameter->getValue()==0,"switch reset");
        click(*sw);check(!sw->getToggleState(),"switch remains off");
    }
    editor->os.setSelectedId(1,sendNotificationSync);click(editor->os);
    check(editor->os.getSelectedId()==3,"OS default");
    for(auto& s:k){
        auto val=s.getMinimum()<0?0:50;
        s.setValue(18,sendNotificationSync);click(s);
        check(std::abs(s.getValue()-val)<.001,"dial reset");
        s.setValue(17,sendNotificationSync);
        for(auto* child:s.getChildren())if(dynamic_cast<Label*>(child))click(*child);
        check(std::abs(s.getValue()-val)<.001,"text reset");
    }
    for(auto* q:proc->getParameters())check(std::abs(q->getValue()-q->getDefaultValue())<.0001,"default");
    std::cout<<"Ctrl+click all nine controls, four value boxes and Balance isolation passed"<<std::endl;
    AudioBuffer<float> buf(2,480);MidiBuffer events;
    auto run=[&](float x){
        for(int i=0;i<100;++i){
            for(int ch=0;ch<2;ch++)for(int j=0;j<480;j++)buf.setSample(ch,j,float(x*std::sin(MathConstants<double>::twoPi*j/48)));
            proc->processBlock(buf,events);
            if(i%4==3)editor->timerCallback();
        }
        std::cout<<"Amplitude "<<x<<" P "<<p.getValue()<<" T "<<t.getValue()<<" percent:";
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
    snapshot("TubeBox-active");
    k[3].setValue(-18,sendNotificationSync);
    editor->autoGain.setToggleState(false,sendNotificationSync);
    check(std::abs(normal-run(.32f))<.00001,"trim and AG independence");
    k[0].setValue(6,sendNotificationSync);
    auto more=run(.32f);
    editor->io.setToggleState(true,sendNotificationSync);
    check(std::abs(more-run(.32f))<.00001 && more>normal,"input and link");
    check(run(0)==0 && editor->sat[0]==0 && editor->sat[1]==0 && editor->sat[2]==0,"silent stage and combined decay");
    run(.32f);
    editor->bypass.setToggleState(true,sendNotificationSync);
    check(run(.32f)==0 && editor->sat[0]==0 && editor->sat[1]==0 && editor->sat[2]==0,"bypass clears all saturation meters");
    proc->editorBeingDeleted(editor.get());editor.reset();proc->releaseResources();
}
