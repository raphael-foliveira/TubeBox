#pragma once
namespace panel {
const Colour base(0xff151a1e),surface(0xff21272c),white(0xfff5f1e6),muted(0xffb3bcbf),gold(0xffefb66e),mint(0xff70d6bd);
static Font type(float height,bool bold=false) {
    return Font(FontOptions("Segoe UI",height,bold?Font::bold:Font::plain));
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
    float glow[2]{};
    Knobs(){
        setColour(Slider::textBoxTextColourId,white);
        setColour(Slider::textBoxBackgroundColourId,base);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId,base);
        setColour(ComboBox::outlineColourId,Colour(0xff434c51));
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
        l->setColour(Label::backgroundColourId,base);
        l->setColour(Label::outlineColourId,Colours::transparentBlack);
        l->setColour(TextEditor::backgroundColourId,base);
        l->setColour(TextEditor::textColourId,white);
        l->setColour(TextEditor::highlightColourId,Colour(0xff486459));
        l->setFont(type(17,true));return l;
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& s) override {
        auto accent=s.findColour(Slider::rotarySliderFillColourId);
        const float cx=x+w*.5f,cy=y+h*.5f,r=jmin(w,h)*.5f-12;
        const float angle=start+(end-start)*pos;
        auto arc=[&](float a,float b,Colour col,float thickness){
            Path path;path.addCentredArc(cx,cy,r,r,0,a,b,true);
            g.setColour(col);g.strokePath(path,PathStrokeType(thickness,PathStrokeType::curved,PathStrokeType::rounded));
        };
        for(int j=0;j<=40;++j){
            float a=start+(end-start)*j/40;
            auto pt=[&](float radius){return Point<float>(cx+radius*std::sin(a),cy-radius*std::cos(a));};
            g.setColour(j%5==0?muted:Colour(0xff566066));
            g.drawLine(Line<float>(pt(r+5),pt(r+(j%5==0?11:8))),j%5==0?1.4f:1.f);
        }
        arc(start,end,Colour(0xff0d1012),5);
        float anchor=s.getMinimum()<0?(end+start)*.5f:start;
        arc(jmin(anchor,angle),jmax(anchor,angle),accent,3.6f);
        float radius=r-7;
        auto disk=[&](float k){return Rectangle<float>(cx-k,cy-k,2*k,2*k);};
        g.setColour(Colours::black.withAlpha(.48f));g.fillEllipse(disk(radius+1).translated(0,3));
        g.setGradientFill(ColourGradient(Colour(0xff687176),cx,cy-radius,Colour(0xff181b1d),cx,cy+radius,false));
        g.fillEllipse(disk(radius));
        g.setGradientFill(ColourGradient(Colour(0xff3d444a),cx,cy-radius,Colour(0xff181c21),cx,cy+radius,false));
        g.fillEllipse(disk(radius-2));
        g.setColour(Colour(0xff0e1316));g.drawEllipse(disk(radius-6),1.f);
        g.setColour(accent);
        g.drawLine(cx+std::sin(angle)*radius*.55f,cy-std::cos(angle)*radius*.55f,
                   cx+std::sin(angle)*(radius-4),cy-std::cos(angle)*(radius-4),3.5f);
        if(s.getName()=="pentode"||s.getName()=="triode"){
            float v=glow[s.getName()=="pentode"?0:1];
            float strength=brightness(v);
            auto col=lamp(v);
            if(strength>.0f){
                g.setGradientFill(ColourGradient(col.withAlpha(.46f*strength),cx,cy,col.withAlpha(0.f),cx+25,cy,true));
                g.fillEllipse(disk(25.f));
            }
            g.setColour(Colour(0xff111619));g.fillEllipse(disk(7.f));
            g.setColour(Colour(0xff50595c));g.drawEllipse(disk(7.f),1.f);
            g.setColour(Colour(0xff303739).interpolatedWith(col,strength>0.f?.36f+.64f*strength:0.f));
            g.fillEllipse(disk(5.f));
            if(strength>.0f){g.setColour(white.withAlpha(.6f*strength));g.fillEllipse(disk(2.3f));}
        }
    }
};
struct Knob final:ResetControl<Slider> {
    std::function<void()> changed;
    void valueChanged() override { if(changed)changed(); }
};
struct Editor final:AudioProcessorEditor,private Timer {
    TubeBox& processor;
    Knobs look;
    Knob knobs[4];
    ResetControl<ComboBox> os;
    Label satLabel;
    ResetControl<TextButton> bypass{"BYPASS"},balance{"BALANCE"},io{"I/O LINK"},autoGain{"AUTO GAIN"};
    std::unique_ptr<Tree::SliderAttachment> links[4];
    std::unique_ptr<Tree::ComboBoxAttachment> osLink;
    std::unique_ptr<Tree::ButtonAttachment> btn[4];
    TooltipWindow tooltips{this,450};
    float meter[2]{-80,-80},sat[3]{};
    unsigned displayed=0;
    int idle=0;
    const int cx[4]{106,307,509,710};
    bool adjusting=false;
    RangedAudioParameter* paired=nullptr;
    float fixedSum=100;
    RangedAudioParameter* param(int i){return processor.params.getParameter(i==1?"pentode":"triode");}
    void endPair(){
        if(paired){paired->endChangeGesture();paired=nullptr;}
    }
    void startPair(int i){
        endPair();
        if(!balance.getToggleState())return;
        fixedSum=float(knobs[1].getValue()+knobs[2].getValue());
        paired=param(3-i);
        paired->beginChangeGesture();
    }
    void edit(int i){
        if(adjusting || !balance.getToggleState())return;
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
            s.setColour(Slider::rotarySliderFillColourId,trim?mint:gold);
            s.setTextBoxStyle(Slider::TextBoxBelow,false,108,27);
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
        ResetControl<TextButton>* bs[]={&bypass,&balance,&io,&autoGain};
        const char* keys[]={"bypass","balance","iolink","autogain"};
        for(int i=0;i<4;++i){
            auto& b=*bs[i];b.parameter=proc.params.getParameter(keys[i]);addAndMakeVisible(b);b.setClickingTogglesState(true);
            b.setColour(TextButton::buttonColourId,surface);
            b.setColour(TextButton::buttonOnColourId,i<2?gold:mint);
            b.setColour(TextButton::textColourOffId,white);
            b.setColour(TextButton::textColourOnId,base);
            btn[i]=std::make_unique<Tree::ButtonAttachment>(proc.params,keys[i],b);
        }
        balance.setTooltip("Turn either tube knob to move the other in the opposite direction. Use Auto Gain for level matching.");
        io.setTooltip("Apply the inverse of Input after the tubes. Output remains a separate trim.");
        autoGain.setTooltip("Fixed gain based on Input, Pentode and Triode. Calibrated at -18 dBFS RMS. No audio tracking.");
        knobs[3].setTooltip("Final output trim after I/O Link and Auto Gain.");
        knobs[0].setTooltip("Input gain before both stages. Ctrl+click resets to 0 dB.");
        knobs[1].setTooltip("Pentode drive. The lamp shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        knobs[2].setTooltip("Triode drive. The lamp shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        satLabel.setText("SAT",dontSendNotification);
        satLabel.setFont(type(13,true));satLabel.setJustificationType(Justification::centredLeft);
        satLabel.setColour(Label::textColourId,muted);
        satLabel.setTooltip("Combined RMS change from both waveshapers relative to a linear path. Green below 1%, amber from 1%, coral from 5%. Includes peak compression. This is not a THD measurement.");
        addAndMakeVisible(satLabel);
        setSize(816,474);startTimerHz(30);
    }
    ~Editor() override {stopTimer();endPair();setLookAndFeel(nullptr);}
    void resized() override {
        for(int i=0;i<4;++i)knobs[i].setBounds(cx[i]-87,108,174,197);
        satLabel.setBounds(22,386,775,30);
        os.setBounds(600,18,79,30);bypass.setBounds(696,18,96,30);
        io.setBounds(25,336,110,31);balance.setBounds(342,336,132,31);autoGain.setBounds(586,336,116,31);
    }
    void timerCallback() override {
        for(int i=0;i<2;i++)meter[i]=jmax(meter[i]-1.3f,Decibels::gainToDecibels(processor.peaks[i].exchange(0),-80.f));
        const unsigned frame=processor.meterFrame.load(std::memory_order_acquire);
        const bool fresh=frame!=displayed;
        idle=fresh?0:idle+1;
        bool bypassed=processor.bp->load()>.5f;
        if(fresh||idle>3||bypassed){
            for(int j=0;j<3;++j){
                const float v=fresh?processor.saturation[j].load(std::memory_order_relaxed):0.f;
                sat[j]=bypassed?0.f:jmax(v,sat[j]*(fresh?.68f:.56f));
                if(sat[j]<.00031623f)sat[j]=0;
            }
            displayed=frame;
            for(int j=0;j<2;j++)if(look.glow[j]!=sat[j]){
                look.glow[j]=sat[j];knobs[j+1].repaint();
            }
        }
        repaint(0,324,816,150);
    }
    void paint(Graphics& g) override {
        g.fillAll(base);
        g.setGradientFill(ColourGradient(Colour(0xff282e33),0,65,Colour(0xff1c2125),0,325,false));
        g.fillRect(0,65,816,260);
        g.setColour(Colour(0xff3a4146));g.drawHorizontalLine(65,0,816);g.drawHorizontalLine(324,0,816);
        g.drawHorizontalLine(379,0,816);
        g.drawVerticalLine(207,88,302);g.drawVerticalLine(609,88,302);
        auto label=[&](String text,int x,int y,int w,int h,float size,Colour col,bool bold=true,Justification j=Justification::centred){
            g.setColour(col);g.setFont(type(size,bold));g.drawText(text,x,y,w,h,j);
        };
        for(int i=0;i<5;i++){
            float hh=(i==0||i==4?11:i==2?31:22);
            g.setColour(i==4?mint:gold);g.fillRoundedRectangle(23.f+i*5.6f,33-hh*.5f,3.2f,hh,1.6f);
        }
        label("TubeBox",61,10,155,43,31,white,true,Justification::centredLeft);
        label("1.3",171,20,40,29,14,muted); label("DundasDSP",222,20,103,29,15,mint);
        label("OVERSAMPLING",470,17,120,32,13,muted);
        const char* names[]={"INPUT","PENTODE","TRIODE","OUTPUT"};
        for(int i=0;i<4;i++){
            bool trim=i==0||i==3;
            label(names[i],cx[i]-78,77,156,30,18,white);
            label(trim?"-24":"0",cx[i]-69,247,39,21,13,muted,false);
            label(trim?"+24":"100",cx[i]+30,247,39,21,13,muted,false);
        }
        auto read=[&](bool enabled,float val,int left){
            String t=enabled?(val>=.05f?"+":String())+String(std::abs(val)<.05f?0.f:val,1)+" dB":String("Off");
            label(t,left,336,87,31,16,enabled?mint:muted,false);
        };
        read(io.getToggleState(),processor.linkReadout.load(),138);
        read(autoGain.getToggleState(),processor.autoReadout.load(),706);
        g.setColour(balance.getToggleState()?gold:Colour(0xff4b5459));
        g.drawLine(279,351,334,351,1.5f);g.drawLine(482,351,537,351,1.5f);
        g.drawLine(279,351,285,346,1.5f);g.drawLine(279,351,285,356,1.5f);
        g.drawLine(537,351,531,346,1.5f);g.drawLine(537,351,531,356,1.5f);
        float amount=brightness(sat[2]);
        for(int j=0;j<34;j++){
            float t=(j+.5f)/34.f;
            auto col=lamp(Decibels::decibelsToGain(-70.f+70.f*t));
            auto active=amount>j/34.f;
            g.setColour(active?col:Colour(0xff303a40));
            g.fillRoundedRectangle(88.f+j*18.2f,395.f,15.9f,12.f,2.f);
        }
        label(sat[2]>0?String(100*sat[2],sat[2]<.1f?2:1):String("--"),705,386,61,30,15,sat[2]>0?lamp(sat[2]):muted);
        label("%",760,386,45,30,13,muted);
        label("OUT",20,429,40,30,13,muted);
        for(int i=0;i<2;i++){
            int y=432+i*17;
            label(i?"R":"L",60,y-5,22,18,12,muted);
            for(int j=0;j<68;++j){
                float db=(j-60)*.75f;
                g.setColour(meter[i]>=db?(db>=0?Colour(0xfffe7e67):db>=-6?gold:mint):Colour(0xff303a40));
                g.fillRoundedRectangle(88.f+j*9.1f,float(y),7.f,8.f,1);
            }
            label(meter[i]<-60?"--":String(meter[i],1),710,y-6,50,19,14,meter[i]>0?gold:white);
        }
        label("dBFS",760,429,45,30,12,muted);
    }
};
}
AudioProcessorEditor* TubeBox::createEditor(){return new panel::Editor(*this);}
