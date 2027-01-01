#pragma once
namespace panel {
const Colour base(0xff0f131a),surface(0xff191f29),field(0xff222a36),line(0xff313c4b),
    white(0xffeef4f9),dim(0xffa4b2c4),muted(0xff6e8095),mint(0xff60e8c4),
    gold(0xffffb962),lilac(0xffba9dff),ice(0xff77bffc),salmon(0xffff827e),
    well(0xff0b0f14),ivory(0xfffff0cb);
constexpr int panelWidth=864,panelHeight=432;
static Font type(float size,bool bold=false) {
    return Font(FontOptions("Segoe UI",size,bold?Font::bold:Font::plain).withPointHeight(size));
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
    return salmon;
}
inline float brightness(float level){
    return jlimit(0.f,1.f,(Decibels::gainToDecibels(level)+70.f)/70.f);
}
static void powerIcon(Graphics& g,float x,float y,float r,Colour colour){
    Path p;
    p.addCentredArc(x,y+.08f*r,r,r,0,.65f,MathConstants<float>::twoPi-.65f,true);
    p.startNewSubPath(x,y-1.16f*r);p.lineTo(x,y-.1f*r);
    g.setColour(colour);
    g.strokePath(p,PathStrokeType(.29f*r,PathStrokeType::curved,PathStrokeType::rounded));
}

struct Knobs final:LookAndFeel_V4 {
    Label* createSliderTextBox(Slider& s) override {
        auto* l=new ResetControl<Label>();
        if(auto* k=dynamic_cast<ResetControl<Slider>*>(&s))l->parameter=k->parameter;
        l->setJustificationType(Justification::centred);
        l->setKeyboardType(TextInputTarget::decimalKeyboard);
        l->setColour(Label::textColourId,s.findColour(Slider::rotarySliderFillColourId));
        l->setColour(Label::backgroundColourId,Colours::transparentBlack);
        l->setColour(Label::outlineColourId,Colours::transparentBlack);
        l->setColour(TextEditor::backgroundColourId,base);
        l->setColour(TextEditor::textColourId,white);
        l->setColour(TextEditor::highlightColourId,Colour(0xff486459));
        l->setFont(type(15,true));return l;
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) override {
        const auto r=b.getLocalBounds().toFloat().reduced(1);
        const bool on=b.getToggleState(),focus=b.hasKeyboardFocus(true);
        if(b.getComponentID()=="bypass"){
            const auto c=r.getCentre();
            g.setColour(over?field:surface);g.fillEllipse(r.reduced(2));
            g.setColour(focus?white:line);g.drawEllipse(r.reduced(2),1);
            powerIcon(g,c.x,c.y,down?8.f:9.f,on?salmon:mint);
            return;
        }
        if(b.getComponentID()=="zero"){
            g.setColour(on?surface.interpolatedWith(mint,.12f):over?field:surface);
            g.fillRoundedRectangle(r,4);
            g.setColour(focus?white:on?mint.withAlpha(.6f):line);g.drawRoundedRectangle(r,4,1);
            g.setColour(on?mint:field);g.fillEllipse(15,12,8,8);
            g.setColour(on?mint:muted);g.drawEllipse(15,12,8,8,1);
            return;
        }
        g.setColour(well);g.fillRoundedRectangle(r.expanded(1),4);
        auto hi=on?Colour(0xff55412d):Colour(0xff363c46);
        auto lo=on?Colour(0xff312720):Colour(0xff20262e);
        if(over)hi=hi.brighter(.16f);
        if(down)std::swap(hi,lo);
        g.setGradientFill(ColourGradient(hi,0,0,lo,0,r.getBottom(),false));g.fillRoundedRectangle(r,3);
        g.setColour(focus?white:on?Colour(0xff9a6c3c):Colour(0xff414955));g.drawRoundedRectangle(r,3,1);
        g.setColour(on?Colour(0xff90663d):Colour(0xff585e65));
        g.drawHorizontalLine(2,4,r.getRight()-3);
        if(on){
            g.setColour(gold);g.fillRoundedRectangle(r.getWidth()*.36f,r.getBottom()-3,r.getWidth()*.28f,2,1);
        }
    }
    void drawButtonText(Graphics& g,TextButton& b,bool,bool) override {
        if(b.getComponentID()=="bypass")return;
        const bool zero=b.getComponentID()=="zero";
        g.setColour(zero?(b.getToggleState()?mint:dim):(b.getToggleState()?Colour(0xffffd69c):Colour(0xffcdd2db)));
        g.setFont(type(13,true));
        g.drawText(b.getButtonText(),b.getLocalBounds().withTrimmedLeft(zero?17:0),Justification::centred);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& s) override {
        const auto accent=s.findColour(Slider::rotarySliderFillColourId);
        const float cx=x+w*.5f,cy=y+h*.5f,r=jmin(w,h)*.5f-7;
        const float angle=start+(end-start)*pos;
        auto disk=[&](float k){return Rectangle<float>(cx-k*r,cy-k*r,2*k*r,2*k*r);};
        auto disc=[&](float k,uint32 hi,uint32 lo){
            g.setGradientFill(ColourGradient(Colour(hi),cx-r*.4f,cy-r,Colour(lo),cx+r*.4f,cy+r,false));
            g.fillEllipse(disk(k));
        };
        auto spoke=[&](float a,float from,float to,float width,Colour colour){
            Point<float> d{std::sin(a),-std::cos(a)},c{cx,cy};
            g.setColour(colour);g.drawLine(Line<float>(c+d*from,c+d*to),width);
        };
        auto arc=[&](float a,float b,Colour col,float thickness){
            if(std::abs(b-a)<.0001f)return;
            Path path;path.addCentredArc(cx,cy,r*.98f,r*.98f,0,a,b,true);
            g.setColour(col);g.strokePath(path,PathStrokeType(thickness,PathStrokeType::curved,PathStrokeType::rounded));
        };
        g.setColour(Colours::black.withAlpha(.48f));g.fillEllipse(disk(.96f).translated(0,r*.09f));
        disc(.924f,0xff0b0c0e,0xff3e4041);
        disc(.895f,0xff09090b,0xff030406);
        disc(.838f,0xff5d5f62,0xff161719);
        disc(.808f,0xff313337,0xff0a0b0d);
        disc(.764f,0xff717375,0xff060708);
        disc(.727f,0xff37393b,0xff18191b);
        g.setColour(Colours::black.withAlpha(.42f));g.drawEllipse(disk(.655f),.9f);
        g.setColour(white.withAlpha(.06f));g.drawEllipse(disk(.62f),.9f);
        spoke(angle,r*.164f,r*.855f,.165f*r,Colour(0xff0b0c0e));
        spoke(angle,r*.19f,r*.84f,.11f*r,ivory);
        for(int j=0;j<=12;++j)spoke(start+(end-start)*j/12,r+1,r+4,1.2f,ivory);
        arc(start,end,Colour(0xff454a4f),1.6f);
        float anchor=s.getMinimum()<0?(end+start)*.5f:start;
        arc(jmin(anchor,angle),jmax(anchor,angle),accent,1.32f+r*.035f);
        if(s.hasKeyboardFocus(true)){g.setColour(dim);g.drawEllipse(disk(1.12f),1);}
    }
};
struct Knob final:ResetControl<Slider> {
    std::function<void()> changed;
    void valueChanged() override { if(changed)changed(); }
};
struct PowerButton final:ResetControl<TextButton> {
    void paintButton(Graphics& g,bool over,bool down) override {
        auto tint=getToggleState()?findColour(buttonOnColourId):muted;
        if(over||hasKeyboardFocus(true)){
            g.setColour(line);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1),4,1);
        }
        powerIcon(g,15,15,down?5.f:6.f,tint);
        g.setFont(type(15,true));g.setColour(getToggleState()?white:dim);
        g.drawText(getButtonText(),28,0,getWidth()-28,30,Justification::centredLeft);
    }
};
// The three keys share one existing choice parameter. Switching to zero
// latency leaves the selected oversampling factor intact.
struct RateKeys final:Component {
    ResetControl<TextButton> keys[3];
    std::unique_ptr<ParameterAttachment> link;
    void attach(RangedAudioParameter& p){
        for(int i=0;i<3;++i){
            auto& k=keys[i];k.parameter=&p;
            k.setButtonText(i==0?String("Off"):String(1<<i)+String::charToString(0xd7));
            k.setName("Oversampling "+k.getButtonText());
            k.onClick=[this,i]{link->setValueAsCompleteGesture(float(i));};
            addAndMakeVisible(k);
            k.setBounds(i*54,0,50,32);
        }
        link=std::make_unique<ParameterAttachment>(p,[this](float v){
            for(int i=0;i<3;++i)keys[i].setToggleState(i==roundToInt(v),dontSendNotification);
        });
        link->sendInitialUpdate();
    }
    bool keyPressed(const KeyPress& key) override {
        if(!isEnabled())return false;
        const bool forward=key==KeyPress::rightKey || key==KeyPress::downKey;
        if(!forward && key!=KeyPress::leftKey && key!=KeyPress::upKey)return false;
        const int current=keys[0].getToggleState()?0:keys[1].getToggleState()?1:2;
        auto& next=keys[jlimit(0,2,current+(forward?1:-1))];
        next.onClick();
        if(isShowing())next.grabKeyboardFocus();
        return true;
    }
    void enable(bool enabled){setEnabled(enabled);setAlpha(enabled?1.f:.48f);}
};
struct Face final:Component {
    std::function<void(Graphics&)> draw;
    void paint(Graphics& g) override {draw(g);}
};
struct Editor final:AudioProcessorEditor,private Timer {
    TubeBox& processor;
    Knobs look;
    Face face;
    Knob knobs[4];
    RateKeys os;
    Label satLabel;
    PowerButton pentodePower,triodePower;
    ResetControl<TextButton> bypass{"Bypass"},balance{"Balance"},autoGain{"Auto Gain"},zero{"Zero Latency"},lift{"HF Lift"};
    std::unique_ptr<Tree::SliderAttachment> links[4];
    std::unique_ptr<Tree::ButtonAttachment> btn[7];
    TooltipWindow tooltips{this,450};
    float meter[2]{-80,-80},sat[3]{};
    unsigned displayed=0;
    bool lastBalance=false;
    int idle=0;
    const int cx[4]{89,270,468,649};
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
        setOpaque(true);
        face.draw=[this](Graphics& g){paintPanel(g);};
        face.setSize(panelWidth,panelHeight);
        addAndMakeVisible(face);
        const char* ids[]={"input","pentode","triode","output"};
        for(int i=0;i<4;i++){
            auto& s=knobs[i];
            bool trim=i==0||i==3;
            s.parameter=proc.params.getParameter(ids[i]);
            face.addAndMakeVisible(s);
            s.setName(ids[i]);s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            s.setRotaryParameters(3.927f,8.63938f,true);
            s.setColour(Slider::rotarySliderFillColourId,trim?mint:(i==1?gold:lilac));
            s.setTextBoxStyle(Slider::TextBoxBelow,false,110,26);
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
        os.attach(*proc.params.getParameter("oversampling"));
        face.addAndMakeVisible(os);
        pentodePower.setButtonText("Pentode");
        triodePower.setButtonText("Triode");
        bypass.setTooltip("Bypass TubeBox. Mint means active, red means bypassed.");
        ResetControl<TextButton>* bs[]={&bypass,&balance,&autoGain,&zero,&lift,&pentodePower,&triodePower};
        const char* keys[]={"bypass","balance","autogain","zero","hflift","pentodeOn","triodeOn"};
        for(int i=0;i<7;++i){
            auto& b=*bs[i];
            b.setName(b.getButtonText());b.setComponentID(keys[i]);
            b.parameter=proc.params.getParameter(keys[i]);
            face.addAndMakeVisible(b);b.setClickingTogglesState(true);
            btn[i]=std::make_unique<Tree::ButtonAttachment>(proc.params,keys[i],b);
        }
        pentodePower.setName("Pentode enabled");triodePower.setName("Triode enabled");
        pentodePower.setColour(TextButton::buttonOnColourId,gold);
        triodePower.setColour(TextButton::buttonOnColourId,lilac);
        pentodePower.setTooltip("Enable or bypass Pentode. Ctrl+click restores the stage.");
        triodePower.setTooltip("Enable or bypass Triode. Ctrl+click restores the stage.");
        pentodePower.onStateChange=triodePower.onStateChange=[this]{refreshStages();};
        refreshStages();
        zero.setTooltip("Minimum-phase 1x monitoring with no added delay. Change with transport stopped so the host can realign tracks.");
        zero.onStateChange=[this]{os.enable(!zero.getToggleState());};
        os.enable(!zero.getToggleState());
        balance.setTooltip("Move the tubes in opposite directions. Linking pauses while either stage is off.");
        autoGain.setTooltip("Fixed gain based on Input, Pentode and Triode. Calibrated at -18 dBFS RMS. No audio tracking.");
        knobs[3].setTooltip("Final output trim after Auto Gain.");
        knobs[0].setTooltip("Input gain before both stages. Ctrl+click resets to 0 dB.");
        knobs[1].setTooltip("Pentode drive. The stage meter shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        knobs[2].setTooltip("Triode drive. The stage meter shows how much this stage reshapes the signal. Ctrl+click resets to 50.");
        satLabel.setText("Saturation",dontSendNotification);
        satLabel.setFont(type(14,true));satLabel.setJustificationType(Justification::centredLeft);
        satLabel.setColour(Label::textColourId,white);
        satLabel.setTooltip("Shows the active stage alone, the combined RMS change with both stages on, or zero with both off. Includes peak compression. Green below 1%, amber from 1%, coral from 5%.");
        face.addAndMakeVisible(satLabel);
        displayed=processor.meterFrame.load(std::memory_order_acquire);
        for(auto& v:processor.peaks)v.store(0);
        processor.meterEpoch.fetch_add(1,std::memory_order_release);
        for(int i=0;i<4;++i){
            knobs[i].setBounds(cx[i]-64,117,128,137);
        }
        satLabel.setBounds(30,353,94,36);
        pentodePower.setBounds(220,87,100,30);triodePower.setBounds(426,87,84,30);
        zero.setBounds(560,20,146,32);
        os.setBounds(376,20,158,32);bypass.setBounds(766,12,48,48);
        autoGain.setBounds(33,287,112,30);balance.setBounds(313,287,112,30);lift.setBounds(593,287,112,30);
        setResizable(true,true);
        setResizeLimits(720,360,1728,864);
        getConstrainer()->setFixedAspectRatio(double(panelWidth)/panelHeight);
        setSize(panelWidth,panelHeight);
        startTimerHz(30);
    }
    ~Editor() override {stopTimer();processor.meterEpoch.fetch_add(1,std::memory_order_release);endPair();setLookAndFeel(nullptr);}
    void resized() override {
        const float scale=jmin(float(getWidth())/panelWidth,float(getHeight())/panelHeight);
        if(scale>0)face.setTransform(AffineTransform::scale(scale).translated(
            (getWidth()-panelWidth*scale)*.5f,(getHeight()-panelHeight*scale)*.5f));
    }
    void paint(Graphics& g) override {g.fillAll(base);}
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
                    else face.repaint(j==0?182:380,252,176,33);
                    sat[j]=next;
                }
            }
            displayed=frame;
        }
        if(masterChanged){
            face.repaint(16,343,706,57);
            face.repaint(732,80,116,320);
        }
        if(balance.getToggleState()!=lastBalance){
            lastBalance=balance.getToggleState();
            face.repaint(190,287,358,30);
        }
    }
    void paintPanel(Graphics& g){
        auto label=[&](String text,int x,int y,int w,int h,float size,Colour col,bool bold=true,Justification j=Justification::centred){
            g.setColour(col);g.setFont(type(size,bold));g.drawFittedText(text,x,y,w,h,j,1);
        };
        auto card=[&](int x,int y,int w,int h,Colour accent){
            Rectangle<float> r{float(x),float(y),float(w),float(h)};
            g.setColour(surface);g.fillRoundedRectangle(r,8);
            g.setColour(line);g.drawRoundedRectangle(r,8,1);
            g.setColour(accent);g.fillRoundedRectangle(r.getX()+12,r.getY()-1,r.getWidth()-24,2,1);
        };
        for(int i=0;i<3;++i){
            float y=28.f+i*8;
            Path wave;wave.startNewSubPath(21,y+3);wave.cubicTo(33,y-16,41,y+14,55,y-5);
            g.setColour(mint.withAlpha(i==1?1.f:.68f));
            g.strokePath(wave,PathStrokeType(3.3f,PathStrokeType::curved,PathStrokeType::rounded));
        }
        label("TubeBox",68,7,140,33,22,white,true,Justification::centredLeft);
        label("D U N D A S   D S P",69,37,140,20,10,dim,true,Justification::centredLeft);
        label("OVERSAMPLING",248,20,116,32,11.5f,dim);
        const bool p=pentodePower.getToggleState(),t=triodePower.getToggleState();
        card(16,80,146,252,mint);card(172,80,394,252,p?gold:muted);
        g.setColour(t?lilac:muted);g.fillRoundedRectangle(369,79,185,2,1);
        g.setColour(line);g.drawVerticalLine(369,96,278);
        card(576,80,146,252,mint);
        label("Input",16,87,146,30,15,white);
        label("Output",576,87,146,30,15,white);
        auto percent=[](float v){return String(100*v,v<.1f?2:1)+"%";};
        auto segments=[&](float x,float y,float width,float height,int n,float value,bool stage){
            const float step=width/n,lit=brightness(value)*n;
            for(int j=0;j<n;++j){
                auto col=line;
                if(j<lit)col=lamp(stage?value:Decibels::decibelsToGain(-70.f+70.f*(j+.5f)/n));
                g.setColour(col);
                g.fillRoundedRectangle(x+step*j,y,step-2,height,1);
            }
        };
        for(int i=0;i<2;++i){
            const bool on=i?t:p;
            int x=cx[i+1]-80;
            label(on?"Stage sat":"BYPASSED",x,255,90,18,11.5f,on?dim:muted,true,Justification::centredLeft);
            if(on)label(sat[i]>0?percent(sat[i]):"--",x+90,255,70,18,12,sat[i]>0?lamp(sat[i]):dim,true,Justification::centredRight);
            segments(float(x),275,162,5,27,on?sat[i]:0.f,true);
        }
        g.setColour(linkedStages()&&balance.getToggleState()?gold:line);
        for(int dir:{-1,1}){
            int tip=369+dir*99;
            g.drawLine(369+dir*64,302,tip,302,1.5f);
            g.drawLine(tip,302,tip-dir*5,297,1.5f);g.drawLine(tip,302,tip-dir*5,307,1.5f);
        }
        card(16,343,706,57,ice);
        segments(134,365,486,13,54,sat[2],false);
        label(sat[2]>0?percent(sat[2]):(!p&&!t?"0.00%":"--"),625,354,80,34,16,sat[2]>0?lamp(sat[2]):dim,true,Justification::centredRight);

        // One output rail with separate L/R readings from the existing peak taps.
        g.setColour(well);g.fillRoundedRectangle(732,80,116,320,8);
        g.setColour(line);g.drawRoundedRectangle(732,80,116,320,8,1);
        label("OUTPUT",732,86,116,22,13,white);
        constexpr float top=117.f,step=3.5f;
        for(int db=6;db>=-60;db-=6){
            int y=roundToInt(top+(6-db)*step);
            auto ink=db>=0?salmon:db>=-6?gold:dim;
            label(db>0?"+6":String(db),775,y-9,30,18,10.5f,ink);
            g.setColour(ink);g.drawHorizontalLine(y,770,775);g.drawHorizontalLine(y,805,810);
        }
        for(int ch=0;ch<2;++ch){
            float x=ch?815.f:745.f;
            float v=meter[ch];
            g.setColour(v>0?salmon:Colour(0xff352326));g.fillEllipse(x+6,94,8,8);
            for(int j=0;j<66;++j){
                const float y=top+(65-j)*step+.65f;
                const bool lit=v>j-60;
                auto col=j<48?Colour(0xffe1593f):j<60?Colour(0xfff4855a):Colour(0xffff4543);
                g.setColour(lit?col:col.withAlpha(.16f));g.fillRect(x,y,20.f,step-1.3f);
                if(lit){g.setColour(ivory.withAlpha(.38f));g.fillRect(x,y,20.f,.8f);}
            }
            label(ch?"R":"L",int(x)-14,351,48,15,10.5f,dim);
            label(v< -60?"--":String(v,1),int(x)-14,365,48,17,12,v>0?salmon:white);
        }
        label("dBFS",752,381,76,15,10.5f,dim);
        label("Drag to adjust. Ctrl-click or double-click a knob to reset. Click a value to edit.",20,403,660,25,12,dim,false,Justification::centredLeft);
        label("TubeBox   1.7.0",696,403,134,25,11.5f,muted,true,Justification::centredRight);
    }
};
}
AudioProcessorEditor* TubeBox::createEditor(){return new panel::Editor(*this);}
