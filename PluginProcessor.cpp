#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
using namespace juce;
AudioProcessorValueTreeState::ParameterLayout NoiseCraftProcessor::makeLayout() {
 AudioProcessorValueTreeState::ParameterLayout l;
 auto choice=[&](const char* id,const char* name,StringArray choices,int def){l.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},name,choices,def));};
 auto value=[&](const char* id,const char* name,float lo,float hi,float step,float def){l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>(lo,hi,step),def));};
 auto toggle=[&](const char* id,const char* name,bool def){l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},name,def));};
 choice("type","Noise Type",{"White", "Pink", "Brown"},0); choice("mode","Mode",{"Continuous", "MIDI", "Continuous + MIDI"},0);
 StringArray notes; for (int n=0;n<128;++n) notes.add(MidiMessage::getMidiNoteName(n,true,true,4));
 choice("continuousNote","Continuous Note",notes,60);
 value("level","Level",-60,0,0.1f,-12); value("tone","Tone",0,1,0.01f,0.5f); value("stereo","Stereo",0,1,0.01f,1); value("pan","Pan",-1,1,0.01f,0);
 toggle("filterOn","Filter",true); value("cutoff","Cutoff",50,20000,1,12000);
 toggle("reverbOn","Reverb",true); value("reverbMix","Reverb Mix",0,1,0.01f,0.3f); value("reverbSize","Reverb Size",0,1,0.01f,0.5f); value("reverbDamping","Reverb Damping",0,1,0.01f,0.5f);
 toggle("shimmerOn","Shimmer",false); value("shimmerMix","Shimmer Mix",0,1,0.01f,0.25f);
 toggle("delayOn","Delay",false); value("delayTime","Delay Time",20,2000,1,350); value("delayMix","Delay Mix",0,1,0.01f,0.3f); value("delayFeedback","Delay Feedback",0,0.9f,0.01f,0.35f);
 toggle("noiseOn","Noise Layer",true); toggle("synthOn","Synth Layer",false); value("synthLevel","Synth Level",-60,0,0.1f,-6);
 for(int n=1;n<=3;++n) { auto id=String(n); choice(("oscWave"+id).toRawUTF8(),("Oscillator "+id+" Wave").toRawUTF8(),{"Sine","Saw","Square","Triangle"},0); value(("oscTune"+id).toRawUTF8(),("Oscillator "+id+" Tune").toRawUTF8(),-24,24,1,0); value(("oscLevel"+id).toRawUTF8(),("Oscillator "+id+" Level").toRawUTF8(),0,1,0.01f,n==1?1.0f:0.0f); }
 for(int n=1;n<=3;++n){ const auto id=String(n);
  value(("oscFine"+id).toRawUTF8(),("Oscillator "+id+" Fine").toRawUTF8(),-100,100,0.1f,0);
  value(("oscPhase"+id).toRawUTF8(),("Oscillator "+id+" Phase").toRawUTF8(),0,1,0.01f,0);
  value(("oscPan"+id).toRawUTF8(),("Oscillator "+id+" Pan").toRawUTF8(),-1,1,0.01f,0);
 }
 toggle("synthFilterOn","Synth Filter",false);
 choice("synthFilterType","Synth Filter Type",{"Low Pass","Band Pass","High Pass"},0);
 value("synthFilterCutoff","Synth Filter Cutoff",30,20000,1,12000);
 value("synthFilterResonance","Synth Filter Resonance",0,0.9f,0.01f,0.1f);
 value("synthFilterAmount","Synth Filter Envelope Amount",-4,4,0.01f,0);
 value("synthFilterAttack","Synth Filter Attack",0.001f,5,0.001f,0.01f);
 value("synthFilterDecay","Synth Filter Decay",0.001f,5,0.001f,0.2f);
 value("synthFilterSustain","Synth Filter Sustain",0,1,0.01f,0.8f);
 value("synthFilterRelease","Synth Filter Release",0.001f,8,0.001f,0.4f);
 for(int n=1;n<=2;++n){
  const auto id=String(n);
  toggle(("modOn"+id).toRawUTF8(),("Synth LFO "+id).toRawUTF8(),false);
  choice(("modDest"+id).toRawUTF8(),("Synth LFO "+id+" Destination").toRawUTF8(),{"Filter Cutoff","Amplitude","Pan"},0);
  value(("modRate"+id).toRawUTF8(),("Synth LFO "+id+" Rate").toRawUTF8(),0.005f,5.0f,0.001f,0.05f);
  value(("modDepth"+id).toRawUTF8(),("Synth LFO "+id+" Depth").toRawUTF8(),0,1,0.01f,0.3f);
 }
 toggle("bassOn","Auto Bass",false); value("bassLevel","Bass Level",-60,0,0.1f,-12);
 toggle("generatorOn","Auto Notes",false);
 choice("generatorRoot","Auto Root",{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},0);
 choice("generatorScale","Auto Scale",{"Minor Pentatonic","Major Pentatonic","Natural Minor","Major"},0);
 value("generatorInterval","Note Interval",2,30,0.1f,6);
 value("generatorLength","Note Length",0.1f,1,0.01f,0.8f);
 value("generatorSlide","Note Slide",0,5,0.01f,0);
 value("generatorDensity","Note Density",0,1,0.01f,1);
 value("generatorRandom","Note Randomness",0,1,0.01f,0);
 value("generatorSeed","Random Seed",1,999999,1,1);
 toggle("lfoOn","LFO",false); value("rate","LFO Rate",0.05f,20,0.01f,1); value("depth","LFO Depth",0,1,0.01f,0.5f);
 value("attack","Attack",0.001f,5,0.001f,0.01f); value("decay","Decay",0.001f,5,0.001f,0.2f); value("sustain","Sustain",0,1,0.01f,0.8f); value("release","Release",0.001f,8,0.001f,0.4f);
 toggle("manualMono","MIDI Legato",false); value("manualGlide","MIDI Glide",0,5,0.01f,0.3f);
 value("pitchBendRange","Pitch Bend Range",0,24,1,2);
 toggle("chorusOn","Chorus",false); value("chorusMix","Chorus Mix",0,1,0.01f,0.3f); value("chorusDepth","Chorus Depth",0,1,0.01f,0.5f); value("chorusRate","Chorus Rate",0.02f,2,0.01f,0.2f);
 return l;
}
NoiseCraftProcessor::NoiseCraftProcessor(): AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)), state(*this,nullptr,"NoiseCraftState",makeLayout()) {}
bool NoiseCraftProcessor::isBusesLayoutSupported(const BusesLayout& l) const { return l.getMainOutputChannelSet()==AudioChannelSet::stereo() || l.getMainOutputChannelSet()==AudioChannelSet::mono(); }
float NoiseCraftProcessor::Noise::next(int type, Random& r) {
 float w=r.nextFloat()*2.0f-1.0f;
 if(type==0) return w*0.45f;
 if(type==2) { brown=jlimit(-1.0f,1.0f,(brown+0.02f*w)/1.02f); return brown*2.2f; }
 pink[0]=0.99886f*pink[0]+w*0.0555179f; pink[1]=0.99332f*pink[1]+w*0.0750759f; pink[2]=0.969f*pink[2]+w*0.153852f; pink[3]=0.8665f*pink[3]+w*0.3104856f; pink[4]=0.55f*pink[4]+w*0.5329522f; pink[5]=-0.7616f*pink[5]-w*0.016898f;
 float out=pink[0]+pink[1]+pink[2]+pink[3]+pink[4]+pink[5]+pink[6]+w*0.5362f; pink[6]=w*0.115926f; return out*0.13f;
}
void NoiseCraftProcessor::prepareToPlay(double sr,int maximumBlockSize) { sampleRate=sr;
 sustainDown.fill(false); *heldKeys={}; manualMonoActive=false; pitchBendRatio.fill(1.0); pitchBendPosition.fill(0.0); lastPitchBendRange=-1.0f;
 auto initialise=[sr](SmoothedValue<float>& value,float initial){ value.reset(sr,0.02); value.setCurrentAndTargetValue(initial); };
 initialise(smoothedLevel,Decibels::decibelsToGain(p("level"))); initialise(smoothedPan,p("pan"));
 initialise(smoothedWidth,p("stereo")); initialise(smoothedSynthGain,Decibels::decibelsToGain(p("synthLevel")));
 initialise(smoothedCutoff,p("cutoff")); initialise(smoothedTone,p("tone"));
 initialise(smoothedSfCutoff,p("synthFilterCutoff")); initialise(smoothedSfResonance,p("synthFilterResonance"));
 initialise(smoothedSfAmount,p("synthFilterAmount")); initialise(smoothedSfMix,p("synthFilterOn")>0.5f?1.0f:0.0f);
 modPhase.fill(0.0); initialise(modDepth[0],p("modOn1")>0.5f?p("modDepth1"):0.0f);
 initialise(modDepth[1],p("modOn2")>0.5f?p("modDepth2"):0.0f);
 initialise(oscPanSmoothed[0],p("oscPan1")); initialise(oscPanSmoothed[1],p("oscPan2")); initialise(oscPanSmoothed[2],p("oscPan3"));
 initialise(chorusMixSmooth,p("chorusOn")>0.5f?p("chorusMix"):0.0f); initialise(chorusDepthSmooth,p("chorusDepth")); initialise(chorusRateSmooth,p("chorusRate"));
 chorusBuffer.setSize(2,jmax(4,(int)std::ceil(sr*0.03)+4)); chorusBuffer.clear(); chorusWrite=chorusValid=0; chorusPhase=0;
 shimmerWindow=jmax(2,(int)std::ceil(sr*0.12)); shimmerRing.setSize(2,shimmerWindow+2); shimmerRing.clear();
 shimmerScratch.setSize(2,jmax(1,maximumBlockSize)); shimmerScratch.clear(); shimmerWrite=shimmerValid=0; shimmerPhase=0; shimmerWasOn=false;
 shimmerReverb.setSampleRate(sr); shimmerReverb.reset(); for(auto& v:generatedVoices){v.env.setSampleRate(sr); v.env.reset(); v.synthFilterEnv.setSampleRate(sr); v.synthFilterEnv.reset(); v.synthFilterState1.fill(0); v.synthFilterState2.fill(0);} for(auto& v:bassVoices){v.env.setSampleRate(sr); v.env.reset(); v.synthFilterEnv.setSampleRate(sr); v.synthFilterEnv.reset(); v.env.setParameters({0.3f,0.5f,0.7f,2.0f});} bassWasEnabled=false; generatorVoiceIndex=-1; generatorCountdown=generatorGate=generatorStep=0; generatorRunning=false; generatorHeld=generatedSynthHeld=generatedBassHeld=false; generatorRng=1; generatorLastSeed=0; delayBuffer.setSize(2,juce::jmax(2,(int)std::ceil(sr*2.0)+1)); delayBuffer.clear(); delayWrite=delayValidSamples=0;
 delayFadeLength=jmax(1,(int)std::round(sr*0.03)); delayFadeRemaining=0;
 delayCurrentSamples=delayNextSamples=jlimit(1,delayBuffer.getNumSamples()-1,(int)std::round(p("delayTime")*0.001*sr)); phase=0; counter=0; visualPos.store(0); for(auto& x:visual) x.store(0); for(auto& x:visualRight) x.store(0); for(auto& x:outputPeak) x.store(0); reverb.setSampleRate(sr); reverb.reset(); continuous[0]=Noise{}; continuous[1]=Noise{}; contFilter[0]=contFilter[1]=0; for(auto& v:voices){ v.env.setSampleRate(sr); v.env.reset(); v.synthFilterEnv.setSampleRate(sr); v.synthFilterEnv.reset(); v.synthFilterState1.fill(0); v.synthFilterState2.fill(0); v.note=-1; v.channel=0; v.keyDown=false; v.noise[0]=Noise{}; v.noise[1]=Noise{}; v.filter[0]=v.filter[1]=0; } }
