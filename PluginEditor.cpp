#include "PluginEditor.h"
using namespace juce;
NoiseCraftEditor::Theme::Theme(){ setColour(Slider::textBoxTextColourId,Colour(0xffe9e6f4)); setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack); setColour(ComboBox::backgroundColourId,Colour(0xff252733)); setColour(ComboBox::textColourId,Colour(0xffeeeafa)); setColour(ToggleButton::textColourId,Colour(0xffeeeafa)); setColour(ToggleButton::tickColourId,Colour(0xffbfb1e3)); }
void NoiseCraftEditor::Theme::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider&) { float d=(float)jmin(w,h)-12, cx=(float)x+w*0.5f, cy=(float)y+h*0.5f, r=d*0.5f; Rectangle<float> circle(cx-r,cy-r,d,d); g.setColour(Colour(0xff22242e)); g.fillEllipse(circle); Path track; track.addCentredArc(cx,cy,r-3,r-3,0,start,end,true); g.setColour(Colour(0xff51505f)); g.strokePath(track,PathStrokeType(6,PathStrokeType::curved,PathStrokeType::rounded)); Path active; active.addCentredArc(cx,cy,r-3,r-3,0,start,start+pos*(end-start),true); g.setColour(Colour(0xffbcb0df)); g.strokePath(active,PathStrokeType(6,PathStrokeType::curved,PathStrokeType::rounded)); float a=start+pos*(end-start); g.drawLine(cx,cy,cx+std::sin(a)*r*0.66f,cy-std::cos(a)*r*0.66f,2); }
NoiseCraftEditor::NoiseCraftEditor(NoiseCraftProcessor& p):AudioProcessorEditor(p),processor(p){ setLookAndFeel(&theme);
 type.addItemList({"White Noise","Pink Noise","Brown Noise"},1); mode.addItemList({"Continuous","MIDI","Continuous + MIDI"},1); for(int n=0;n<128;++n) continuousNote.addItem(MidiMessage::getMidiNoteName(n,true,true,4),n+1); addAndMakeVisible(continuousNote); noteLabel.setText("Note",dontSendNotification); noteLabel.setJustificationType(Justification::centredRight); addAndMakeVisible(noteLabel); continuousNote.setTooltip("Sets the filter tracking note for continuous noise. C4 is neutral."); mode.setTooltip("Choose continuous noise, MIDI notes, or both layers."); noteAttachment=std::make_unique<ComboAttachment>(p.state,"continuousNote",continuousNote); addAndMakeVisible(type); addAndMakeVisible(mode); typeAttachment=std::make_unique<ComboAttachment>(p.state,"type",type); modeAttachment=std::make_unique<ComboAttachment>(p.state,"mode",mode);
 addKnob("level","Level"," dB"); addKnob("tone","Tone"); addKnob("stereo","Stereo"); addKnob("pan","Pan"); addKnob("cutoff","Cutoff"," Hz"); addKnob("reverbMix","Reverb Mix"); addKnob("rate","LFO Rate"," Hz"); addKnob("depth","LFO Depth"); addKnob("attack","Attack"," s"); addKnob("decay","Decay"," s"); addKnob("sustain","Sustain"); addKnob("release","Release"," s");
 addToggle("filterOn","Filter"); addToggle("reverbOn","Reverb"); addToggle("lfoOn","LFO"); addAndMakeVisible(waveform); addAndMakeVisible(spectrum); waveform.setClickingTogglesState(false); spectrum.setClickingTogglesState(false); waveform.setToggleState(true,dontSendNotification); waveform.onClick=[this]{showSpectrum=false; waveform.setToggleState(true,dontSendNotification); spectrum.setToggleState(false,dontSendNotification); repaint(graph);}; spectrum.onClick=[this]{showSpectrum=true; waveform.setToggleState(false,dontSendNotification); spectrum.setToggleState(true,dontSendNotification); repaint(graph);}; setSize(1100,760); setResizable(true,true); setResizeLimits(900,700,1500,1100); startTimerHz(30); }
