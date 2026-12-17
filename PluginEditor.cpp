#include "PluginEditor.h"
using namespace juce;
NoiseCraftEditor::Theme::Theme(){
 setColour(Slider::textBoxTextColourId,Colour(0xffdcecf2)); setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
 setColour(Slider::trackColourId,Colour(0xff66e2cb)); setColour(Slider::thumbColourId,Colour(0xffb7fff0));
 setColour(ComboBox::backgroundColourId,Colour(0xff182731)); setColour(ComboBox::outlineColourId,Colour(0xff304651)); setColour(ComboBox::textColourId,Colour(0xffe4eff1));
 setColour(PopupMenu::backgroundColourId,Colour(0xff182731)); setColour(PopupMenu::textColourId,Colour(0xffe4eff1));
 setColour(ToggleButton::textColourId,Colour(0xffdce8ed)); setColour(ToggleButton::tickColourId,Colour(0xff70e5c8));
 setColour(TextButton::buttonColourId,Colour(0xff1c2c36)); setColour(TextButton::buttonOnColourId,Colour(0xff287f75));
 setColour(TextButton::textColourOffId,Colour(0xff9cb0bc)); setColour(TextButton::textColourOnId,Colours::white);
}
void NoiseCraftEditor::Theme::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& slider) {
 const float d=jmax(4.0f,(float)jmin(w,h)-14.0f), cx=(float)x+w*0.5f, cy=(float)y+h*0.5f, r=d*0.5f;
 Rectangle<float> circle(cx-r,cy-r,d,d);
 g.setColour(Colour(0xff0d1920)); g.fillEllipse(circle);
 g.setColour(Colour(0xff314853)); g.drawEllipse(circle,1.0f);
 Path track; track.addCentredArc(cx,cy,r-4,r-4,0,start,end,true); g.setColour(Colour(0xff30444c)); g.strokePath(track,PathStrokeType(4,PathStrokeType::curved,PathStrokeType::rounded));
 Path active; active.addCentredArc(cx,cy,r-4,r-4,0,start,start+pos*(end-start),true); g.setColour(Colour(0xff70e5c8).withAlpha(slider.isEnabled()?1.0f:0.3f)); g.strokePath(active,PathStrokeType(4,PathStrokeType::curved,PathStrokeType::rounded));
 const float angle=start+pos*(end-start); g.setColour(Colour(0xffd5fff5)); g.drawLine(cx,cy,cx+std::sin(angle)*r*0.62f,cy-std::cos(angle)*r*0.62f,2);
}
NoiseCraftEditor::NoiseCraftEditor(NoiseCraftProcessor& p):AudioProcessorEditor(p),processor(p){ setLookAndFeel(&theme);
 addAndMakeVisible(telegramLink); addAndMakeVisible(websiteLink);
 telegramLink.setColour(HyperlinkButton::textColourId,Colour(0xff73e6cd)); websiteLink.setColour(HyperlinkButton::textColourId,Colour(0xff73e6cd));
 telegramLink.setTooltip("Open t.me/cherdakmd in your browser"); websiteLink.setTooltip("Open chrdk.space in your browser");
 type.addItemList({"White Noise","Pink Noise","Brown Noise"},1); mode.addItemList({"Continuous","MIDI","Continuous + MIDI"},1); for(int n=0;n<128;++n) continuousNote.addItem(MidiMessage::getMidiNoteName(n,true,true,4),n+1); addAndMakeVisible(continuousNote); noteLabel.setText("Note",dontSendNotification); noteLabel.setJustificationType(Justification::centredRight); addAndMakeVisible(noteLabel); continuousNote.setTooltip("Sets the filter tracking note for continuous noise. C4 is neutral."); mode.setTooltip("Choose continuous noise, MIDI notes, or both layers."); noteAttachment=std::make_unique<ComboAttachment>(p.state,"continuousNote",continuousNote); addAndMakeVisible(type); addAndMakeVisible(mode); typeAttachment=std::make_unique<ComboAttachment>(p.state,"type",type); modeAttachment=std::make_unique<ComboAttachment>(p.state,"mode",mode);
 addKnob("level","Level"," dB"); addKnob("tone","Tone"); addKnob("stereo","Stereo"); addKnob("pan","Pan"); addKnob("cutoff","Cutoff"," Hz"); addKnob("reverbMix","Reverb Mix"); addKnob("rate","LFO Rate"," Hz"); addKnob("depth","LFO Depth"); addKnob("attack","Attack"," s"); addKnob("decay","Decay"," s"); addKnob("sustain","Sustain"); addKnob("release","Release"," s"); addKnob("delayTime","Time"," ms"); addKnob("delayMix","Mix");
 addKnob("synthLevel","Synth dB"," dB");
 for(int n=1;n<=3;++n){ auto id=String(n); addKnob(("oscTune"+id).toRawUTF8(),"Tune"," st"); addKnob(("oscLevel"+id).toRawUTF8(),"Level"); auto& box=oscWaves[(size_t)(n-1)]; box.addItemList({"Sine","Saw","Square","Triangle"},1); box.setTooltip("Oscillator " + id + " waveform"); addAndMakeVisible(box); oscAttachments[(size_t)(n-1)]=std::make_unique<ComboAttachment>(p.state,"oscWave"+id,box); }
 addKnob("reverbSize","Room Size"); addKnob("reverbDamping","Damping"); addKnob("delayFeedback","Feedback"); addKnob("generatorInterval","Interval"," s"); addKnob("bassLevel","Bass dB"," dB"); addKnob("shimmerMix","Shimmer Mix");
 addKnob("generatorLength","Length"); addKnob("generatorSlide","Slide"," s"); knobs[28]->slider.setTooltip("Auto Notes glide in seconds. Above zero, consecutive generated notes are held legato; Density can still create rests."); addKnob("generatorDensity","Density"); addKnob("generatorRandom","Random"); addKnob("generatorSeed","Seed");
 addKnob("synthFilterCutoff","Cutoff"," Hz"); addKnob("synthFilterResonance","Resonance"); addKnob("synthFilterAmount","Env Amt");
 addKnob("synthFilterAttack","Attack"," s"); addKnob("synthFilterDecay","Decay"," s"); addKnob("synthFilterSustain","Sustain"); addKnob("synthFilterRelease","Release"," s");
 for(int n=1;n<=2;++n){ const auto id=String(n); addKnob(("modRate"+id).toRawUTF8(),"Rate"," Hz"); addKnob(("modDepth"+id).toRawUTF8(),"Depth");
  auto& box=modDestinations[(size_t)(n-1)]; box.addItemList({"Filter Cutoff","Amplitude","Pan"},1);
  box.setTooltip("Filter destination requires S-Filter to be enabled. LFO affects synth only."); addAndMakeVisible(box);
  modAttachments[(size_t)(n-1)]=std::make_unique<ComboAttachment>(p.state,"modDest"+id,box);
 }
 addAndMakeVisible(synthLfoTab); addAndMakeVisible(oscExtraTab);
 addAndMakeVisible(manualMono); addAndMakeVisible(manualGlide); addAndMakeVisible(manualGlideLabel);
 manualMono.setTooltip("Monophonic legato per MIDI channel. Overlap notes to glide; last held note has priority.");
 manualMonoAttachment=std::make_unique<ButtonAttachment>(p.state,"manualMono",manualMono);
 manualGlideLabel.setText("Glide",dontSendNotification); manualGlideLabel.setColour(Label::textColourId,Colour(0xffdce6f2));
 manualGlide.setSliderStyle(Slider::LinearHorizontal); manualGlide.setTextBoxStyle(Slider::TextBoxRight,false,60,22); manualGlide.setTextValueSuffix(" s");
 manualGlide.setTooltip("MIDI legato glide time. Overlap notes in the piano roll."); manualGlide.setDoubleClickReturnValue(true,0.3);
 manualGlideAttachment=std::make_unique<SliderAttachment>(p.state,"manualGlide",manualGlide);
 pitchBendRangeLabel.setText("Pitch Bend Range",dontSendNotification); pitchBendRangeLabel.setColour(Label::textColourId,Colour(0xffc9d9df));
 pitchBendRange.setSliderStyle(Slider::LinearHorizontal); pitchBendRange.setTextBoxStyle(Slider::TextBoxRight,false,60,22);
 pitchBendRange.setTextValueSuffix(" st"); pitchBendRange.setTooltip("Maximum MIDI pitch bend in semitones, up to two octaves. Double-click to reset.");
 pitchBendRangeAttachment=std::make_unique<SliderAttachment>(p.state,"pitchBendRange",pitchBendRange);
 pitchBendRange.setDoubleClickReturnValue(true,2); addAndMakeVisible(pitchBendRange); addAndMakeVisible(pitchBendRangeLabel);
 for(int n=1;n<=3;++n){ const auto id=String(n);
  addKnob(("oscFine"+id).toRawUTF8(),"Fine"," ct"); addKnob(("oscPhase"+id).toRawUTF8(),"Phase"); addKnob(("oscPan"+id).toRawUTF8(),"Pan");
  auto& title=extraOscTitles[(size_t)(n-1)]; title.setText("OSC "+id,dontSendNotification); title.setJustificationType(Justification::centred); addAndMakeVisible(title);
 }
 addKnob("chorusMix","Chorus Mix"); addKnob("chorusDepth","Depth"); addKnob("chorusRate","Rate"," Hz");
 synthFilterType.addItemList({"Low Pass","Band Pass","High Pass"},1); synthFilterTypeLabel.setText("Type",dontSendNotification);
 addAndMakeVisible(synthFilterType); addAndMakeVisible(synthFilterTypeLabel); addAndMakeVisible(synthFilterTab);
 synthFilterTypeAttachment=std::make_unique<ComboAttachment>(p.state,"synthFilterType",synthFilterType);
 addAndMakeVisible(motionTab); addAndMakeVisible(newSeed); newSeed.setTooltip("Choose a new random seed; it takes effect on the next step.");
 newSeed.onClick=[this]{ if(auto* param=processor.state.getParameter("generatorSeed")){ int seed=Random::getSystemRandom().nextInt(999999)+1; param->beginChangeGesture(); param->setValueNotifyingHost(param->convertTo0to1((float)seed)); param->endChangeGesture(); } };
 generatorRoot.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},1);
 generatorScale.addItemList({"Minor Pentatonic","Major Pentatonic","Natural Minor","Major"},1);
 generatorRootLabel.setText("Root",dontSendNotification); generatorScaleLabel.setText("Scale",dontSendNotification);
 addAndMakeVisible(generatorRoot); addAndMakeVisible(generatorScale); addAndMakeVisible(generatorRootLabel); addAndMakeVisible(generatorScaleLabel);
 generatorRootAttachment=std::make_unique<ComboAttachment>(p.state,"generatorRoot",generatorRoot);
 generatorScaleAttachment=std::make_unique<ComboAttachment>(p.state,"generatorScale",generatorScale);
 addToggle("filterOn","Filter"); addToggle("reverbOn","Reverb"); addToggle("lfoOn","LFO"); addToggle("delayOn","Delay"); addToggle("synthOn","Synth"); addToggle("noiseOn","Noise"); addToggle("generatorOn","Auto Notes"); addToggle("bassOn","Bass"); addToggle("shimmerOn","Shimmer"); addToggle("synthFilterOn","Filter"); addToggle("modOn1","LFO 1"); addToggle("modOn2","LFO 2"); addToggle("chorusOn","Chorus"); toggles[9]->button.setTooltip("Enable the separate synth filter; noise and bass are unaffected."); toggles[8]->button.setTooltip("Add an octave-up, reverberated layer in parallel."); toggles[6]->button.setTooltip("Play a repeating melody. Enable Synth or Bass; the host must process audio."); toggles[7]->button.setTooltip("Play a soft bass two octaves below the automatic notes."); addAndMakeVisible(generatorTab); addAndMakeVisible(synthTab); addAndMakeVisible(fxTab); addAndMakeVisible(waveform); addAndMakeVisible(spectrum); waveform.setClickingTogglesState(false); spectrum.setClickingTogglesState(false); waveform.setToggleState(true,dontSendNotification); waveform.onClick=[this]{showSynth=false; showFx=false; showGenerator=false; showMotion=false; showSynthFilter=false; showMod=false; showOscExtra=false; showSpectrum=false; updateSynthVisibility();}; spectrum.onClick=[this]{showSynth=false; showFx=false; showGenerator=false; showMotion=false; showSynthFilter=false; showMod=false; showOscExtra=false; showSpectrum=true; updateSynthVisibility();}; synthTab.onClick=[this]{showSynth=true; showFx=false; showGenerator=false; showMotion=false; showSynthFilter=false; showMod=false; showOscExtra=false; updateSynthVisibility();}; fxTab.onClick=[this]{showFx=true; showSynth=false; showGenerator=false; showMotion=false; showSynthFilter=false; showMod=false; showOscExtra=false; updateSynthVisibility();}; generatorTab.onClick=[this]{showGenerator=true; showSynth=false; showFx=false; showMotion=false; showSynthFilter=false; showMod=false; showOscExtra=false; updateSynthVisibility();}; motionTab.onClick=[this]{showMotion=true; showSynth=false; showFx=false; showGenerator=false; showSynthFilter=false; showMod=false; showOscExtra=false; updateSynthVisibility();}; synthFilterTab.onClick=[this]{showSynthFilter=true; showSynth=false; showFx=false; showGenerator=false; showMotion=false; showMod=false; showOscExtra=false; updateSynthVisibility();}; synthLfoTab.onClick=[this]{showMod=true; showOscExtra=false; showSynth=false; showFx=false; showGenerator=false; showMotion=false; showSynthFilter=false; updateSynthVisibility();}; oscExtraTab.onClick=[this]{showOscExtra=true; showMod=false; showSynth=false; showFx=false; showGenerator=false; showMotion=false; showSynthFilter=false; updateSynthVisibility();}; updateSynthVisibility(); setSize(1280,850); setResizable(true,true); setResizeLimits(1000,760,1800,1200); startTimerHz(30); }
