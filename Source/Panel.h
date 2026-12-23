#pragma once
namespace panel {
const Colour base(0xff111316),surface(0xff333438),white(0xfff3eee0),muted(0xffbebbb1),
    line(0xff5a5954),gold(0xffe8b66e),copper(0xffe78f70),mint(0xff8ac9b3),
    well(0xff0d1011),track(0xff242a29);
constexpr int panelWidth=864,panelHeight=362;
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
        setColour(ComboBox::outlineColourId,Colour(0xff6a695f));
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
        l->setColour(Label::outlineColourId,Colour(0xff605e55));
        l->setColour(TextEditor::backgroundColourId,base);
        l->setColour(TextEditor::textColourId,white);
        l->setColour(TextEditor::highlightColourId,Colour(0xff486459));
        l->setFont(type(16,true));return l;
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) override {
        const auto r=b.getLocalBounds().toFloat().reduced(.5f);
        const bool active=b.getToggleState();
        const auto accent=b.findColour(TextButton::buttonOnColourId);
        g.setColour(Colour(0xff0b0d0f));g.fillRoundedRectangle(r,3);
        auto face=r.reduced(2);
        auto top=Colour(active?0xff30332f:0xff53544f).brighter(over?.08f:0.f);
        auto bottom=Colour(active?0xff171c18:0xff242722).brighter(down?.06f:0.f);
        g.setGradientFill(ColourGradient(top,0,face.getY(),bottom,0,face.getBottom(),false));
        g.fillRoundedRectangle(face,2);
        g.setColour(Colour(0xff76746b).withAlpha(.8f));g.drawRoundedRectangle(face,2,1);
        if(b.hasKeyboardFocus(true)){g.setColour(white);g.drawRoundedRectangle(r,3,1);}
        const float x=12.f,y=r.getCentreY();
        g.setColour(Colours::black);g.fillEllipse(x-5.5f,y-5.5f,11,11);
        g.setColour(Colour(0xff6c7066));g.drawEllipse(x-4.5f,y-4.5f,9,9,.7f);
        g.setColour(active?accent:Colour(0xff30382e));g.fillEllipse(x-3.7f,y-3.7f,7.4f,7.4f);
        if(active){
            g.setGradientFill(ColourGradient(accent.withAlpha(.26f),x,y,accent.withAlpha(0.f),x+12.f,y,true));
            g.fillEllipse(x-12,y-12,24,24);
            g.setColour(white.withAlpha(.65f));g.fillEllipse(x-1.5f,y-2.f,2.5f,2.5f);
        }
    }
    void drawButtonText(Graphics& g,TextButton& b,bool,bool) override {
        g.setColour(b.getToggleState()?b.findColour(TextButton::buttonOnColourId):white);
        g.setFont(type(12,true));
        g.drawFittedText(b.getButtonText(),b.getLocalBounds().withTrimmedLeft(19).withTrimmedRight(4),
                         Justification::centred,1);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& s) override {
        const auto accent=s.findColour(Slider::rotarySliderFillColourId);
        const float cx=x+w*.5f,cy=y+h*.5f,r=jmin(w,h)*.5f-13;
        const float angle=start+(end-start)*pos;
        auto pt=[cx,cy](float a,float radius){return Point<float>(cx+radius*std::sin(a),cy-radius*std::cos(a));};
        auto disk=[cx,cy](float k){return Rectangle<float>(cx-k,cy-k,2*k,2*k);};
        // Fine engraved calibration marks on the plate (not a software progress ring).
        for(int j=0;j<=20;++j){
            const float a=start+(end-start)*j/20;
            const bool major=j%5==0;
            g.setColour(major?Colour(0xffe5ded0):Colour(0xffa5a094));
            g.drawLine(Line<float>(pt(a,r+4),pt(a,r+(major?11:7))),major?1.5f:.85f);
        }
        const float shell=r-1, cap=shell-9;
        // Raised skirt, contact shadow and a knurled metal circumference.
        g.setColour(Colours::black.withAlpha(.55f));g.fillEllipse(disk(shell+2).translated(0,4));
        g.setGradientFill(ColourGradient(Colour(0xff565b5b),cx,cy-shell,Colour(0xff0e1112),cx,cy+shell,false));
        g.fillEllipse(disk(shell));
        g.setColour(Colour(0xff0b0d0e));g.drawEllipse(disk(shell),1.15f);
        for(int j=0;j<60;++j){
            const float a=angle+MathConstants<float>::twoPi*j/60;
            const float light=.5f+.5f*std::cos(a+.68f);
            g.setColour(Colour(0xff141718).interpolatedWith(Colour(0xff858b87),light*.72f));
            g.drawLine(Line<float>(pt(a,cap+1),pt(a,shell-1)),1.6f);
            g.setColour(Colour(0xff101314).withAlpha(.85f));
            g.drawLine(Line<float>(pt(a+.042f,cap),pt(a+.042f,shell-.8f)),.7f);
        }
        // The circular cap has a turned, brushed-aluminium finish and machined bevel.
        ColourGradient rim(Colour(0xffe3dfd0),cx-cap,cy-cap,Colour(0xff2e3635),cx+cap,cy+cap,false);
        rim.addColour(.42,Colour(0xff999c95));rim.addColour(.67,Colour(0xff555d5b));
        g.setGradientFill(rim);g.fillEllipse(disk(cap));
        const float face=cap-3;
        ColourGradient faceLight(Colour(0xffc4c4b8),cx-face*.6f,cy-face,Colour(0xff505955),cx+face*.7f,cy+face,false);
        faceLight.addColour(.4,Colour(0xff8c9189));faceLight.addColour(.72,Colour(0xff6d7771));
        g.setGradientFill(faceLight);g.fillEllipse(disk(face));
        // Faint concentric tool marks catch the upper light; no bitmap assets needed.
        for(float k=face-1.4f;k>2.f;k-=2.8f){
            g.setColour(Colours::black.withAlpha(.07f));g.drawEllipse(disk(k),.55f);
            g.setColour(white.withAlpha(.045f));g.drawEllipse(disk(k-.7f),.5f);
        }
        g.setColour(Colour(0xff3e4943));g.drawEllipse(disk(face),.8f);
        const auto p0=pt(angle,face*.28f),p1=pt(angle,face-2.5f);
        g.setColour(Colour(0xff181c19));g.drawLine(Line<float>(p0,p1),5.2f);
        g.setColour(white);g.drawLine(Line<float>(pt(angle,face*.38f),p1),2.1f);
        g.setColour(accent);g.fillEllipse(Rectangle<float>(5,5).withCentre(pt(angle,shell-3.5f)));
        if(s.hasKeyboardFocus(true)){g.setColour(white);g.drawEllipse(disk(shell+2),1.f);}
    }
};
struct Knob final:ResetControl<Slider> {
    std::function<void()> changed;
    void valueChanged() override { if(changed)changed(); }
};
struct Editor final:AudioProcessorEditor,private Timer {
    TubeBox& processor;
    Knobs look;
    Image faceplate;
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
    bool lastBalance=false,lastIo=false,lastAuto=false;
    float linkDb=0.f,autoDb=0.f;
    int idle=0;
    const int cx[4]{131,321,543,733};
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
            s.setColour(Slider::rotarySliderFillColourId,trim?mint:(i==1?gold:copper));
            s.setTextBoxStyle(Slider::TextBoxBelow,false,trim?88:96,24);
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
            b.setColour(TextButton::buttonOnColourId,i==0?copper:(i==1?gold:mint));
            b.setColour(TextButton::textColourOffId,white);
            b.setColour(TextButton::textColourOnId,base);
            btn[i]=std::make_unique<Tree::ButtonAttachment>(proc.params,keys[i],b);
        }
        balance.setTooltip("Turn either tube knob to move the other in the opposite direction. Use Auto Gain for level matching.");
        io.setTooltip("Apply the inverse of Input after the tubes. Output remains a separate trim.");
        autoGain.setTooltip("Fixed gain based on Input, Pentode and Triode. Calibrated at -18 dBFS RMS. No audio tracking.");
        knobs[3].setTooltip("Final output trim after I/O Link and Auto Gain.");
        knobs[0].setTooltip("Input gain before both stages. Ctrl+click resets to 0 dB.");
        knobs[1].setTooltip("Pentode drive. The stage meter shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        knobs[2].setTooltip("Triode drive. The stage meter shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        satLabel.setText("SATURATION",dontSendNotification);
        satLabel.setFont(type(12,true));satLabel.setJustificationType(Justification::centredLeft);
        satLabel.setColour(Label::textColourId,muted);
        satLabel.setTooltip("Combined RMS change from both waveshapers relative to a linear path. Green below 1%, amber from 1%, coral from 5%. Includes peak compression. This is not a THD measurement.");
        addAndMakeVisible(satLabel);
        faceplate=makeFaceplate();setSize(panelWidth,panelHeight);startTimerHz(30);
    }
    ~Editor() override {stopTimer();endPair();setLookAndFeel(nullptr);}
    void resized() override {
        for(int i=0;i<4;++i){
            const bool trim=i==0||i==3;
            knobs[i].setBounds(cx[i]-(trim?63:88),trim?91:77,trim?126:176,trim?142:176);
        }
        satLabel.setBounds(46,310,357,20);
        os.setBounds(620,18,75,27);bypass.setBounds(707,18,110,27);
        io.setBounds(67,278,128,27);balance.setBounds(368,278,128,27);autoGain.setBounds(669,278,128,27);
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
                float next=bypassed?0.f:jmax(v,sat[j]*(fresh?.68f:.56f));
                if(next<.00031623f)next=0;
                if(next!=sat[j]){
                    if(j==2)masterChanged=true;
                    else repaint(j==0?235:457,252,172,25);
                    sat[j]=next;
                }
            }
            displayed=frame;
        }
        if(masterChanged)repaint(40,309,784,46);
        const bool linked=io.getToggleState(),automatic=autoGain.getToggleState();
        const float link=processor.linkReadout.load(),gain=processor.autoReadout.load();
        if(linked!=lastIo||(linked&&link!=linkDb))repaint(67,248,128,22);
        if(automatic!=lastAuto||(automatic&&gain!=autoDb))repaint(669,248,128,22);
        lastIo=linked;lastAuto=automatic;linkDb=link;autoDb=gain;
        if(balance.getToggleState()!=lastBalance){
            lastBalance=balance.getToggleState();
            repaint(302,278,66,27);repaint(496,278,66,27);
        }
    }
    static Image makeFaceplate(){
        Image img(Image::RGB,panelWidth,panelHeight,true);
        Graphics g(img);g.fillAll(base);
        // Brushed anodised panel: an inset 19-inch-style chassis with separate mounting ears.
        ColourGradient metal(Colour(0xff4a4944),0,3,Colour(0xff252924),0,panelHeight-3,false);
        metal.addColour(.45,Colour(0xff383c36));metal.addColour(.75,Colour(0xff2c322c));
        g.setGradientFill(metal);g.fillRect(29,3,panelWidth-58,panelHeight-6);
        Random grain(0x54554245);
        for(int y=5;y<panelHeight-5;y++){
            g.setColour((grain.nextBool()?Colours::black:Colours::white).withAlpha(.008f+.024f*grain.nextFloat()));
            const int start=30+grain.nextInt(panelWidth-80);
            const int end=jmin(panelWidth-30,start+40+grain.nextInt(panelWidth-60));
            g.drawHorizontalLine(y,float(start),float(end));
        }
        g.setColour(Colour(0xff77776c));g.drawHorizontalLine(3,29,panelWidth-29);
        g.setColour(Colour(0xff0d1110));g.drawHorizontalLine(panelHeight-4,29,panelWidth-29);
        for(int x:{0,panelWidth-29}){
            ColourGradient ear(Colour(0xff2d3030),x,0,Colour(0xff141817),x+29,0,false);
            g.setGradientFill(ear);g.fillRect(x,0,29,panelHeight);
            g.setColour(Colour(0xff080a09));g.drawVerticalLine(x==0?28:x,0,panelHeight);
            for(int y:{20,panelHeight-21}){
                const auto cx=float(x+14);
                g.setColour(Colour(0xff060807));g.fillRoundedRectangle(cx-10,float(y-6),20,12,6);
                g.setColour(Colour(0xff61635d));g.drawRoundedRectangle(cx-10,float(y-6),20,12,6,.8f);
                g.setGradientFill(ColourGradient(Colour(0xffb9b9aa),cx-4,float(y-4),Colour(0xff313833),cx+4,float(y+4),false));
                g.fillEllipse(cx-5.2f,float(y)-5.2f,10.4f,10.4f);
                g.setColour(Colour(0xff151a16));g.drawLine(cx-2.8f,float(y+2),cx+2.8f,float(y-2),1.8f);
            }
        }
        // Engraved horizontal rules and recessed stereo meter modules.
        g.setColour(Colour(0xff181d18));g.drawHorizontalLine(52,43,panelWidth-43);
        g.setColour(Colour(0xff696a5e));g.drawHorizontalLine(53,43,panelWidth-43);
        for(int x:{214,432,650}){
            g.setColour(Colour(0xff1a201b));g.drawVerticalLine(x,62,273);
            g.setColour(Colour(0xff596055).withAlpha(.6f));g.drawVerticalLine(x+1,62,273);
        }
        for(auto r:{Rectangle<float>(40,309,371,46),Rectangle<float>(419,309,405,46)}){
            g.setColour(Colour(0xff090d0b));g.fillRoundedRectangle(r,3);
            g.setColour(Colour(0xff77796f));g.drawRoundedRectangle(r,3,1);
            g.setColour(Colour(0xff202722));g.drawRoundedRectangle(r.reduced(1.5f),2,1);
        }
        return img;
    }
    void paint(Graphics& g) override {
        g.drawImageAt(faceplate,0,0);
        auto label=[&](String text,int x,int y,int w,int h,float size,Colour col,bool bold=true,Justification j=Justification::centred){
            g.setFont(type(size,bold));
            g.setColour(Colours::black.withAlpha(.65f));g.drawFittedText(text,x,y+1,w,h,j,1);
            g.setColour(col);g.drawFittedText(text,x,y,w,h,j,1);
        };
        for(int i=0;i<5;i++){
            float hh=(i==0||i==4?8:i==2?22:15);
            g.setColour(i==4?mint:gold);g.fillRect(46.f+i*4.8f,27-hh*.5f,2.7f,hh);
        }
        label("TubeBox",76,4,150,34,30,white,true,Justification::centredLeft);
        label("DUNDASDSP   /   TWO-STAGE SATURATION",77,34,324,14,10,muted,true,Justification::centredLeft);
        label("OVERSAMPLING",507,18,105,27,11,white,true,Justification::centredRight);
        label("INPUT",67,60,128,21,15,white);
        label("PENTODE",235,57,172,25,20,white);
        label("TRIODE",457,57,172,25,20,white);
        label("OUTPUT",669,60,128,21,15,white);
        for(int i=0;i<4;i++){
            const bool trim=i==0||i==3;
            const int dx=trim?58:70,y=trim?192:211;
            label(trim?"-24":"0",cx[i]-dx,y,30,16,11,muted,false);
            label(trim?"+24":"100",cx[i]+dx-30,y,30,16,11,muted,false);
        }
        auto read=[&](bool enabled,float val,int left){
            String t=enabled?(val>=.05f?"+":String())+String(std::abs(val)<.05f?0.f:val,1)+" dB":String("Off");
            label(t,left,248,128,22,14,enabled?mint:muted,true);
        };
        read(io.getToggleState(),linkDb,67);read(autoGain.getToggleState(),autoDb,669);
        // Recessed LED segments mimic outboard metering without changing the RMS-change law.
        auto stage=[&](int x,float v){
            const auto col=v>0.f?lamp(v):muted;
            label("STAGE SAT",x,252,82,17,11,muted,true,Justification::centredLeft);
            label(v>0.f?String(100*v,v<.1f?2:1)+"%":"--",x+112,252,60,17,13,col,true,Justification::centredRight);
            const float amount=brightness(v);
            g.setColour(well);g.fillRoundedRectangle(float(x+4),270,164,7,2);
            for(int j=0;j<20;j++){
                g.setColour(amount>j/20.f?col:track);
                g.fillRoundedRectangle(float(x+5)+j*8.1f,271,6.5f,5,1);
            }
        };
        stage(235,sat[0]);stage(457,sat[1]);
        const auto linkColour=balance.getToggleState()?gold:Colour(0xff9d9d8f);
        g.setColour(linkColour);g.drawLine(302,292,360,292,1.2f);g.drawLine(504,292,562,292,1.2f);
        g.drawLine(302,292,308,287,1.2f);g.drawLine(302,292,308,297,1.2f);
        g.drawLine(562,292,556,287,1.2f);g.drawLine(562,292,556,297,1.2f);
        const float amount=brightness(sat[2]);
        label(sat[2]>0?String(100*sat[2],sat[2]<.1f?2:1)+"%":"--",312,310,91,20,14,sat[2]>0?lamp(sat[2]):muted,true,Justification::centredRight);
        for(int j=0;j<34;j++){
            const float t=(j+.5f)/34.f;
            auto col=lamp(Decibels::decibelsToGain(-70.f+70.f*t));
            g.setColour(amount>j/34.f?col:track);
            g.fillRoundedRectangle(48.f+j*10.4f,334.f,8.8f,11.f,1.2f);
        }
        label("OUTPUT",427,309,100,15,11,muted,true,Justification::centredLeft);
        label("dBFS",772,309,43,15,10,muted,false,Justification::centredRight);
        for(int i=0;i<2;i++){
            const int y=326+i*14;
            label(i?"R":"L",427,y-4,17,15,10,muted);
            for(int j=0;j<68;++j){
                const float db=(j-60)*.75f;
                g.setColour(meter[i]>=db?(db>=0?copper:db>=-6?gold:mint):track);
                g.fillRoundedRectangle(448.f+j*4.55f,float(y),3.5f,8.f,.7f);
            }
            label(meter[i]<-60?"--":String(meter[i],1),762,y-4,53,15,12,meter[i]>0?copper:white,true,Justification::centredRight);
        }
    }
};
}
AudioProcessorEditor* TubeBox::createEditor(){return new panel::Editor(*this);}