NoiseCraftEditor::~NoiseCraftEditor(){stopTimer(); setLookAndFeel(nullptr);}
void NoiseCraftEditor::addKnob(const char* id,const char* title,const char* suffix){auto k=std::make_unique<Knob>(); k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,86,20); k->slider.setTextValueSuffix(suffix); k->label.setText(title,dontSendNotification); k->label.setJustificationType(Justification::centred); k->label.setColour(Label::textColourId,Colour(0xffeeebf7)); addAndMakeVisible(k->slider); addAndMakeVisible(k->label); k->attachment=std::make_unique<SliderAttachment>(processor.state,id,k->slider); if(auto* param=processor.state.getParameter(id)) k->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue())); k->slider.setTooltip(String(title) + " - double-click to reset"); knobs.push_back(std::move(k)); }
void NoiseCraftEditor::addToggle(const char* id,const char* title){auto t=std::make_unique<Toggle>(); t->button.setButtonText(title); t->button.setTooltip(String("Enable ") + title); addAndMakeVisible(t->button); t->attachment=std::make_unique<ButtonAttachment>(processor.state,id,t->button); toggles.push_back(std::move(t));}
void NoiseCraftEditor::timerCallback(){
 const int selectedMode=mode.getSelectedId()-1;
 const bool filterEnabled=toggles[0]->button.getToggleState();
 continuousNote.setEnabled(selectedMode!=1 && filterEnabled);
 noteLabel.setEnabled(selectedMode!=1 && filterEnabled);
 const bool reverbEnabled=toggles[1]->button.getToggleState();
 const bool lfoEnabled=toggles[2]->button.getToggleState() && filterEnabled;
 auto enableKnob=[this](int i,bool enabled){knobs[(size_t)i]->slider.setEnabled(enabled); knobs[(size_t)i]->label.setEnabled(enabled);};
 enableKnob(1,filterEnabled); enableKnob(4,filterEnabled); enableKnob(5,reverbEnabled);
 toggles[2]->button.setEnabled(filterEnabled);
 enableKnob(6,lfoEnabled); enableKnob(7,lfoEnabled);
 for(int i=8;i<12;++i) enableKnob(i,selectedMode!=0);
 repaint(graph);
}
void NoiseCraftEditor::resized(){
 auto r=getLocalBounds().reduced(20);
 auto header=r.removeFromTop(72);
 type.setBounds(header.removeFromRight(170).reduced(4,18));
 mode.setBounds(header.removeFromRight(190).reduced(4,18));
 continuousNote.setBounds(header.removeFromRight(95).reduced(4,18)); noteLabel.setBounds(header.removeFromRight(48).reduced(2,18));
 r.removeFromTop(8);
 auto upper=r.removeFromTop(jmax(180, getHeight()*26/100));
 effectsCard=upper.removeFromRight(upper.getWidth()*38/100);
 upper.removeFromRight(10); mainCard=upper;
 auto placeKnob=[this](int index, Rectangle<int> bounds) {
  bounds=bounds.reduced(3,0);
  knobs[(size_t)index]->label.setBounds(bounds.removeFromTop(23));
  knobs[(size_t)index]->slider.setBounds(bounds);
 };
 auto main=mainCard.reduced(14); main.removeFromTop(32);
 int mainWidth=main.getWidth()/3;
 for(int i=0;i<3;++i) placeKnob(i, i==2 ? main : main.removeFromLeft(mainWidth));
 auto effects=effectsCard.reduced(14); effects.removeFromTop(31);
 auto filter=effects.removeFromLeft(effects.getWidth()/2);
 auto reverb=effects;
 toggles[0]->button.setBounds(filter.removeFromTop(26));
 placeKnob(4,filter);
 toggles[1]->button.setBounds(reverb.removeFromTop(26));
 placeKnob(5,reverb);
 r.removeFromTop(10);
 auto bottomHeight=jmax(220,getHeight()*30/100);
 auto middle=r.removeFromTop(jmax(120,r.getHeight()-bottomHeight-10)); graphCard=middle;
 auto graphInner=graphCard.reduced(10); auto tabs=graphInner.removeFromTop(34);
 waveform.setBounds(tabs.removeFromLeft(110)); spectrum.setBounds(tabs.removeFromLeft(110));
 graph=graphInner.reduced(2,4);
 r.removeFromTop(10);
 auto bottom=r;
 modulationCard=bottom.removeFromLeft(bottom.getWidth()*29/100); bottom.removeFromLeft(10);
 outputCard=bottom.removeFromLeft(bottom.getWidth()*25/100); bottom.removeFromLeft(10); envelopeCard=bottom;
 auto mod=modulationCard.reduced(12); mod.removeFromTop(32);
 toggles[2]->button.setBounds(mod.removeFromLeft(65).removeFromTop(32));
 auto modWidth=mod.getWidth()/2; placeKnob(6,mod.removeFromLeft(modWidth)); placeKnob(7,mod);
 auto output=outputCard.reduced(12); output.removeFromTop(32); placeKnob(3,output);
 auto envelope=envelopeCard.reduced(12); envelope.removeFromTop(32);
 int envWidth=envelope.getWidth()/4;
 for(int i=8;i<12;++i) placeKnob(i,i==11 ? envelope : envelope.removeFromLeft(envWidth));
}
void NoiseCraftEditor::paint(Graphics& g){
 g.fillAll(Colour(0xff1d1f29));
 g.setColour(Colour(0xfff0edf9)); g.setFont(FontOptions(28.0f,Font::bold));
 g.drawText("NoiseCraft",26,19,300,36,Justification::centredLeft);
 g.setFont(FontOptions(13.0f)); g.setColour(Colour(0xffa9a4ba));
 g.drawText("NOISE GENERATOR  /  VST3",28,53,280,20,Justification::centredLeft);
 auto card=[&g](Rectangle<int> bounds, const char* title){
  g.setColour(Colour(0xff2b2d39)); g.fillRoundedRectangle(bounds.toFloat(),8.0f);
  g.setColour(Colour(0xffeeeaf7)); g.setFont(FontOptions(17.0f,Font::bold));
  g.drawText(title,bounds.reduced(14).removeFromTop(24),Justification::centredLeft);
 };
 card(mainCard,"Main Controls"); card(effectsCard,"Effects");
 card(modulationCard,"Modulation"); card(outputCard,"Output"); card(envelopeCard,"MIDI Envelope");
 g.setColour(Colour(0xff252733)); g.fillRoundedRectangle(graphCard.toFloat(),8.0f);
 g.setColour(Colour(0xff444451));
 for(int i=1;i<5;++i){float y=(float)graph.getY()+graph.getHeight()*i/5.0f;g.drawHorizontalLine((int)y,(float)graph.getX(),(float)graph.getRight());}
 std::array<float,4096> data{}; int pos=processor.visualPos.load(std::memory_order_acquire); for(int i=0;i<2048;++i)data[(size_t)i]=processor.visual[(size_t)((pos+i)%2048)].load(std::memory_order_relaxed);
 Path path; auto area=graph.toFloat().reduced(8); if(showSpectrum){ window.multiplyWithWindowingTable(data.data(),2048); fft.performFrequencyOnlyForwardTransform(data.data()); for(int x=0;x<(int)area.getWidth();++x){float t=(float)x/area.getWidth(); int bin=jlimit(1,1023,(int)std::pow(1023.0f,t)); float db=Decibels::gainToDecibels(data[(size_t)bin]/512.0f,-80.0f); float y=area.getBottom()-jlimit(0.0f,1.0f,(db+80)/80)*area.getHeight(); if(x==0)path.startNewSubPath(area.getX()+x,y);else path.lineTo(area.getX()+x,y);} } else {for(int x=0;x<(int)area.getWidth();++x){int i=jlimit(0,2047,(int)(x*2048.0f/area.getWidth())); float y=area.getCentreY()-jlimit(-1.0f,1.0f,data[(size_t)i])*area.getHeight()*0.48f; if(x==0)path.startNewSubPath(area.getX()+x,y);else path.lineTo(area.getX()+x,y);}} g.setColour(Colour(0xffc6b8ed)); g.strokePath(path,PathStrokeType(1.5f)); }
