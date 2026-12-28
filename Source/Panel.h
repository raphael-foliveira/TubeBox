#pragma once
namespace panel {
const Colour base(0xff141619),surface(0xff22252a),white(0xfff2ede4),muted(0xffb6b7b8),
    line(0xff42454a),gold(0xffe8b574),copper(0xffe99b85),mint(0xff8ec9bf),
    well(0xff111315),track(0xff34383d);
constexpr int panelWidth=816,panelHeight=474;
static Font type(float height,bool bold=false) {
    return Font(FontOptions(height,bold?Font::bold:Font::plain));
}
// Control-click resets exactly one parameter through the host gesture API.
// Suppress the rest of that click so it cannot toggle a switch or drag.
template<class Base> struct ResetControl:Base {
    using Base::Base;
    RangedAudioParameter* parameter=nullptr;
    bool consumed=false;
    void mouseDown(const MouseEvent& e) override {
        consumed=parameter && e.mods.isCtrlDown() && e.mods.isLeftButtonDown() && this->isEnabled();
        if(!consumed){Base::mouseDown(e);return;}
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->getDefaultValue());
        parameter->endChangeGesture();
    }
    void mouseDrag(const MouseEvent& e) override {if(!consumed)Base::mouseDrag(e);}
    void mouseUp(const MouseEvent& e) override {if(!consumed)Base::mouseUp(e);consumed=false;}
    void mouseDoubleClick(const MouseEvent& e) override {if(!e.mods.isCtrlDown())Base::mouseDoubleClick(e);}
};
inline Colour lamp(float level){
    if(level<.01f)return mint;
    if(level<.05f)return gold;
    return Colour(0xffff7959);
}
inline float brightness(float level){
    return jlimit(0.f,1.f,(Decibels::gainToDecibels(level)+70.f)/70.f);
}
struct Knobs final:LookAndFeel_V4 {
    Knobs(){
        setColour(Slider::textBoxTextColourId,white);
        setColour(Slider::textBoxBackgroundColourId,base);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId,well);
        setColour(ComboBox::outlineColourId,line);
        setColour(ComboBox::textColourId,white);
        setColour(PopupMenu::backgroundColourId,surface);
        setColour(PopupMenu::textColourId,white);
    }
    Font getComboBoxFont(ComboBox&) override {return type(16,true);}
    Label* createSliderTextBox(Slider& s) override {
        auto* l=new ResetControl<Label>();
        if(auto* k=dynamic_cast<ResetControl<Slider>*>(&s))l->parameter=k->parameter;
        l->setJustificationType(Justification::centred);
        l->setKeyboardType(TextInputTarget::decimalKeyboard);
        l->setColour(Label::textColourId,white);
        l->setColour(Label::backgroundColourId,well);
        l->setColour(Label::outlineColourId,line);
        l->setColour(TextEditor::backgroundColourId,base);
        l->setColour(TextEditor::textColourId,white);
        l->setColour(TextEditor::highlightColourId,Colour(0xff486459));
        l->setFont(type(16,true));return l;
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) override {
        auto r=b.getLocalBounds().toFloat().reduced(.5f);
        const bool active=b.getToggleState();
        auto accent=b.findColour(TextButton::buttonOnColourId);
        auto fill=active?well.interpolatedWith(accent,.18f):well;
        if(over||down)fill=fill.brighter(down?.12f:.06f);
        g.setColour(fill);g.fillRoundedRectangle(r,5);
        g.setColour(active?accent:(b.hasKeyboardFocus(true)?white:line));g.drawRoundedRectangle(r,5,1);
        g.setColour(active?accent:track);g.fillEllipse(10.f,r.getCentreY()-3,6,6);
    }
    void drawButtonText(Graphics& g,TextButton& b,bool,bool) override {
        g.setColour(b.getToggleState()?b.findColour(TextButton::buttonOnColourId):white);
        g.setFont(type(12,true));
        g.drawFittedText(b.getButtonText(),b.getLocalBounds().withTrimmedLeft(19).withTrimmedRight(5),
                         Justification::centred,1);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& s) override {
        auto accent=s.findColour(Slider::rotarySliderFillColourId);
        const float cx=x+w*.5f,cy=y+h*.5f,r=jmin(w,h)*.5f-12;
        const float angle=start+(end-start)*pos;
        auto arc=[&](float a,float b,Colour col,float thickness,float radius){
            if(std::abs(b-a)<.0001f)return;
            Path path;path.addCentredArc(cx,cy,radius,radius,0,a,b,true);
            g.setColour(col);g.strokePath(path,PathStrokeType(thickness,PathStrokeType::curved,PathStrokeType::rounded));
        };
        for(int j=0;j<=20;++j){
            float a=start+(end-start)*j/20;
            auto pt=[&](float radius){return Point<float>(cx+radius*std::sin(a),cy-radius*std::cos(a));};
            g.setColour(j%5==0?muted:line);
            g.drawLine(Line<float>(pt(r+5),pt(r+(j%5==0?10:7))),j%5==0?1.4f:1.f);
        }
        arc(start,end,well,5,r);
        float anchor=s.getMinimum()<0?(end+start)*.5f:start;
        arc(jmin(anchor,angle),jmax(anchor,angle),accent,4,r);
        float radius=r-9;
        auto disk=[&](float k){return Rectangle<float>(cx-k,cy-k,2*k,2*k);};
        g.setColour(Colours::black.withAlpha(.5f));g.fillEllipse(disk(radius+1).translated(0,3));
        g.setGradientFill(ColourGradient(Colour(0xff686d72),cx,cy-radius,Colour(0xff101214),cx,cy+radius,false));
        g.fillEllipse(disk(radius));
        g.setGradientFill(ColourGradient(Colour(0xff41454a),cx,cy-radius,Colour(0xff202328),cx,cy+radius,false));
        g.fillEllipse(disk(radius-2));
        g.setColour(Colour(0xff15171a));g.drawEllipse(disk(radius-6),1.f);
        g.setColour(Colour(0xff6c7278).withAlpha(.35f));g.drawEllipse(disk(radius-7),1.f);
        g.setColour(accent);
        g.drawLine(cx+std::sin(angle)*radius*.50f,cy-std::cos(angle)*radius*.50f,
                   cx+std::sin(angle)*(radius-5),cy-std::cos(angle)*(radius-5),3.6f);
        if(s.hasKeyboardFocus(true)){
            g.setColour(white.withAlpha(.65f));g.drawEllipse(disk(radius+3),1.f);
        }
    }
};
struct Knob final:ResetControl<Slider> {
    std::function<void()> changed;
    void valueChanged() override { if(changed)changed(); }
};
struct PowerButton final:ResetControl<TextButton> {
    void paintButton(Graphics& g,bool over,bool down) override {
        auto r=getLocalBounds().toFloat().reduced(2.f);
        auto colour=getToggleState()?findColour(buttonOnColourId):muted;
        if(over||down)colour=colour.brighter(.28f);
        const auto centre=r.getCentre();
        g.setColour(well);g.fillEllipse(r);
        if(getToggleState()){
            g.setColour(colour.withAlpha(down?.35f:.15f));g.fillEllipse(r);
        }
        g.setColour(hasKeyboardFocus(true)?white:getToggleState()||over?colour:line);
        g.drawEllipse(r,1.f);
        Path ring;
        ring.addCentredArc(centre.x,centre.y+.6f,6.f,6.f,0,.72f,MathConstants<float>::twoPi-.72f,true);
        ring.startNewSubPath(centre.x,centre.y-7.f);
        ring.lineTo(centre.x,centre.y);
        g.setColour(colour);
        g.strokePath(ring,PathStrokeType(1.8f,PathStrokeType::curved,PathStrokeType::rounded));
    }
};
struct Editor final:AudioProcessorEditor,private Timer {
    TubeBox& processor;
    Knobs look;
    Knob knobs[4];
    ResetControl<ComboBox> os;
    Label satLabel;
    PowerButton pentodePower,triodePower;
    ResetControl<TextButton> bypass{"BYPASS"},balance{"BALANCE"},io{"I/O LINK"},autoGain{"AUTO GAIN"},zero{"ZERO LATENCY"},lift{"HF LIFT"};
    std::unique_ptr<Tree::SliderAttachment> links[4];
    std::unique_ptr<Tree::ComboBoxAttachment> osLink;
    std::unique_ptr<Tree::ButtonAttachment> btn[8];
    TooltipWindow tooltips{this,450};
    float meter[2]{-80,-80},sat[3]{};
    unsigned displayed=0;
    bool lastBalance=false,lastIo=false,lastAuto=false;
    float linkDb=0.f,autoDb=0.f;
    int idle=0;
    const int cx[4]{95,292,524,721};
    bool adjusting=false;
    RangedAudioParameter* paired=nullptr;
    float fixedSum=100;
    RangedAudioParameter* param(int i){return processor.params.getParameter(i==1?"pentode":"triode");}
    void endPair(){
        if(paired){paired->endChangeGesture();paired=nullptr;}
    }
    bool linkedStages() const {
        return pentodePower.getToggleState() && triodePower.getToggleState();
    }
    // Derive the displayed total after smoothing. A solo meter must follow
    // its stage exactly, including switch events between two audio frames.
    float overall(float combined) const {
        if(linkedStages())return combined;
        if(pentodePower.getToggleState())return sat[0];
        if(triodePower.getToggleState())return sat[1];
        return 0.f;
    }
    void refreshStages(){
        bool pairedActive=linkedStages();
        if(!pairedActive)endPair();
        balance.setEnabled(pairedActive);
        balance.setAlpha(pairedActive?1.f:.44f);
        for(int i=0;i<2;++i){
            bool on=(i==0?pentodePower:triodePower).getToggleState();
            knobs[i+1].setEnabled(on);
            knobs[i+1].setAlpha(on?1.f:.44f);
            if(!on)sat[i]=0;
        }
        sat[2]=overall(sat[2]);
        repaint();
    }
    void startPair(int i){
        endPair();
        if(!linkedStages() || !balance.getToggleState())return;
        fixedSum=float(knobs[1].getValue()+knobs[2].getValue());
        paired=param(3-i);
        paired->beginChangeGesture();
    }
    void edit(int i){
        if(adjusting || !linkedStages() || !balance.getToggleState())return;
        float previous=param(i)->convertFrom0to1(param(i)->getValue());
        float now=float(knobs[i].getValue());
        // Host automation and state recall already updated the parameter.
        if(std::abs(now-previous)<.004f)return;
        const ScopedValueSetter<bool> guard(adjusting,true);
        auto* other=param(3-i);
        float total=paired?fixedSum:previous+float(knobs[3-i].getValue());
        float value=jlimit(0.f,100.f,total-now);
        if(!paired)other->beginChangeGesture();
        other->setValueNotifyingHost(other->convertTo0to1(value));
        if(!paired)other->endChangeGesture();
    }
    explicit Editor(TubeBox& proc):AudioProcessorEditor(proc),processor(proc){
        setLookAndFeel(&look);
        const char* ids[]={"input","pentode","triode","output"};
        for(int i=0;i<4;i++){
            auto& s=knobs[i];
            bool trim=i==0||i==3;
            s.parameter=proc.params.getParameter(ids[i]);
            addAndMakeVisible(s);
            s.setName(ids[i]);s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            s.setRotaryParameters(3.927f,8.63938f,true);
            s.setColour(Slider::rotarySliderFillColourId,trim?mint:(i==1?gold:copper));
            s.setTextBoxStyle(Slider::TextBoxBelow,false,trim?86:98,26);
            links[i]=std::make_unique<Tree::SliderAttachment>(proc.params,ids[i],s);
            s.setDoubleClickReturnValue(true,trim?0:50);
            s.textFromValueFunction=[trim](double x){return String(x,2)+(trim?" dB":"");};
            s.valueFromTextFunction=[](const String& x){return x.getDoubleValue();};
            s.updateText();
            if(!trim){
                s.onDragStart=[this,i]{startPair(i);};
                s.onDragEnd=[this]{endPair();};
                s.changed=[this,i]{edit(i);};
            }
        }
        os.parameter=proc.params.getParameter("oversampling");
        addAndMakeVisible(os);os.setName("Oversampling");os.addItemList({"1x","2x","4x"},1);
        osLink=std::make_unique<Tree::ComboBoxAttachment>(proc.params,"oversampling",os);
        ResetControl<TextButton>* bs[]={&bypass,&balance,&io,&autoGain,&zero,&lift,&pentodePower,&triodePower};
        const char* keys[]={"bypass","balance","iolink","autogain","zero","hflift","pentodeOn","triodeOn"};
        for(int i=0;i<8;++i){
            auto& b=*bs[i];b.parameter=proc.params.getParameter(keys[i]);addAndMakeVisible(b);b.setClickingTogglesState(true);
            b.setColour(TextButton::buttonColourId,surface);
            b.setColour(TextButton::buttonOnColourId,i==0?copper:(i==1?gold:mint));
            b.setColour(TextButton::textColourOffId,white);
            b.setColour(TextButton::textColourOnId,base);
            btn[i]=std::make_unique<Tree::ButtonAttachment>(proc.params,keys[i],b);
        }
        pentodePower.setName("Pentode enabled");triodePower.setName("Triode enabled");
        pentodePower.setColour(TextButton::buttonOnColourId,gold);
        triodePower.setColour(TextButton::buttonOnColourId,copper);
        pentodePower.setTooltip("Enable or bypass Pentode. Ctrl+click restores the stage.");
        triodePower.setTooltip("Enable or bypass Triode. Ctrl+click restores the stage.");
        pentodePower.onStateChange=triodePower.onStateChange=[this]{refreshStages();};
        refreshStages();
        lift.setTooltip("On keeps the original presence boost. Off gently reduces upper mids after both stages, keeping the high-end roll-off.");
        zero.setTooltip("Minimum-phase 1x monitoring with no added delay. Change with transport stopped so the host can realign tracks.");
        zero.onStateChange=[this]{os.setEnabled(!zero.getToggleState());};
        os.setEnabled(!zero.getToggleState());
        balance.setTooltip("Move the tubes in opposite directions. Linking pauses while either stage is off.");
        io.setTooltip("Apply the inverse of Input after the tubes. Output remains a separate trim.");
        autoGain.setTooltip("Fixed gain based on Input, Pentode and Triode. Calibrated at -18 dBFS RMS. No audio tracking.");
        knobs[3].setTooltip("Final output trim after I/O Link and Auto Gain.");
        knobs[0].setTooltip("Input gain before both stages. Ctrl+click resets to 0 dB.");
        knobs[1].setTooltip("Pentode drive. The stage meter shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        knobs[2].setTooltip("Triode drive. The stage meter shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        satLabel.setText("SATURATION",dontSendNotification);
        satLabel.setFont(type(12,true));satLabel.setJustificationType(Justification::centredLeft);
        satLabel.setColour(Label::textColourId,muted);
        satLabel.setTooltip("Shows the active stage alone, the combined RMS change with both stages on, or zero with both off. Includes peak compression. Green below 1%, amber from 1%, coral from 5%.");
        addAndMakeVisible(satLabel);
        displayed=processor.meterFrame.load(std::memory_order_acquire);
        for(auto& v:processor.peaks)v.store(0);
        processor.meterEpoch.fetch_add(1,std::memory_order_release);
        setSize(panelWidth,panelHeight);startTimerHz(30);
    }
    ~Editor() override {stopTimer();processor.meterEpoch.fetch_add(1,std::memory_order_release);endPair();setLookAndFeel(nullptr);}
    void resized() override {
        for(int i=0;i<4;++i){
            const bool trim=i==0||i==3;
            knobs[i].setBounds(cx[i]-(trim?62:83),trim?132:116,trim?124:166,trim?143:180);
        }
        satLabel.setBounds(28,389,756,20);
        pentodePower.setBounds(359,85,30,30);triodePower.setBounds(591,85,30,30);
        lift.setBounds(249,20,98,29);
        zero.setBounds(357,20,121,29);
        os.setBounds(602,20,76,29);bypass.setBounds(688,20,108,29);
        io.setBounds(31,338,128,29);balance.setBounds(344,338,128,29);autoGain.setBounds(657,338,128,29);
    }
    void timerCallback() override {
        bool masterChanged=false;
        for(int i=0;i<2;i++){
            const float next=jmax(meter[i]-1.3f,Decibels::gainToDecibels(processor.peaks[i].exchange(0),-80.f));
            masterChanged=masterChanged||next!=meter[i];
            meter[i]=next;
        }
        const unsigned frame=processor.meterFrame.load(std::memory_order_acquire);
        const bool fresh=frame!=displayed;
        idle=fresh?0:jmin(idle+1,4);
        bool bypassed=processor.bp->load()>.5f;
        if(fresh||idle>3||bypassed){
            for(int j=0;j<3;++j){
                const float v=fresh?processor.saturation[j].load(std::memory_order_relaxed):0.f;
                const bool p=pentodePower.getToggleState(),t=triodePower.getToggleState();
                const bool active=j==0?p:j==1?t:p||t;
                float next=bypassed||!active?0.f:jmax(v,sat[j]*(fresh?.68f:.56f));
                if(next<.00031623f)next=0;
                // The first two iterations have already updated the stage displays.
                if(j==2)next=overall(next);
                if(next!=sat[j]){
                    if(j==2)masterChanged=true;
                    else repaint(j==0?190:422,299,204,28);
                    sat[j]=next;
                }
            }
            displayed=frame;
        }
        if(masterChanged)repaint(20,381,776,82);
        const bool linked=io.getToggleState(),automatic=autoGain.getToggleState();
        const float link=processor.linkReadout.load(),gain=processor.autoReadout.load();
        if(linked!=lastIo||(linked&&link!=linkDb))repaint(31,311,128,20);
        if(automatic!=lastAuto||(automatic&&gain!=autoDb))repaint(657,311,128,20);
        lastIo=linked;lastAuto=automatic;linkDb=link;autoDb=gain;
        if(balance.getToggleState()!=lastBalance){
            lastBalance=balance.getToggleState();
            repaint(252,337,84,30);repaint(480,337,84,30);
        }
    }
    void paint(Graphics& g) override {
        g.fillAll(base);
        auto label=[&](String text,int x,int y,int w,int h,float size,Colour col,bool bold=true,Justification j=Justification::centred){
            g.setColour(col);g.setFont(type(size,bold));g.drawFittedText(text,x,y,w,h,j,1);
        };
        auto card=[&](int x,int y,int w,int h,Colour accent){
            Rectangle<float> r{float(x),float(y),float(w),float(h)};
            g.setColour(Colours::black.withAlpha(.25f));g.fillRoundedRectangle(r.translated(0,2),8);
            g.setGradientFill(ColourGradient(surface.brighter(.12f),0.f,float(y),surface,0.f,float(y+h),false));
            g.fillRoundedRectangle(r,8);
            g.setColour(line);g.drawRoundedRectangle(r,8,1);
            g.setColour(accent);g.fillRoundedRectangle(float(x+13),float(y+11),24.f,3.f,1.5f);
        };
        // Quiet branding and a single, high-contrast system-control strip.
        for(int i=0;i<5;i++){
            float hh=(i==0||i==4?9:i==2?25:17);
            g.setColour(i==4?mint:gold);g.fillRoundedRectangle(20.f+i*4.9f,32-hh*.5f,2.8f,hh,1.4f);
        }
        label("TubeBox",53,10,143,35,30,white,true,Justification::centredLeft);
        label("DUNDASDSP  /  1.5",55,43,181,16,11,muted,true,Justification::centredLeft);
        label("OVERSAMPLING",486,20,106,29,11,muted,true,Justification::centredRight);
        // Input and output are utility trims; the central modules carry the effect.
        card(20,76,150,296,mint);card(182,76,220,255,gold);
        card(414,76,220,255,copper);card(646,76,150,296,mint);
        label("INPUT",32,92,126,26,16,white);
        label("PENTODE",227,92,130,26,20,pentodePower.getToggleState()?white:muted);
        label("TRIODE",459,92,130,26,20,triodePower.getToggleState()?white:muted);
        label("OUTPUT",658,92,126,26,16,white);
        label("PRE TRIM",32,117,126,14,10,muted);
        label("POST TRIM",658,117,126,14,10,muted);
        for(int i=0;i<4;++i){
            const bool trim=i==0||i==3;
            const int dx=trim?58:78;
            const int y=trim?233:253;
            label(trim?"-24":"0",cx[i]-dx,y,30,18,11,muted,false);
            label(trim?"+24":"100",cx[i]+dx-30,y,30,18,11,muted,false);
        }
        auto read=[&](bool enabled,float val,int left){
            String t=enabled?(val>=.05f?"+":String())+String(std::abs(val)<.05f?0.f:val,1)+" dB":String("Off");
            label(t,left,311,128,20,14,enabled?mint:muted,true);
        };
        read(io.getToggleState(),linkDb,31);
        read(autoGain.getToggleState(),autoDb,657);
        // The per-stage RMS-change meters use the same thresholds as SAT.
        auto stage=[&](int x,float v,bool on){
            if(!on){
                label("BYPASSED",x,299,110,18,11,muted,true,Justification::centredLeft);
                g.setColour(track.withAlpha(.4f));g.fillRoundedRectangle(float(x),319,204,5,2.5f);
                return;
            }
            const auto col=v>0.f?lamp(v):muted;
            label("STAGE SAT",x,299,90,18,11,muted,true,Justification::centredLeft);
            label(v>0.f?String(100*v,v<.1f?2:1)+"%":"--",x+102,299,102,18,14,col,true,Justification::centredRight);
            g.setColour(track);g.fillRoundedRectangle(float(x),319,204,5,2.5f);
            if(v>0.f){g.setColour(col);g.fillRoundedRectangle(float(x),319,204*brightness(v),5,2.5f);}
        };
        stage(190,sat[0],pentodePower.getToggleState());stage(422,sat[1],triodePower.getToggleState());
        const auto linkColour=linkedStages()&&balance.getToggleState()?gold:line;
        g.setColour(linkColour);g.drawLine(252,352,336,352,1.5f);g.drawLine(480,352,564,352,1.5f);
        g.drawLine(252,352,258,347,1.5f);g.drawLine(252,352,258,357,1.5f);
        g.drawLine(564,352,558,347,1.5f);g.drawLine(564,352,558,357,1.5f);
        // Master meter well: no fake markings, explicit units and stereo channels.
        g.setColour(well);g.fillRoundedRectangle(20,381,776,82,7);
        g.setColour(line);g.drawRoundedRectangle(20,381,776,82,7,1);
        float amount=brightness(sat[2]);
        for(int j=0;j<34;j++){
            float t=(j+.5f)/34.f;
            auto col=lamp(Decibels::decibelsToGain(-70.f+70.f*t));
            g.setColour(amount>j/34.f?col:track);
            g.fillRoundedRectangle(145.f+j*16.4f,395.f,14.3f,7.f,1.5f);
        }
        const bool linear=!pentodePower.getToggleState()&&!triodePower.getToggleState();
        label(sat[2]>0?String(100*sat[2],sat[2]<.1f?2:1)+"%":(linear?"0.00%":"--"),712,387,72,22,14,sat[2]>0?lamp(sat[2]):muted,true,Justification::centredRight);
        label("OUTPUT",28,422,84,19,12,muted,true,Justification::centredLeft);
        for(int i=0;i<2;i++){
            int y=425+i*16;
            label(i?"R":"L",119,y-5,20,18,11,muted);
            for(int j=0;j<68;++j){
                float db=(j-60)*.75f;
                g.setColour(meter[i]>=db?(db>=0?copper:db>=-6?gold:mint):track);
                g.fillRoundedRectangle(145.f+j*8.2f,float(y),6.5f,7.f,1);
            }
            label(meter[i]<-60?"--":String(meter[i],1),711,y-6,40,19,13,meter[i]>0?copper:white,true,Justification::centredRight);
        }
        label("dBFS",754,424,31,21,11,muted,false);
    }
};
}
AudioProcessorEditor* TubeBox::createEditor(){return new panel::Editor(*this);}