void NoiseCraftProcessor::releaseVoice(Voice& voice){ voice.env.noteOff(); voice.synthFilterEnv.noteOff(); }
void NoiseCraftProcessor::glideVoice(Voice& v,int note,float seconds){
 const double target=MidiMessage::getMidiNoteInHertz(note);
 const int samples=(int)std::round(seconds*sampleRate);
 v.note=note;
 if(samples>0 && v.frequency>0){v.glideTarget=target; v.glideRemaining=samples; v.glideMultiplier=std::pow(target/v.frequency,1.0/samples);}
 else {v.frequency=target; v.glideRemaining=0;}
}
void NoiseCraftProcessor::clearHeld(int channel){ (*heldKeys)[(size_t)(channel-1)]={}; }
void NoiseCraftProcessor::noteOn(int channel,int n,float vel) {
 if(manualMonoActive){
  auto& key=(*heldKeys)[(size_t)(channel-1)][(size_t)n]; ++key.count; key.age=++counter;
  for(auto& voice:voices) if(voice.channel==channel && voice.env.isActive() && (voice.keyDown || sustainDown[(size_t)(channel-1)])){
   voice.keyDown=true; voice.age=counter; glideVoice(voice,n,p("manualGlide")); return;
  }
 }
 Voice* v=nullptr;
 for(auto& x:voices) if(!x.env.isActive()){v=&x;break;}
 if(!v) v=&*std::min_element(voices.begin(),voices.end(),[](const Voice& a,const Voice& b){return a.age<b.age;});
 v->env.reset(); v->synthFilterEnv.reset(); v->synthFilterState1.fill(0); v->synthFilterState2.fill(0); v->note=n; v->channel=channel; v->keyDown=true; v->velocity=vel;
 v->frequency=MidiMessage::getMidiNoteInHertz(n); v->glideRemaining=0;
 for(int o=0;o<3;++o) v->oscPhase[o]=oscPhaseOffsets[(size_t)o];
 v->age=++counter; v->filter[0]=v->filter[1]=0; v->env.noteOn(); v->synthFilterEnv.noteOn();
}
void NoiseCraftProcessor::noteOff(int channel,int note) {
 if(manualMonoActive){
  auto& keys=(*heldKeys)[(size_t)(channel-1)]; auto& released=keys[(size_t)note];
  if(released.count==0) return;
  --released.count;
  Voice* active=nullptr; for(auto& v:voices) if(v.channel==channel && v.keyDown && v.env.isActive()) {active=&v; break;}
  if(!active || active->note!=note || released.count>0) return;
  int latest=-1; unsigned long age=0;
  for(int i=0;i<128;++i) if(keys[(size_t)i].count>0 && keys[(size_t)i].age>=age){latest=i; age=keys[(size_t)i].age;}
  if(latest>=0) glideVoice(*active,latest,p("manualGlide"));
  else {active->keyDown=false; if(!sustainDown[(size_t)(channel-1)]) releaseVoice(*active);}
  return;
 }
 // Pair overlapping repetitions with the oldest still-held note on this channel.
 Voice* oldest=nullptr;
 for(auto& v:voices) if(v.channel==channel && v.note==note && v.keyDown && v.env.isActive())
  if(oldest==nullptr || v.age<oldest->age) oldest=&v;
 if(oldest!=nullptr){ oldest->keyDown=false; if(!sustainDown[(size_t)(channel-1)]) releaseVoice(*oldest); }
}
void NoiseCraftProcessor::allNotesOff(int channel){
 clearHeld(channel);
 for(auto& v:voices) if(v.channel==channel && v.env.isActive()){
  v.keyDown=false; if(!sustainDown[(size_t)(channel-1)]) releaseVoice(v);
 }
}
void NoiseCraftProcessor::allSoundOff(int channel){
 clearHeld(channel);
 for(auto& v:voices) if(v.channel==channel){v.env.reset(); v.synthFilterEnv.reset(); v.synthFilterState1.fill(0); v.synthFilterState2.fill(0); v.note=-1; v.channel=0; v.keyDown=false;}
}
void NoiseCraftProcessor::setSustain(int channel,bool down){
 auto& pedal=sustainDown[(size_t)(channel-1)];
 if(pedal && !down) for(auto& v:voices) if(v.channel==channel && !v.keyDown && v.env.isActive()) releaseVoice(v);
 pedal=down;
}
void NoiseCraftProcessor::processBlock(AudioBuffer<float>& b,MidiBuffer& midi) {
 ScopedNoDenormals guard; b.clear(); const int channels=b.getNumChannels(), count=b.getNumSamples();
 const int type=(int)p("type"), mode=(int)p("mode");
 const bool mono=p("manualMono")>0.5f;
 if(mono!=manualMonoActive){ for(auto& v:voices){v.env.reset(); v.synthFilterEnv.reset(); v.note=-1; v.channel=0; v.keyDown=false;} *heldKeys={}; manualMonoActive=mono; }
 smoothedCutoff.setTargetValue(p("cutoff")); smoothedTone.setTargetValue(p("tone"));
 smoothedSfCutoff.setTargetValue(p("synthFilterCutoff")); smoothedSfResonance.setTargetValue(p("synthFilterResonance"));
 smoothedSfAmount.setTargetValue(p("synthFilterAmount")); smoothedSfMix.setTargetValue(p("synthFilterOn")>0.5f?1.0f:0.0f);
 const int synthFilterType=(int)p("synthFilterType");
 const int modDestinations[2]={(int)p("modDest1"),(int)p("modDest2")};
 const float modRates[2]={p("modRate1"),p("modRate2")};
 modDepth[0].setTargetValue(p("modOn1")>0.5f?p("modDepth1"):0.0f);
 modDepth[1].setTargetValue(p("modOn2")>0.5f?p("modDepth2"):0.0f);
 smoothedLevel.setTargetValue(Decibels::decibelsToGain(p("level"))); smoothedPan.setTargetValue(p("pan"));
 smoothedWidth.setTargetValue(p("stereo")); smoothedSynthGain.setTargetValue(Decibels::decibelsToGain(p("synthLevel")));
 const bool filterOn=p("filterOn")>0.5f, lfoOn=p("lfoOn")>0.5f, reverbOn=p("reverbOn")>0.5f;
 const float depth=p("depth"), rate=p("rate");
 const float continuousOffset=(p("continuousNote")-60.0f)/12.0f;
 const bool noiseOn=p("noiseOn")>0.5f, synthOn=p("synthOn")>0.5f;
 const bool bassOn=p("bassOn")>0.5f;
 const float bassGain=Decibels::decibelsToGain(p("bassLevel"));
 const bool generatorEnabled=p("generatorOn")>0.5f && (synthOn || bassOn);
 if(!bassOn && bassWasEnabled) for(auto& v:bassVoices) v.env.noteOff();
 if(!bassOn) generatedBassHeld=false; if(!synthOn) generatedSynthHeld=false;
 bassWasEnabled=bassOn;
 const int root=(int)p("generatorRoot"), scale=(int)p("generatorScale");
 const int intervalSamples=jmax(1,(int)std::round(p("generatorInterval")*sampleRate));
 const float noteLength=p("generatorLength"), density=p("generatorDensity"), variation=p("generatorRandom"), slide=p("generatorSlide");
 const auto seed=(std::uint32_t)p("generatorSeed");
 if(!generatorEnabled && generatorRunning){ for(auto& v:generatedVoices) releaseVoice(v); for(auto& v:bassVoices) v.env.noteOff(); generatorRunning=false; generatorHeld=generatedSynthHeld=generatedBassHeld=false; generatorCountdown=generatorGate=0; }
 if(!synthOn) for(auto& v:generatedVoices) {v.env.reset(); v.synthFilterEnv.reset(); v.synthFilterState1.fill(0); v.synthFilterState2.fill(0);}
 const int waves[3]={(int)p("oscWave1"),(int)p("oscWave2"),(int)p("oscWave3")};
 const float oscLevels[3]={p("oscLevel1"),p("oscLevel2"),p("oscLevel3")};
 const double ratios[3]={std::pow(2.0,(p("oscTune1")+p("oscFine1")*0.01)/12.0),std::pow(2.0,(p("oscTune2")+p("oscFine2")*0.01)/12.0),std::pow(2.0,(p("oscTune3")+p("oscFine3")*0.01)/12.0)};
 oscPhaseOffsets={p("oscPhase1"),p("oscPhase2"),p("oscPhase3")};
 for(auto& offset:oscPhaseOffsets) if(offset>=1.0f) offset=0.0f;
 oscPanSmoothed[0].setTargetValue(p("oscPan1")); oscPanSmoothed[1].setTargetValue(p("oscPan2")); oscPanSmoothed[2].setTargetValue(p("oscPan3"));
 if(mode==0 && !synthOn) for(auto& v:voices) if(v.env.isActive()) { v.env.reset(); v.synthFilterEnv.reset(); v.synthFilterState1.fill(0); v.synthFilterState2.fill(0); v.note=-1; v.channel=0; v.keyDown=false; }
 ADSR::Parameters env{p("attack"),p("decay"),p("sustain"),p("release")}; for(auto& v:voices) v.env.setParameters(env); for(auto& v:generatedVoices) v.env.setParameters(env);
 ADSR::Parameters filterEnv{p("synthFilterAttack"),p("synthFilterDecay"),p("synthFilterSustain"),p("synthFilterRelease")};
 for(auto& v:voices) v.synthFilterEnv.setParameters(filterEnv); for(auto& v:generatedVoices) v.synthFilterEnv.setParameters(filterEnv);
 Reverb::Parameters rp; rp.roomSize=p("reverbSize"); rp.damping=p("reverbDamping"); rp.wetLevel=p("reverbMix"); rp.dryLevel=1.0f-rp.wetLevel; rp.width=1; reverb.setParameters(rp);
 const float bendRange=p("pitchBendRange");
 if(bendRange!=lastPitchBendRange){
  for(size_t channel=0;channel<pitchBendRatio.size();++channel)
   pitchBendRatio[channel]=std::pow(2.0,pitchBendPosition[channel]*bendRange/12.0);
  lastPitchBendRange=bendRange;
 }
 auto event=midi.begin(); auto end=midi.end();
 for(int i=0;i<count;++i) {
  while(event!=end && (*event).samplePosition<=i) {
   auto m=(*event).getMessage(); const int channel=m.getChannel();
   if(channel>=1 && channel<=16){
    if(m.isNoteOn()) { if(mode!=0 || synthOn) noteOn(channel,m.getNoteNumber(),m.getFloatVelocity()); }
    else if(m.isNoteOff()) noteOff(channel,m.getNoteNumber());
    else if(m.isAllSoundOff()) allSoundOff(channel);
    else if(m.isAllNotesOff()) allNotesOff(channel);
    else if(m.isPitchWheel()){
     const int bend=m.getPitchWheelValue()-8192;
     const size_t index=(size_t)(channel-1);
     pitchBendPosition[index]=bend<0 ? bend/8192.0 : bend/8191.0;
     pitchBendRatio[index]=std::pow(2.0,pitchBendPosition[index]*bendRange/12.0);
    }
    else if(m.isController() && m.getControllerNumber()==64) setSustain(channel,m.getControllerValue()>=64);
    else if(m.isController() && m.getControllerNumber()==121) { setSustain(channel,false); pitchBendPosition[(size_t)(channel-1)]=0.0; pitchBendRatio[(size_t)(channel-1)]=1.0; }
   }
   ++event;
  }
  const float level=smoothedLevel.getNextValue(), pan=smoothedPan.getNextValue();
  const float width=smoothedWidth.getNextValue(), synthGain=smoothedSynthGain.getNextValue();
  const float baseCut=smoothedCutoff.getNextValue(), tone=smoothedTone.getNextValue();
  const float sfCutoff=smoothedSfCutoff.getNextValue(), sfRes=smoothedSfResonance.getNextValue();
  const float sfAmount=smoothedSfAmount.getNextValue(), sfMix=smoothedSfMix.getNextValue();
  float synthCutoffMod=0.0f, synthAmplitude=1.0f, synthPan=0.0f;
  for(int n=0;n<2;++n){
   const float depthValue=modDepth[(size_t)n].getNextValue();
   const float wave=(float)std::sin(MathConstants<double>::twoPi*modPhase[(size_t)n]);
   if(modDestinations[n]==0) synthCutoffMod+=wave*depthValue*3.0f;
   else if(modDestinations[n]==1) synthAmplitude*=1.0f-depthValue*(wave+1.0f)*0.5f;
   else synthPan+=wave*depthValue;
   modPhase[(size_t)n]+=modRates[n]/sampleRate;
   if(modPhase[(size_t)n]>=1.0) modPhase[(size_t)n]-=1.0;
  }
  synthPan=jlimit(-1.0f,1.0f,synthPan);
  const float synthLeftGain=std::sqrt(1.0f-synthPan), synthRightGain=std::sqrt(1.0f+synthPan);
  float oscLeft[3], oscRight[3];
  for(int o=0;o<3;++o){ const float position=oscPanSmoothed[(size_t)o].getNextValue(); oscLeft[o]=std::sqrt(1.0f-position); oscRight[o]=std::sqrt(1.0f+position); }
  if(generatorEnabled){
   if(!generatorRunning || generatorCountdown<=0){
    static constexpr int scales[4][7]={{0,3,5,7,10,12,15},{0,2,4,7,9,12,14},{0,2,3,5,7,8,10},{0,2,4,5,7,9,11}};
    static constexpr int pattern[16]={0,2,4,2,1,3,5,2,4,6,3,1,2,5,3,0};
    if(!generatorRunning){ generatorStep=0; generatorLastSeed=0; }
    if(seed!=generatorLastSeed){ generatorRng=seed; generatorLastSeed=seed; }
    auto randomUnit=[this](){ generatorRng^=generatorRng<<13; generatorRng^=generatorRng>>17; generatorRng^=generatorRng<<5; return (double)generatorRng/4294967296.0; };
    const double chance=randomUnit(), randomChoice=randomUnit(), degreeChoice=randomUnit();
    const bool play=chance<density;
    const int degree=randomChoice<variation?(int)(degreeChoice*7.0):pattern[generatorStep];
    const int note=60+root+scales[jlimit(0,3,scale)][jlimit(0,6,degree)];
    generatorStep=(generatorStep+1)%16; generatorCountdown=intervalSamples; generatorRunning=true;
    if(!play){
     if(generatorHeld && generatorVoiceIndex>=0){ releaseVoice(generatedVoices[(size_t)generatorVoiceIndex]); bassVoices[(size_t)generatorVoiceIndex].env.noteOff(); }
     generatorHeld=generatedSynthHeld=generatedBassHeld=false; generatorGate=0;
    } else {
     const bool legato=generatorHeld && generatorVoiceIndex>=0;
     if(!legato) generatorVoiceIndex=(generatorVoiceIndex+1)%(int)generatedVoices.size();
     auto startOrSlide=[&](Voice& voice,int pitch,bool enabled,bool layerWasHeld){
      if(!enabled) return;
      const double target=MidiMessage::getMidiNoteInHertz(pitch);
      if(legato && layerWasHeld && voice.env.isActive()){
       const int samples=(int)std::round(slide*sampleRate);
       voice.note=pitch;
       if(samples>0){ voice.glideTarget=target; voice.glideRemaining=samples; voice.glideMultiplier=std::pow(target/voice.frequency,1.0/samples); }
       else {voice.frequency=target; voice.glideRemaining=0;}
      } else {
       voice.env.reset(); voice.synthFilterEnv.reset(); voice.synthFilterState1.fill(0); voice.synthFilterState2.fill(0); voice.note=pitch; voice.velocity=0.7f; voice.frequency=target; voice.glideRemaining=0;
       for(int o=0;o<3;++o) voice.oscPhase[o]=oscPhaseOffsets[(size_t)o];
       voice.env.noteOn(); voice.synthFilterEnv.noteOn();
      }
     };
     startOrSlide(generatedVoices[(size_t)generatorVoiceIndex],note,synthOn,generatedSynthHeld);
     startOrSlide(bassVoices[(size_t)generatorVoiceIndex],note-24,bassOn,generatedBassHeld);
     generatedSynthHeld=synthOn; generatedBassHeld=bassOn; generatorHeld=true; generatorGate=jmax(1,(int)std::round(intervalSamples*noteLength));
    }
   }
   if(slide<=0.0f && generatorGate>0 && --generatorGate==0 && noteLength<0.999f){
    releaseVoice(generatedVoices[(size_t)generatorVoiceIndex]); bassVoices[(size_t)generatorVoiceIndex].env.noteOff(); generatorHeld=generatedSynthHeld=generatedBassHeld=false;
   }
   --generatorCountdown;
  }
  float lfo=lfoOn ? std::sin((float)phase)*depth*3.0f : 0.0f; phase+=MathConstants<double>::twoPi*rate/sampleRate; if(phase>=MathConstants<double>::twoPi) phase-=MathConstants<double>::twoPi;
  float out[2]{};
  auto render=[&](Noise* noises,float* filters,float amp,float noteOffset){ float cutoff=jlimit(30.0f,(float)sampleRate*0.45f,baseCut*std::pow(2.0f,(tone-0.5f)*4.0f+noteOffset+lfo)); float a=1.0f-std::exp(-MathConstants<float>::twoPi*cutoff/(float)sampleRate); for(int c=0;c<2;++c){float x=noises[c].next(type,random); filters[c]+=a*(x-filters[c]); out[c]+=(filterOn?filters[c]:x)*amp;} };
  if(noiseOn && mode!=1) render(continuous,contFilter,1.0f,continuousOffset);
  auto advanceGlide=[](Voice& v){ if(v.glideRemaining>0){ v.frequency*=v.glideMultiplier; if(--v.glideRemaining==0) v.frequency=v.glideTarget; } };
  for(auto& v:voices) advanceGlide(v);
  for(auto& v:generatedVoices) advanceGlide(v);
  for(auto& v:bassVoices) advanceGlide(v);
  auto renderVoice=[&](Voice& v, bool renderNoise) {
   if(!v.env.isActive()) return;
   float amp=v.env.getNextSample()*v.velocity*0.25f;
   const float envValue=v.synthFilterEnv.getNextSample();
   if(renderNoise && noiseOn && mode!=0) render(v.noise,v.filter,amp,(v.note-60)/12.0f);
   if(synthOn) {
    float synth[2]{};
    for(int o=0;o<3;++o) {
     double step=v.frequency*(renderNoise ? pitchBendRatio[(size_t)(v.channel-1)] : 1.0)*ratios[o]/sampleRate;
     if(step>=0.49) continue; // Do not fold pitches above Nyquist back into the audible range.
     double t=v.oscPhase[o]; float sample=0;
     // PolyBLEP reduces aliasing at discontinuities in saw and square waves.
     auto blep=[step](double x) { if(x<step){x/=step; return x+x-x*x-1.0;} if(x>1.0-step){x=(x-1.0)/step; return x*x+x+x+1.0;} return 0.0; };
     if(waves[o]==0) sample=(float)std::sin(MathConstants<double>::twoPi*t);
     else if(waves[o]==1) sample=(float)(2.0*t-1.0-blep(t));
     else if(waves[o]==2) { double shifted=std::fmod(t+0.5,1.0); sample=(float)((t<0.5?1.0:-1.0)+blep(t)-blep(shifted)); }
     else sample=(float)(1.0-4.0*std::abs(t-0.5));
     synth[0]+=sample*oscLevels[o]*oscLeft[o]; synth[1]+=sample*oscLevels[o]*oscRight[o]; v.oscPhase[o]+=step; if(v.oscPhase[o]>=1.0) v.oscPhase[o]-=1.0;
    }
    synth[0]/=3.0f; synth[1]/=3.0f;
    if(sfMix>0.0f){
     // Independent TPT state per channel preserves oscillator stereo placement.
     const float frequency=jlimit(20.0f,(float)sampleRate*0.45f,sfCutoff*std::pow(2.0f,sfAmount*envValue+synthCutoffMod));
     const float g=std::tan(MathConstants<float>::pi*frequency/(float)sampleRate);
     const float q=0.5f+5.0f*sfRes*sfRes, k=1.0f/q, h=1.0f/(1.0f+k*g+g*g);
     for(int c=0;c<2;++c){
      const auto index=(size_t)c;
      const float band=(v.synthFilterState1[index]+g*(synth[c]-v.synthFilterState2[index]))*h;
      const float low=v.synthFilterState2[index]+g*band;
      const float high=synth[c]-k*band-low;
      v.synthFilterState1[index]=2.0f*band-v.synthFilterState1[index]; v.synthFilterState2[index]=2.0f*low-v.synthFilterState2[index];
      const float filtered=synthFilterType==1?band:(synthFilterType==2?high:low);
      synth[c]+=(filtered-synth[c])*sfMix;
     }
    } else { v.synthFilterState1.fill(0); v.synthFilterState2.fill(0); }
    const float gain=amp*synthGain*synthAmplitude;
    out[0]+=synth[0]*gain*synthLeftGain; out[1]+=synth[1]*gain*synthRightGain;
   }
  };
  if(mode!=0 || synthOn) for(auto& v:voices) renderVoice(v,true);
  if(synthOn) for(auto& v:generatedVoices) renderVoice(v,false);
  for(auto& bass:bassVoices) if(bass.env.isActive()){
   float value=(float)std::sin(MathConstants<double>::twoPi*bass.oscPhase[0]);
   value*=bass.env.getNextSample()*bass.velocity*0.25f*bassGain;
   bass.oscPhase[0]+=bass.frequency/sampleRate;
   if(bass.oscPhase[0]>=1.0) bass.oscPhase[0]-=1.0;
   out[0]+=value; out[1]+=value;
  }
  float mid=(out[0]+out[1])*0.5f, side=(out[0]-out[1])*0.5f*width; float left=(mid+side)*level*std::sqrt(1.0f-pan), right=(mid-side)*level*std::sqrt(1.0f+pan);
  b.setSample(0,i,channels==1?(left+right)*0.5f:left); if(channels>1)b.setSample(1,i,right);
 }
 // Stereo chorus: smooth wet mix and parameters, continuously maintain history so
 // enabling it does not resurrect stale samples or introduce a discontinuity.
 chorusMixSmooth.setTargetValue(p("chorusOn")>0.5f?p("chorusMix"):0.0f);
 chorusDepthSmooth.setTargetValue(p("chorusDepth")); chorusRateSmooth.setTargetValue(p("chorusRate"));
 const int chorusSize=chorusBuffer.getNumSamples();
 if(chorusSize>3) for(int i=0;i<count;++i){
  const float mix=chorusMixSmooth.getNextValue(), depth=chorusDepthSmooth.getNextValue(), rate=chorusRateSmooth.getNextValue();
  for(int c=0;c<channels;++c){
   const float input=b.getSample(c,i); chorusBuffer.setSample(c,chorusWrite,input);
   const double modulation=std::sin(MathConstants<double>::twoPi*chorusPhase+(c==1?MathConstants<double>::halfPi:0.0));
   const double delaySamples=sampleRate*(0.012+0.008*depth*modulation);
   double position=chorusWrite-delaySamples; if(position<0) position+=chorusSize;
   const int a=(int)position, next=(a+1)%chorusSize; const float fraction=(float)(position-a);
   const float delayed=chorusValid>=(int)std::ceil(delaySamples)?chorusBuffer.getSample(c,a)*(1.0f-fraction)+chorusBuffer.getSample(c,next)*fraction:0.0f;
   b.setSample(c,i,input*(1.0f-mix*0.5f)+delayed*(mix*0.5f));
  }
  chorusWrite=(chorusWrite+1)%chorusSize; chorusValid=jmin(chorusSize-1,chorusValid+1);
  chorusPhase+=rate/sampleRate; if(chorusPhase>=1.0) chorusPhase-=1.0;
 }
 // Delay memory is allocated in prepareToPlay, never on the audio thread.
 // On bypass, invalidate history so old echoes cannot return when re-enabled.
 if(p("delayOn")>0.5f && delayBuffer.getNumSamples()>1){
  const int size=delayBuffer.getNumSamples();
  const int requestedDelay=jlimit(1,size-1,(int)std::round(p("delayTime")*0.001*sampleRate));
  const float mix=p("delayMix"), feedback=p("delayFeedback");
  if(delayValidSamples==0){ delayCurrentSamples=delayNextSamples=requestedDelay; delayFadeRemaining=0; }
  for(int i=0;i<count;++i){
   // Finish an existing crossfade before applying a newer automated value.
   if(delayFadeRemaining==0 && requestedDelay!=delayCurrentSamples){ delayNextSamples=requestedDelay; delayFadeRemaining=delayFadeLength; }
   const int read=(delayWrite-delayCurrentSamples+size)%size;
   const int nextRead=(delayWrite-delayNextSamples+size)%size;
   const float blend=delayFadeRemaining>0?1.0f-(float)delayFadeRemaining/(float)delayFadeLength:0.0f;
   for(int c=0;c<channels;++c){
    const float input=b.getSample(c,i);
    const float oldEcho=delayValidSamples>=delayCurrentSamples?delayBuffer.getSample(c,read):0.0f;
    const float newEcho=delayValidSamples>=delayNextSamples?delayBuffer.getSample(c,nextRead):0.0f;
    const float echo=oldEcho+(newEcho-oldEcho)*blend;
    delayBuffer.setSample(c,delayWrite,input+echo*feedback);
    b.setSample(c,i,input*(1.0f-mix)+echo*mix);
   }
   delayWrite=(delayWrite+1)%size;
   delayValidSamples=jmin(size,delayValidSamples+1);
   if(delayFadeRemaining>0 && --delayFadeRemaining==0) delayCurrentSamples=delayNextSamples;
  }
 } else {
  delayValidSamples=0; delayFadeRemaining=0;
  if(delayBuffer.getNumSamples()>1) delayCurrentSamples=delayNextSamples=jlimit(1,delayBuffer.getNumSamples()-1,(int)std::round(p("delayTime")*0.001*sampleRate));
 }
 if(reverbOn){ if(channels>1) reverb.processStereo(b.getWritePointer(0),b.getWritePointer(1),count); else reverb.processMono(b.getWritePointer(0),count); }
 // A parallel, octave-up granular layer feeds its own wet-only reverb.
 // Fixed-size scratch buffers are prepared off the audio thread; larger host blocks are chunked.
 const bool shimmerOn=p("shimmerOn")>0.5f;
 if(shimmerOn && shimmerRing.getNumSamples()>2 && shimmerScratch.getNumSamples()>0){
  Reverb::Parameters sp; sp.roomSize=0.85f; sp.damping=0.35f; sp.wetLevel=1.0f; sp.dryLevel=0.0f; sp.width=1.0f; shimmerReverb.setParameters(sp);
  const int ringSize=shimmerRing.getNumSamples(); const float amount=p("shimmerMix");
  for(int offset=0;offset<count;){
   const int chunk=jmin(shimmerScratch.getNumSamples(),count-offset);
   for(int i=0;i<chunk;++i){
    const double p1=shimmerPhase, p2=std::fmod(p1+0.5,1.0);
    const float weight=(float)(0.5-0.5*std::cos(MathConstants<double>::twoPi*p1));
    for(int c=0;c<channels;++c){
     shimmerRing.setSample(c,shimmerWrite,b.getSample(c,offset+i));
     auto readHead=[&](double headPhase){
      const double delay=(1.0-headPhase)*shimmerWindow;
      if(delay>shimmerValid) return 0.0f;
      double position=(double)shimmerWrite-delay; if(position<0) position+=ringSize;
      const int a=(int)position, next=(a+1)%ringSize; const float frac=(float)(position-a);
      return shimmerRing.getSample(c,a)*(1.0f-frac)+shimmerRing.getSample(c,next)*frac;
     };
     shimmerScratch.setSample(c,i,readHead(p1)*weight+readHead(p2)*(1.0f-weight));
    }
    shimmerWrite=(shimmerWrite+1)%ringSize; shimmerValid=jmin(ringSize-1,shimmerValid+1);
    shimmerPhase+=1.0/shimmerWindow; if(shimmerPhase>=1.0) shimmerPhase-=1.0;
   }
   if(channels>1) shimmerReverb.processStereo(shimmerScratch.getWritePointer(0),shimmerScratch.getWritePointer(1),chunk);
   else shimmerReverb.processMono(shimmerScratch.getWritePointer(0),chunk);
   for(int c=0;c<channels;++c) b.addFrom(c,offset,shimmerScratch,c,0,chunk,amount);
   offset+=chunk;
  }
  shimmerWasOn=true;
 } else if(shimmerWasOn){
  // Discard stale pitch and reverb history on bypass so it cannot reappear later.
  shimmerReverb.reset(); shimmerWrite=shimmerValid=0; shimmerPhase=0; shimmerWasOn=false;
 }

 int pos=visualPos.load(std::memory_order_relaxed); float peak[2]{};
 for(int i=0;i<count;++i){ float left=b.getSample(0,i), right=channels>1?b.getSample(1,i):left;
  visual[(size_t)pos].store(left,std::memory_order_relaxed); visualRight[(size_t)pos].store(right,std::memory_order_relaxed);
  peak[0]=jmax(peak[0],std::abs(left)); peak[1]=jmax(peak[1],std::abs(right)); pos=(pos+1)%visualSize;
 }
 visualPos.store(pos,std::memory_order_release);
 const float decay=std::exp(-(float)count/((float)sampleRate*0.35f));
 for(int c=0;c<2;++c) outputPeak[(size_t)c].store(jmax(peak[c],outputPeak[(size_t)c].load(std::memory_order_relaxed)*decay),std::memory_order_relaxed);
}
double NoiseCraftProcessor::getTailLengthSeconds() const {
 // Conservative estimate: delay repeats to -80 dB, followed by the enabled reverbs.
 // Continuous generation is not a finite tail and host handling varies.
 double tail=jmax((double)p("release"),p("bassOn")>0.5f?2.0:0.0);
 if(p("chorusOn")>0.5f) tail+=0.02;
 if(p("delayOn")>0.5f){
  const double feedback=(double)p("delayFeedback"), seconds=(double)p("delayTime")*0.001;
  tail+=seconds*(feedback>0.0?std::ceil(std::log(0.0001)/std::log(feedback)):1.0);
 }
 if(p("reverbOn")>0.5f) tail+=20.0;
 if(p("shimmerOn")>0.5f) tail+=20.12;
 return tail;
}
void NoiseCraftProcessor::getStateInformation(MemoryBlock& d){ if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,d); }
void NoiseCraftProcessor::setStateInformation(const void* d,int size){
 if(auto xml=getXmlFromBinary(d,size)) if(xml->hasTagName(state.state.getType())) {
  auto tree=ValueTree::fromXml(*xml);
  // Old sessions have no synth/delay parameters. Restore their defaults instead of
  // retaining values from a different project previously loaded into this instance.
  const char* added[]={"chorusOn","chorusMix","chorusDepth","chorusRate","manualMono","manualGlide","pitchBendRange","oscFine1","oscFine2","oscFine3","oscPhase1","oscPhase2","oscPhase3","oscPan1","oscPan2","oscPan3","modOn1","modOn2","modDest1","modDest2","modRate1","modRate2","modDepth1","modDepth2","synthFilterOn","synthFilterType","synthFilterCutoff","synthFilterResonance","synthFilterAmount","synthFilterAttack","synthFilterDecay","synthFilterSustain","synthFilterRelease","generatorLength","generatorSlide","generatorDensity","generatorRandom","generatorSeed","shimmerOn","shimmerMix","bassOn","bassLevel","generatorOn","generatorRoot","generatorScale","generatorInterval","continuousNote","delayOn","delayTime","delayMix","delayFeedback","reverbSize","reverbDamping","noiseOn","synthOn","synthLevel",
   "oscWave1","oscWave2","oscWave3","oscTune1","oscTune2","oscTune3","oscLevel1","oscLevel2","oscLevel3"};
  for(const auto* id:added){
   bool found=false; for(const auto& child:tree) if(child.getProperty("id").toString()==id) { found=true; break; }
   if(!found) if(auto* param=state.getParameter(id)) { ValueTree child("PARAM"); child.setProperty("id",id,nullptr); child.setProperty("value",param->convertFrom0to1(param->getDefaultValue()),nullptr); tree.addChild(child,-1,nullptr); }
  }
  state.replaceState(tree);
 }
}
AudioProcessorEditor* NoiseCraftProcessor::createEditor(){return new NoiseCraftEditor(*this);} 
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new NoiseCraftProcessor();}