NoiseCraftEditor::~NoiseCraftEditor(){stopTimer(); setLookAndFeel(nullptr);}
void NoiseCraftEditor::addKnob(const char* id,const char* title,const char* suffix){auto k=std::make_unique<Knob>(); k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); k->slider.setTextBoxStyle(Slider::TextBoxBelow,false,((String(id).startsWith("delay") || String(id).startsWith("synthFilter") || String(id).startsWith("oscFine") || String(id).startsWith("oscPhase") || String(id).startsWith("oscPan"))?58:86),20); k->slider.setTextValueSuffix(suffix); k->label.setText(title,dontSendNotification); k->label.setJustificationType(Justification::centred); k->label.setColour(Label::textColourId,Colour(0xffc9d9df)); addAndMakeVisible(k->slider); addAndMakeVisible(k->label); k->attachment=std::make_unique<SliderAttachment>(processor.state,id,k->slider); if(auto* param=processor.state.getParameter(id)) k->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue())); k->slider.setTooltip(String(title) + " - double-click to reset"); knobs.push_back(std::move(k)); }
void NoiseCraftEditor::addToggle(const char* id,const char* title){auto t=std::make_unique<Toggle>(); t->button.setButtonText(title); t->button.setTooltip(String("Enable ") + title); addAndMakeVisible(t->button); t->attachment=std::make_unique<ButtonAttachment>(processor.state,id,t->button); toggles.push_back(std::move(t));}
void NoiseCraftEditor::updateSynthVisibility(){
 waveform.setToggleState(!showSynth && !showFx && !showGenerator && !showMotion && !showSynthFilter && !showMod && !showOscExtra && !showSpectrum,dontSendNotification);
 spectrum.setToggleState(!showSynth && !showFx && !showGenerator && !showMotion && !showSynthFilter && !showMod && !showOscExtra && showSpectrum,dontSendNotification);
 synthTab.setToggleState(showSynth,dontSendNotification); fxTab.setToggleState(showFx,dontSendNotification); generatorTab.setToggleState(showGenerator,dontSendNotification); motionTab.setToggleState(showMotion,dontSendNotification); synthFilterTab.setToggleState(showSynthFilter,dontSendNotification); synthLfoTab.setToggleState(showMod,dontSendNotification); oscExtraTab.setToggleState(showOscExtra,dontSendNotification);
 for(int i=43;i<=51;++i){knobs[(size_t)i]->slider.setVisible(showOscExtra); knobs[(size_t)i]->label.setVisible(showOscExtra);}
 for(auto& title:extraOscTitles) title.setVisible(showOscExtra);
 pitchBendRange.setVisible(showOscExtra); pitchBendRangeLabel.setVisible(showOscExtra);
 manualMono.setVisible(showOscExtra); manualGlide.setVisible(showOscExtra); manualGlideLabel.setVisible(showOscExtra);
 for(int i=39;i<=42;++i){knobs[(size_t)i]->slider.setVisible(showMod); knobs[(size_t)i]->label.setVisible(showMod);}
 for(auto& box:modDestinations) box.setVisible(showMod);
 toggles[10]->button.setVisible(showMod); toggles[11]->button.setVisible(showMod);
 for(int i=32;i<=38;++i){knobs[(size_t)i]->slider.setVisible(showSynthFilter); knobs[(size_t)i]->label.setVisible(showSynthFilter);}
 synthFilterType.setVisible(showSynthFilter); synthFilterTypeLabel.setVisible(showSynthFilter); toggles[9]->button.setVisible(showSynthFilter);
 for(int i=27;i<=31;++i){knobs[(size_t)i]->slider.setVisible(showMotion); knobs[(size_t)i]->label.setVisible(showMotion);}
 newSeed.setVisible(showMotion);
 generatorRoot.setVisible(showGenerator); generatorScale.setVisible(showGenerator);
 generatorRootLabel.setVisible(showGenerator); generatorScaleLabel.setVisible(showGenerator);
 for(int i=24;i<=25;++i){knobs[(size_t)i]->slider.setVisible(showGenerator); knobs[(size_t)i]->label.setVisible(showGenerator);}
 toggles[6]->button.setVisible(showGenerator); toggles[7]->button.setVisible(showGenerator);
 for(int i=21;i<24;++i){knobs[(size_t)i]->slider.setVisible(showFx); knobs[(size_t)i]->label.setVisible(showFx);}
 knobs[26]->slider.setVisible(showFx); knobs[26]->label.setVisible(showFx); toggles[8]->button.setVisible(showFx);
 for(int i=52;i<=54;++i){knobs[(size_t)i]->slider.setVisible(showFx); knobs[(size_t)i]->label.setVisible(showFx);} toggles[12]->button.setVisible(showFx);
 for(int i=14;i<21;++i){knobs[(size_t)i]->slider.setVisible(showSynth); knobs[(size_t)i]->label.setVisible(showSynth);}
 for(auto& box:oscWaves) box.setVisible(showSynth);
 toggles[4]->button.setVisible(showSynth || showGenerator); toggles[5]->button.setVisible(showSynth);
 if(getWidth()>0) resized();
 repaint(graphCard);
}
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
 const bool delayEnabled=toggles[3]->button.getToggleState();
 enableKnob(12,delayEnabled); enableKnob(13,delayEnabled);
 enableKnob(21,reverbEnabled); enableKnob(22,reverbEnabled); enableKnob(23,delayEnabled);
 const bool chorusEnabled=toggles[12]->button.getToggleState(); for(int i=52;i<=54;++i) enableKnob(i,chorusEnabled);
 const bool synthEnabled=toggles[4]->button.getToggleState();
 for(int i=8;i<12;++i) enableKnob(i,selectedMode!=0 || synthEnabled);
 for(int i=14;i<21;++i) enableKnob(i,synthEnabled);
 for(int i=43;i<=51;++i) enableKnob(i,synthEnabled);
 pitchBendRange.setEnabled(synthEnabled); pitchBendRangeLabel.setEnabled(synthEnabled);
 manualMono.setEnabled(synthEnabled); manualGlide.setEnabled(synthEnabled && manualMono.getToggleState()); manualGlideLabel.setEnabled(synthEnabled && manualMono.getToggleState());
 for(auto& box:oscWaves) box.setEnabled(synthEnabled);
 enableKnob(25,toggles[7]->button.getToggleState());
 enableKnob(26,toggles[8]->button.getToggleState());
 const bool synthFilterEnabled=toggles[9]->button.getToggleState();
 for(int i=32;i<=38;++i) enableKnob(i,synthFilterEnabled); synthFilterType.setEnabled(synthFilterEnabled);
 for(int n=0;n<2;++n){ bool enabled=toggles[(size_t)(10+n)]->button.getToggleState();
  enableKnob(39+n*2,enabled); enableKnob(40+n*2,enabled); modDestinations[(size_t)n].setEnabled(enabled);
 }
 repaint(graphCard); repaint(scopeCard); repaint(meterArea);
}
void NoiseCraftEditor::resized(){
 auto r=getLocalBounds().reduced(20);
 auto footer=r.removeFromBottom(22);
 websiteLink.setBounds(footer.removeFromRight(110)); telegramLink.setBounds(footer.removeFromRight(90));
 auto header=r.removeFromTop(72);
 type.setBounds(header.removeFromRight(170).reduced(4,18));
 mode.setBounds(header.removeFromRight(190).reduced(4,18));
 continuousNote.setBounds(header.removeFromRight(95).reduced(4,18)); noteLabel.setBounds(header.removeFromRight(48).reduced(2,18));
 r.removeFromTop(8);
 auto placeKnob=[this](int index, Rectangle<int> bounds) {
  bounds=bounds.reduced(3,0);
  knobs[(size_t)index]->label.setBounds(bounds.removeFromTop(23));
  knobs[(size_t)index]->slider.setBounds(bounds);
 };
 auto middle=r.removeFromTop(jmax(250,getHeight()*38/100));
 scopeCard=middle.removeFromRight(middle.getWidth()*23/100); middle.removeFromRight(10); graphCard=middle;
 auto graphInner=graphCard.reduced(10); auto tabs=graphInner.removeFromTop(34);
 waveform.setButtonText("Wave"); spectrum.setButtonText("Spec"); fxTab.setButtonText("FX"); generatorTab.setButtonText("Auto");
 waveform.setBounds(tabs.removeFromLeft(62)); spectrum.setBounds(tabs.removeFromLeft(62)); synthTab.setBounds(tabs.removeFromLeft(62)); oscExtraTab.setBounds(tabs.removeFromLeft(56)); synthFilterTab.setBounds(tabs.removeFromLeft(74)); synthLfoTab.setBounds(tabs.removeFromLeft(60)); fxTab.setBounds(tabs.removeFromLeft(54)); generatorTab.setBounds(tabs.removeFromLeft(65)); motionTab.setBounds(tabs.removeFromLeft(70));
 graph=graphInner.reduced(2,4);
 auto oscExtraArea=graph.reduced(8); auto bendRow=oscExtraArea.removeFromTop(28);
 pitchBendRangeLabel.setBounds(bendRow.removeFromLeft(130)); pitchBendRange.setBounds(bendRow.removeFromLeft(jmin(240,bendRow.getWidth())));
 auto glideRow=oscExtraArea.removeFromTop(28);
 manualMono.setBounds(glideRow.removeFromLeft(130)); manualGlideLabel.setBounds(glideRow.removeFromLeft(48)); manualGlide.setBounds(glideRow.removeFromLeft(jmin(230,glideRow.getWidth())));
 const int oscExtraWidth=oscExtraArea.getWidth()/3;
 for(int n=0;n<3;++n){
  auto column=(n==2?oscExtraArea:oscExtraArea.removeFromLeft(oscExtraWidth)).reduced(3,0);
  extraOscTitles[(size_t)n].setBounds(column.removeFromTop(20));
  const int cell=column.getWidth()/3;
  for(int j=0;j<3;++j) placeKnob(43+n*3+j,j==2?column:column.removeFromLeft(cell));
 }
 auto modArea=graph.reduced(8); const int modColWidth=modArea.getWidth()/2;
 for(int n=0;n<2;++n){
  auto column=(n==0?modArea.removeFromLeft(modColWidth):modArea).reduced(4,0);
  auto top=column.removeFromTop(26); toggles[(size_t)(10+n)]->button.setBounds(top.removeFromLeft(65));
  modDestinations[(size_t)n].setBounds(top.reduced(2,0));
  const int half=column.getWidth()/2; placeKnob(39+n*2,column.removeFromLeft(half)); placeKnob(40+n*2,column);
 }
 auto sfArea=graph.reduced(8); auto sfLeft=sfArea.removeFromLeft(88);
 toggles[9]->button.setBounds(sfLeft.removeFromTop(25)); synthFilterTypeLabel.setBounds(sfLeft.removeFromTop(20)); synthFilterType.setBounds(sfLeft.removeFromTop(27));
 const int sfWidth=sfArea.getWidth()/7;
 for(int i=32;i<=38;++i) placeKnob(i,i==38?sfArea:sfArea.removeFromLeft(sfWidth));
 auto motionArea=graph.reduced(8); auto motionHeader=motionArea.removeFromTop(25); newSeed.setBounds(motionHeader.removeFromRight(95));
 int motionWidth=motionArea.getWidth()/5;
 for(int i=27;i<=31;++i) placeKnob(i,i==31?motionArea:motionArea.removeFromLeft(motionWidth));
 auto fxArea=graph.reduced(8); auto fxTop=fxArea.removeFromTop(28);
 toggles[8]->button.setBounds(fxTop.removeFromLeft(115)); toggles[12]->button.setBounds(fxTop.removeFromLeft(115));
 const int fxWidth=fxArea.getWidth()/7; const int fxKnobs[]={21,22,23,26,52,53,54};
 for(int n=0;n<7;++n) placeKnob(fxKnobs[n],n==6?fxArea:fxArea.removeFromLeft(fxWidth));
 auto synthArea=graph.reduced(8); auto master=synthArea.removeFromLeft(jmax(95,synthArea.getWidth()/5));
 toggles[4]->button.setBounds(master.removeFromTop(25)); toggles[5]->button.setBounds(master.removeFromTop(25)); placeKnob(14,master);
 int oscWidth=synthArea.getWidth()/3;
 for(int n=0;n<3;++n){ auto column=n==2?synthArea:synthArea.removeFromLeft(oscWidth); column=column.reduced(4,0);
  oscWaves[(size_t)n].setBounds(column.removeFromTop(25));
  int half=column.getWidth()/2; placeKnob(15+n*2,column.removeFromLeft(half)); placeKnob(16+n*2,column);
 }
 if(showGenerator){
  auto area=graph.reduced(8); auto left=area.removeFromLeft(jmax(105,area.getWidth()/5));
  toggles[6]->button.setBounds(left.removeFromTop(25)); toggles[4]->button.setBounds(left.removeFromTop(25)); toggles[7]->button.setBounds(left.removeFromTop(25));
  auto rootArea=area.removeFromLeft(area.getWidth()/4).reduced(5,0);
  generatorRootLabel.setBounds(rootArea.removeFromTop(22)); generatorRoot.setBounds(rootArea.removeFromTop(28));
  auto scaleArea=area.removeFromLeft(area.getWidth()/3).reduced(5,0);
  generatorScaleLabel.setBounds(scaleArea.removeFromTop(22)); generatorScale.setBounds(scaleArea.removeFromTop(28));
  placeKnob(24,area.removeFromLeft(area.getWidth()/2)); placeKnob(25,area);
 }
 r.removeFromTop(10);
 auto upper=r.removeFromTop(jmax(165, getHeight()*21/100));
 effectsCard=upper.removeFromRight(upper.getWidth()*52/100);
 upper.removeFromRight(10); mainCard=upper;
 auto main=mainCard.reduced(14); main.removeFromTop(32);
 int mainWidth=main.getWidth()/3;
 for(int i=0;i<3;++i) placeKnob(i, i==2 ? main : main.removeFromLeft(mainWidth));
 auto effects=effectsCard.reduced(14); effects.removeFromTop(31);
 auto effectWidth=effects.getWidth()/3;
 auto filter=effects.removeFromLeft(effectWidth);
 auto reverb=effects.removeFromLeft(effectWidth);
 auto delay=effects;
 toggles[0]->button.setBounds(filter.removeFromTop(26));
 placeKnob(4,filter);
 toggles[1]->button.setBounds(reverb.removeFromTop(26));
 placeKnob(5,reverb);
 toggles[3]->button.setBounds(delay.removeFromTop(26));
 auto delayWidth=delay.getWidth()/2;
 placeKnob(12,delay.removeFromLeft(delayWidth)); placeKnob(13,delay);
 r.removeFromTop(10);
 auto bottom=r;
 modulationCard=bottom.removeFromLeft(bottom.getWidth()*29/100); bottom.removeFromLeft(10);
 outputCard=bottom.removeFromLeft(bottom.getWidth()*25/100); bottom.removeFromLeft(10); envelopeCard=bottom;
 auto mod=modulationCard.reduced(12); mod.removeFromTop(32);
 toggles[2]->button.setBounds(mod.removeFromLeft(65).removeFromTop(32));
 auto modWidth=mod.getWidth()/2; placeKnob(6,mod.removeFromLeft(modWidth)); placeKnob(7,mod);
 auto output=outputCard.reduced(12); output.removeFromTop(32); meterArea=output.removeFromRight(38).reduced(3,12); placeKnob(3,output);
 auto envelope=envelopeCard.reduced(12); envelope.removeFromTop(32);
 int envWidth=envelope.getWidth()/4;
 for(int i=8;i<12;++i) placeKnob(i,i==11 ? envelope : envelope.removeFromLeft(envWidth));
}
void NoiseCraftEditor::paint(Graphics& g){
 g.fillAll(Colour(0xff0b141a));
 ColourGradient background(Colour(0xff172b31),0,0,Colour(0xff0b141a),(float)getWidth(),(float)getHeight(),false);
 g.setGradientFill(background); g.fillRect(getLocalBounds());
 g.setColour(Colour(0xffeffbfa)); g.setFont(FontOptions(28.0f,Font::bold));
 g.drawText("NoiseCraft",26,19,300,36,Justification::centredLeft);
 g.setFont(FontOptions(13.0f)); g.setColour(Colour(0xff81a5ad));
 g.drawText("TEXTURE SYNTH  /  SOUND DESIGN",28,53,280,20,Justification::centredLeft);
 auto card=[&g](Rectangle<int> bounds, const char* title){
  g.setColour(Colour(0xff15232b)); g.fillRoundedRectangle(bounds.toFloat(),10.0f);
  g.setColour(Colour(0xff2b414b)); g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f),10.0f,1.0f);
  g.setColour(Colour(0xffb3cbd1)); g.setFont(FontOptions(13.0f,Font::bold));
  g.drawText(title,bounds.reduced(14).removeFromTop(24),Justification::centredLeft);
 };
 card(mainCard,"01  /  TEXTURE"); card(effectsCard,"02  /  SIGNAL SPACE");
 card(modulationCard,"03  /  NOISE MOTION"); card(outputCard,"04  /  OUTPUT"); card(envelopeCard,"05  /  AMPLITUDE ENVELOPE");
 g.setColour(Colour(0xff101f27)); g.fillRoundedRectangle(graphCard.toFloat(),10.0f); g.setColour(Colour(0xff2b414b)); g.drawRoundedRectangle(graphCard.toFloat().reduced(0.5f),10.0f,1.0f);
 card(scopeCard,"STEREO FIELD");
 auto scope=scopeCard.reduced(12); scope.removeFromTop(30);
 g.setColour(Colour(0xff0c181e)); g.fillRoundedRectangle(scope.toFloat(),4.0f);
 g.setColour(Colour(0xff2c4148));
 g.drawVerticalLine(scope.getCentreX(),(float)scope.getY(),(float)scope.getBottom());
 g.drawHorizontalLine(scope.getCentreY(),(float)scope.getX(),(float)scope.getRight());
 int scopePos=processor.visualPos.load(std::memory_order_acquire);
 g.setColour(Colour(0xff73e6cd).withAlpha(0.45f));
 const float scale=(float)jmin(scope.getWidth(),scope.getHeight())*0.45f;
 for(int i=0;i<NoiseCraftProcessor::visualSize;i+=2){
  int index=(scopePos+i)%NoiseCraftProcessor::visualSize;
  float l=processor.visual[(size_t)index].load(std::memory_order_relaxed);
  float r=processor.visualRight[(size_t)index].load(std::memory_order_relaxed);
  float x=jlimit(-1.0f,1.0f,(l-r)*0.7071f), y=jlimit(-1.0f,1.0f,(l+r)*0.7071f);
  g.fillEllipse((float)scope.getCentreX()+x*scale-1,(float)scope.getCentreY()-y*scale-1,2,2);
 }
 for(int c=0;c<2;++c){
  auto bar=meterArea.withWidth(jmax(3,meterArea.getWidth()/2-3)).translated(c*(meterArea.getWidth()/2),0).toFloat();
  g.setColour(Colour(0xff0c181e)); g.fillRoundedRectangle(bar,3);
  float peak=processor.outputPeak[(size_t)c].load(std::memory_order_relaxed);
  float db=Decibels::gainToDecibels(peak,-60.0f);
  float height=bar.getHeight()*jlimit(0.0f,1.0f,(db+60.0f)/60.0f);
  g.setColour(peak>=1.0f?Colour(0xffff7a87):Colour(0xff73e6cd));
  g.fillRoundedRectangle(bar.removeFromBottom(height),3);
 }
 if(showSynth || showFx || showGenerator || showMotion || showSynthFilter || showMod || showOscExtra) return;
 g.setColour(Colour(0xff20353d));
 for(int i=1;i<5;++i){float y=(float)graph.getY()+graph.getHeight()*i/5.0f;g.drawHorizontalLine((int)y,(float)graph.getX(),(float)graph.getRight());}
 std::array<float,4096> data{}; int pos=processor.visualPos.load(std::memory_order_acquire); for(int i=0;i<2048;++i)data[(size_t)i]=processor.visual[(size_t)((pos+i)%2048)].load(std::memory_order_relaxed);
 Path path; auto area=graph.toFloat().reduced(8); if(showSpectrum){ window.multiplyWithWindowingTable(data.data(),2048); fft.performFrequencyOnlyForwardTransform(data.data()); for(int x=0;x<(int)area.getWidth();++x){float t=(float)x/area.getWidth(); int bin=jlimit(1,1023,(int)std::pow(1023.0f,t)); float db=Decibels::gainToDecibels(data[(size_t)bin]/512.0f,-80.0f); float y=area.getBottom()-jlimit(0.0f,1.0f,(db+80)/80)*area.getHeight(); if(x==0)path.startNewSubPath(area.getX()+x,y);else path.lineTo(area.getX()+x,y);} } else {for(int x=0;x<(int)area.getWidth();++x){int i=jlimit(0,2047,(int)(x*2048.0f/area.getWidth())); float y=area.getCentreY()-jlimit(-1.0f,1.0f,data[(size_t)i])*area.getHeight()*0.48f; if(x==0)path.startNewSubPath(area.getX()+x,y);else path.lineTo(area.getX()+x,y);}} g.setColour(Colour(0xff73e6cd)); g.strokePath(path,PathStrokeType(1.5f)); }
