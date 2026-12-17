#include "PluginProcessor.h"
#include <cmath>
#include <iostream>

// Expose JUCE's binary state helpers only to the migration test.
struct StateAccess : NoiseCraftProcessor {
    using juce::AudioProcessor::getXmlFromBinary;
    using juce::AudioProcessor::copyXmlToBinary;
};

static void setParameter(NoiseCraftProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.state.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

static float peak(const juce::AudioBuffer<float>& buffer)
{
    return juce::jmax(buffer.getMagnitude(0, 0, buffer.getNumSamples()),
                      buffer.getMagnitude(1, 0, buffer.getNumSamples()));
}

int main()
{
    NoiseCraftProcessor processor;
    processor.prepareToPlay(44100.0, 512);
    setParameter(processor, "filterOn", 0);
    setParameter(processor, "reverbOn", 0);
    setParameter(processor, "level", -12);
    juce::AudioBuffer<float> buffer(2, 512);
    juce::MidiBuffer midi;
    auto check = [](bool condition, const char* message) {
        if (!condition) std::cerr << "FAIL: " << message << '\n';
        return condition;
    };
    bool ok = true;
    setParameter(processor, "mode", 1);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "MIDI mode without notes must be silent");
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), 0);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "MIDI note must produce sound");
    midi.clear();
    midi.addEvent(juce::MidiMessage::allSoundOff(1), 0);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "All Sound Off must stop voices");
    midi.clear();
    setParameter(processor, "mode", 2);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "Layered mode must include continuous noise");
    setParameter(processor, "mode", 0);
    setParameter(processor, "delayOn", 1);
    setParameter(processor, "delayTime", 20);
    setParameter(processor, "delayMix", 1);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "Fully wet delay must initially be silent");
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "Delay must produce an echo after its delay time");
    setParameter(processor, "delayOn", 0);
    processor.processBlock(buffer, midi);
    setParameter(processor, "delayOn", 1);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "Bypassing delay must invalidate old echoes");
    setParameter(processor, "delayOn", 0);
    setParameter(processor, "noiseOn", 0);
    setParameter(processor, "synthOn", 1);
    setParameter(processor, "synthLevel", 0);
    processor.prepareToPlay(44100.0, 512);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "Synth without MIDI notes must be silent");
    midi.addEvent(juce::MidiMessage::noteOn(1, 69, (juce::uint8) 100), 0);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "Synth must respond to MIDI even in Continuous noise mode");
    midi.clear();
    midi.addEvent(juce::MidiMessage::allSoundOff(1), 0);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "All Sound Off must stop the synth");
    midi.clear();
    // The internal generator must work without MIDI and must not stop manual voices.
    setParameter(processor, "release", 0.001f);
    setParameter(processor, "generatorOn", 1);
    setParameter(processor, "generatorInterval", 2);
    setParameter(processor, "generatorRoot", 3);
    setParameter(processor, "generatorScale", 2);
    processor.prepareToPlay(44100.0, 512);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "Internal generator must play without external MIDI");
    midi.addEvent(juce::MidiMessage::noteOn(1, 69, (juce::uint8) 100), 0);
    processor.processBlock(buffer, midi);
    midi.clear();
    setParameter(processor, "generatorOn", 0);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "Stopping auto notes must not stop a held manual MIDI note");
    midi.addEvent(juce::MidiMessage::allSoundOff(1), 0);
    processor.processBlock(buffer, midi);
    midi.clear();
    ok &= check(peak(buffer) == 0, "Stopped generator and manual notes must fall silent");
    // Bass must play without the synth or noise layers, then fade after stopping.
    setParameter(processor, "synthOn", 0);
    setParameter(processor, "bassOn", 1);
    setParameter(processor, "bassLevel", -6);
    setParameter(processor, "generatorOn", 1);
    processor.prepareToPlay(44100.0, 512);
    processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) > 0, "Auto bass must play without synth or noise");
    setParameter(processor, "generatorOn", 0);
    for(int i=0;i<180;++i) processor.processBlock(buffer, midi);
    ok &= check(peak(buffer) == 0, "Bass release must eventually fall silent");
    setParameter(processor, "bassOn", 0);
    setParameter(processor, "synthOn", 1);
    // Capture two repeats from an isolated synth note and verify the feedback ratio.
    setParameter(processor, "delayOn", 1);
    setParameter(processor, "delayFeedback", 0.6f);
    setParameter(processor, "delayMix", 1);
    processor.prepareToPlay(44100.0, 512);
    midi.addEvent(juce::MidiMessage::noteOn(1, 69, (juce::uint8) 100), 0);
    processor.processBlock(buffer, midi);
    midi.clear();
    midi.addEvent(juce::MidiMessage::allSoundOff(1), 0);
    processor.processBlock(buffer, midi);
    const float firstEcho=buffer.getSample(0, 488); // sample 1000, after 882-sample delay
    midi.clear();
    processor.processBlock(buffer, midi);
    processor.processBlock(buffer, midi);
    const float secondEcho=buffer.getSample(0, 346); // sample 1882
    ok &= check(std::abs(firstEcho) > 1.0e-6f && std::abs(secondEcho - firstEcho*0.6f) < 1.0e-5f,
                "Delay feedback must control subsequent repeats");
    setParameter(processor, "pitchBendRange", 12);
    setParameter(processor, "reverbSize", 0.8f);
    setParameter(processor, "reverbDamping", 0.3f);
    juce::MemoryBlock state;
    processor.getStateInformation(state);
    NoiseCraftProcessor restored;
    restored.setStateInformation(state.getData(), (int) state.getSize());
    ok &= check(std::abs(restored.state.getRawParameterValue("delayTime")->load() - 20.0f) < 0.01f,
                "Delay time must survive state save and restore");
    ok &= check(restored.state.getRawParameterValue("synthOn")->load() > 0.5f,
                "Synth state must survive save and restore");
    ok &= check(std::abs(restored.state.getRawParameterValue("delayFeedback")->load() - 0.6f) < 0.001f
                && std::abs(restored.state.getRawParameterValue("reverbSize")->load() - 0.8f) < 0.001f
                && std::abs(restored.state.getRawParameterValue("reverbDamping")->load() - 0.3f) < 0.001f,
                "Space FX settings must survive save and restore");
    ok &= check(restored.state.getRawParameterValue("generatorRoot")->load() == 3.0f
                && restored.state.getRawParameterValue("generatorScale")->load() == 2.0f
                && restored.state.getRawParameterValue("generatorInterval")->load() == 2.0f,
                "Generator settings must survive save and restore");
    ok &= check(std::abs(restored.state.getRawParameterValue("bassLevel")->load() + 6.0f) < 0.01f,
                "Bass level must survive save and restore");
    ok &= check(restored.state.getRawParameterValue("pitchBendRange")->load()==12,
                "Pitch bend range must survive state save and restore");
    // Compare a dry synth with the same synth plus the parallel shimmer, including
    // host blocks larger than the expected maximum passed to prepareToPlay.
    NoiseCraftProcessor dry, shimmering;
    for(auto* p : {&dry, &shimmering}) {
        setParameter(*p, "noiseOn", 0); setParameter(*p, "synthOn", 1);
        setParameter(*p, "reverbOn", 0); setParameter(*p, "delayOn", 0);
        setParameter(*p, "synthLevel", 0); p->prepareToPlay(44100.0, 64);
    }
    setParameter(shimmering, "shimmerOn", 1);
    setParameter(shimmering, "shimmerMix", 0.5f);
    juce::AudioBuffer<float> dryBuffer(2,512), wetBuffer(2,512);
    juce::MidiBuffer dryMidi, wetMidi;
    dryMidi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    wetMidi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    float maxDifference=0;
    bool finite=true;
    for(int block=0;block<150;++block){
        dry.processBlock(dryBuffer,dryMidi); shimmering.processBlock(wetBuffer,wetMidi);
        dryMidi.clear(); wetMidi.clear();
        for(int i=0;i<512;++i){
            const float a=dryBuffer.getSample(0,i), b=wetBuffer.getSample(0,i);
            finite &= std::isfinite(b);
            maxDifference=juce::jmax(maxDifference,std::abs(a-b));
        }
    }
    ok &= check(finite && maxDifference>1.0e-6f, "Shimmer must add a finite wet signal");
    setParameter(shimmering, "shimmerOn", 0);
    dry.processBlock(dryBuffer,dryMidi); shimmering.processBlock(wetBuffer,wetMidi);
    float bypassDifference=0;
    for(int i=0;i<512;++i) bypassDifference=juce::jmax(bypassDifference,std::abs(dryBuffer.getSample(0,i)-wetBuffer.getSample(0,i)));
    ok &= check(bypassDifference<1.0e-6f, "Shimmer bypass must leave the dry signal unchanged");
    // Auto-note settings must reproduce output for a given seed and react to slide.
    NoiseCraftProcessor a, same, otherSeed, noSlide;
    for(auto* p : {&a,&same,&otherSeed,&noSlide}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"generatorOn",1);
        setParameter(*p,"reverbOn",0); setParameter(*p,"delayOn",0); setParameter(*p,"shimmerOn",0);
        setParameter(*p,"generatorInterval",2); setParameter(*p,"generatorLength",1);
        setParameter(*p,"generatorDensity",1); setParameter(*p,"generatorRandom",1);
        setParameter(*p,"generatorSeed",12345); setParameter(*p,"generatorSlide",1);
        setParameter(*p,"sustain",1); p->prepareToPlay(8000.0,512);
    }
    setParameter(otherSeed,"generatorSeed",24680);
    setParameter(noSlide,"generatorSlide",0);
    juce::AudioBuffer<float> aa(2,512), bb(2,512), cc(2,512), dd(2,512);
    juce::MidiBuffer empty;
    float sameDiff=0, seedDiff=0, slideDiff=0, transitionPeak=0;
    for(int block=0;block<80;++block){
        a.processBlock(aa,empty); same.processBlock(bb,empty); otherSeed.processBlock(cc,empty); noSlide.processBlock(dd,empty);
        for(int i=0;i<512;++i){
            float x=aa.getSample(0,i);
            sameDiff=juce::jmax(sameDiff,std::abs(x-bb.getSample(0,i)));
            seedDiff=juce::jmax(seedDiff,std::abs(x-cc.getSample(0,i)));
            if(block*512+i>=16000){ slideDiff=juce::jmax(slideDiff,std::abs(x-dd.getSample(0,i))); }
            if(block*512+i>=16000 && block*512+i<16128) transitionPeak=juce::jmax(transitionPeak,std::abs(x));
        }
    }
    ok &= check(sameDiff<1.0e-7f && seedDiff>1.0e-5f, "Seed must reproduce or change automatic notes");
    ok &= check(slideDiff>1.0e-5f && transitionPeak>1.0e-5f, "Legato slide must glide without a silent transition");
    setParameter(a,"generatorDensity",0); a.prepareToPlay(8000.0,512); a.processBlock(aa,empty);
    ok &= check(peak(aa)==0, "Zero density must produce rests");
    // MIDI channels, duplicate notes and sustain should not interfere with one another.
    NoiseCraftProcessor midiTest;
    setParameter(midiTest,"noiseOn",0); setParameter(midiTest,"synthOn",1); setParameter(midiTest,"mode",1);
    setParameter(midiTest,"reverbOn",0); setParameter(midiTest,"delayOn",0);
    setParameter(midiTest,"attack",0.001f); setParameter(midiTest,"release",0.001f);
    midiTest.prepareToPlay(44100.0,512);
    juce::AudioBuffer<float> mb(2,512); juce::MidiBuffer events;
    events.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    events.addEvent(juce::MidiMessage::noteOn(2,69,(juce::uint8)100),0);
    midiTest.processBlock(mb,events); events.clear();
    events.addEvent(juce::MidiMessage::allSoundOff(1),0);
    events.addEvent(juce::MidiMessage::noteOff(1,69),0);
    midiTest.processBlock(mb,events); events.clear();
    ok &= check(peak(mb)>0, "Channel 1 note-off and panic must not stop channel 2");
    events.addEvent(juce::MidiMessage::allSoundOff(2),0);
    midiTest.processBlock(mb,events); events.clear();
    ok &= check(peak(mb)==0, "Channel 2 panic must stop its notes");
    events.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    events.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),1);
    midiTest.processBlock(mb,events); events.clear();
    events.addEvent(juce::MidiMessage::noteOff(1,69),0);
    midiTest.processBlock(mb,events); events.clear();
    ok &= check(peak(mb)>0, "A repeated note must remain held after the first note-off");
    events.addEvent(juce::MidiMessage::allSoundOff(1),0);
    midiTest.processBlock(mb,events); events.clear();
    events.addEvent(juce::MidiMessage::controllerEvent(1,64,127),0);
    events.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    midiTest.processBlock(mb,events); events.clear();
    events.addEvent(juce::MidiMessage::noteOff(1,69),0);
    midiTest.processBlock(mb,events); events.clear();
    ok &= check(peak(mb)>0, "Sustain pedal must hold released notes");
    events.addEvent(juce::MidiMessage::controllerEvent(1,64,0),0);
    midiTest.processBlock(mb,events); events.clear();
    ok &= check(mb.getMagnitude(0,448,64)==0, "Releasing sustain must release notes");

    // A sudden level change ramps instead of jumping to the final gain in one sample.
    setParameter(midiTest,"level",-60); midiTest.prepareToPlay(44100.0,512);
    events.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    for(int i=0;i<4;++i){midiTest.processBlock(mb,events); events.clear();}
    setParameter(midiTest,"level",0);
    midiTest.processBlock(mb,events); const float duringRamp=peak(mb);
    midiTest.processBlock(mb,events); const float afterRamp=peak(mb);
    ok &= check(afterRamp>0 && duringRamp<afterRamp*0.75f, "Level changes must be smoothed over time");
    // Changing delay time must start at the previous read head rather than jump.
    NoiseCraftProcessor delayReference, delayChanged;
    for(auto* p : {&delayReference,&delayChanged}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
        setParameter(*p,"delayOn",1); setParameter(*p,"delayMix",1); setParameter(*p,"delayFeedback",0);
        setParameter(*p,"delayTime",100); p->prepareToPlay(8000.0,512);
    }
    juce::AudioBuffer<float> ref(2,512), changed(2,512); juce::MidiBuffer refEvents, changedEvents;
    refEvents.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    changedEvents.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    for(int i=0;i<8;++i){
        delayReference.processBlock(ref,refEvents); delayChanged.processBlock(changed,changedEvents);
        refEvents.clear(); changedEvents.clear();
    }
    setParameter(delayChanged,"delayTime",137);
    delayReference.processBlock(ref,refEvents); delayChanged.processBlock(changed,changedEvents);
    const float initialJump=std::abs(ref.getSample(0,0)-changed.getSample(0,0));
    float changePeak=0;
    for(int i=0;i<512;++i) changePeak=juce::jmax(changePeak,std::abs(ref.getSample(0,i)-changed.getSample(0,i)));
    ok &= check(initialJump<1.0e-7f && changePeak>1.0e-5f, "Delay time changes must crossfade from the old head");
    NoiseCraftProcessor tailTest;
    setParameter(tailTest,"reverbOn",0); setParameter(tailTest,"shimmerOn",0); setParameter(tailTest,"delayOn",0);
    setParameter(tailTest,"release",1);
    const double dryTail=tailTest.getTailLengthSeconds();
    setParameter(tailTest,"delayTime",2000); setParameter(tailTest,"delayFeedback",0.9f); setParameter(tailTest,"delayOn",1);
    ok &= check(dryTail>=1 && tailTest.getTailLengthSeconds()>170, "Reported tail must account for long delay feedback");
    // Simulate a project saved before synth, shimmer and generator controls existed.
    StateAccess oldSource;
    setParameter(oldSource,"level",-21);
    juce::MemoryBlock oldBinary;
    oldSource.getStateInformation(oldBinary);
    auto oldXml=StateAccess::getXmlFromBinary(oldBinary.getData(),(int)oldBinary.getSize());
    ok &= check(oldXml!=nullptr, "Saved state must contain valid XML");
    if(oldXml!=nullptr){
        auto legacy=juce::ValueTree::fromXml(*oldXml);
        for(int i=legacy.getNumChildren()-1;i>=0;--i){
            const auto id=legacy.getChild(i).getProperty("id").toString();
            if(id=="synthOn" || id=="shimmerOn" || id=="generatorLength" || id=="synthFilterOn" || id=="modOn1" || id=="modOn2" || id=="oscPan1" || id=="pitchBendRange" || id=="manualMono" || id=="manualGlide" || id=="chorusOn" || id=="chorusMix") legacy.removeChild(i,nullptr);
        }
        juce::MemoryBlock legacyBinary;
        if(auto xml=legacy.createXml()) StateAccess::copyXmlToBinary(*xml,legacyBinary);
        StateAccess target;
        setParameter(target,"synthOn",1); setParameter(target,"shimmerOn",1); setParameter(target,"generatorLength",0.2f); setParameter(target,"synthFilterOn",1); setParameter(target,"modOn1",1); setParameter(target,"modOn2",1); setParameter(target,"oscPan1",0.7f); setParameter(target,"pitchBendRange",24); setParameter(target,"manualMono",1); setParameter(target,"manualGlide",4); setParameter(target,"chorusOn",1); setParameter(target,"chorusMix",0.9f);
        target.setStateInformation(legacyBinary.getData(),(int)legacyBinary.getSize());
        ok &= check(target.state.getRawParameterValue("synthOn")->load()==0
                    && target.state.getRawParameterValue("shimmerOn")->load()==0
                    && target.state.getRawParameterValue("synthFilterOn")->load()==0
                    && target.state.getRawParameterValue("modOn1")->load()==0
                    && target.state.getRawParameterValue("modOn2")->load()==0
                    && std::abs(target.state.getRawParameterValue("oscPan1")->load())<0.001f
                    && target.state.getRawParameterValue("pitchBendRange")->load()==2
                    && target.state.getRawParameterValue("chorusOn")->load()==0
                    && std::abs(target.state.getRawParameterValue("chorusMix")->load()-0.3f)<0.001f
                    && target.state.getRawParameterValue("manualMono")->load()==0
                    && std::abs(target.state.getRawParameterValue("manualGlide")->load()-0.3f)<0.001f
                    && std::abs(target.state.getRawParameterValue("generatorLength")->load()-0.8f)<0.001f
                    && std::abs(target.state.getRawParameterValue("level")->load()+21.0f)<0.01f,
                    "Older states must keep existing values and default missing parameters");
    }
    // Compare filter types on the same 440 Hz synth note after settling.
    NoiseCraftProcessor bypass, lowpass, highpass, envFilter;
    for(auto* p : {&bypass,&lowpass,&highpass,&envFilter}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1);
        setParameter(*p,"reverbOn",0); setParameter(*p,"delayOn",0); setParameter(*p,"shimmerOn",0);
        setParameter(*p,"synthFilterCutoff",200); setParameter(*p,"synthFilterResonance",0);
        setParameter(*p,"synthFilterSustain",1); setParameter(*p,"synthFilterAttack",0.001f);
        setParameter(*p,"synthFilterDecay",0.001f); setParameter(*p,"sustain",1);
    }
    setParameter(lowpass,"synthFilterOn",1); setParameter(highpass,"synthFilterOn",1);
    setParameter(highpass,"synthFilterType",2); setParameter(envFilter,"synthFilterOn",1);
    setParameter(envFilter,"synthFilterAmount",4);
    for(auto* p : {&bypass,&lowpass,&highpass,&envFilter}) p->prepareToPlay(44100.0,512);
    juce::AudioBuffer<float> ba(2,512), bl(2,512), bh(2,512), be(2,512);
    juce::MidiBuffer filterMidi;
    filterMidi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    for(int block=0;block<60;++block){
        bypass.processBlock(ba,filterMidi); lowpass.processBlock(bl,filterMidi);
        highpass.processBlock(bh,filterMidi); envFilter.processBlock(be,filterMidi); filterMidi.clear();
    }
    const float dryRms=ba.getRMSLevel(0,0,512), lowRms=bl.getRMSLevel(0,0,512);
    ok &= check(dryRms>0 && lowRms<dryRms*0.4f && bh.getRMSLevel(0,0,512)>dryRms*0.6f,
                "Synth low-pass and high-pass must have distinct frequency responses");
    ok &= check(be.getRMSLevel(0,0,512)>lowRms*2.0f,
                "Filter envelope amount must modulate synth cutoff");
    // The two synth LFOs must affect their selected destinations independently.
    NoiseCraftProcessor modBase, modAmp, modPan, modFilter, modBoth;
    for(auto* p : {&modBase,&modAmp,&modPan,&modFilter,&modBoth}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
        setParameter(*p,"delayOn",0); setParameter(*p,"shimmerOn",0); setParameter(*p,"sustain",1);
        setParameter(*p,"synthFilterOn",1); setParameter(*p,"synthFilterCutoff",800);
        setParameter(*p,"modRate1",5); setParameter(*p,"modDepth1",1);
        setParameter(*p,"modRate2",2); setParameter(*p,"modDepth2",1);
    }
    setParameter(modAmp,"modOn1",1); setParameter(modAmp,"modDest1",1);
    setParameter(modPan,"modOn1",1); setParameter(modPan,"modDest1",2);
    setParameter(modFilter,"modOn1",1); setParameter(modFilter,"modDest1",0);
    setParameter(modBoth,"modOn2",1); setParameter(modBoth,"modDest2",1);
    for(auto* p : {&modBase,&modAmp,&modPan,&modFilter,&modBoth}) p->prepareToPlay(44100.0,512);
    juce::AudioBuffer<float> mbase(2,512), mamp(2,512), mpan(2,512), mfilter(2,512), mboth(2,512);
    juce::MidiBuffer modMidi;
    modMidi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    float ampDiff=0, panDiff=0, filterDiff=0, lfo2Diff=0;
    for(int block=0;block<100;++block){
        modBase.processBlock(mbase,modMidi); modAmp.processBlock(mamp,modMidi);
        modPan.processBlock(mpan,modMidi); modFilter.processBlock(mfilter,modMidi); modBoth.processBlock(mboth,modMidi); modMidi.clear();
        for(int i=0;i<512;++i){
            const float x=mbase.getSample(0,i);
            ampDiff=juce::jmax(ampDiff,std::abs(x-mamp.getSample(0,i)));
            panDiff=juce::jmax(panDiff,std::abs(mpan.getSample(0,i)-mpan.getSample(1,i)));
            filterDiff=juce::jmax(filterDiff,std::abs(x-mfilter.getSample(0,i)));
            lfo2Diff=juce::jmax(lfo2Diff,std::abs(x-mboth.getSample(0,i)));
        }
    }
    ok &= check(ampDiff>1.0e-5f && panDiff>1.0e-5f && filterDiff>1.0e-5f && lfo2Diff>1.0e-5f,
                "Both synth LFOs must modulate their chosen destinations");
    // Oscillator fine tuning, initial phase and stereo placement (including filter).
    NoiseCraftProcessor oscBase, oscFine, oscPhase, oscLeft;
    for(auto* p : {&oscBase,&oscFine,&oscPhase,&oscLeft}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
        setParameter(*p,"delayOn",0); setParameter(*p,"shimmerOn",0); setParameter(*p,"sustain",1);
    }
    setParameter(oscFine,"oscFine1",100); setParameter(oscPhase,"oscPhase1",0.25f);
    setParameter(oscLeft,"oscPan1",-1); setParameter(oscLeft,"synthFilterOn",1);
    for(auto* p : {&oscBase,&oscFine,&oscPhase,&oscLeft}) p->prepareToPlay(44100.0,512);
    juce::AudioBuffer<float> ob(2,512), of(2,512), op(2,512), ol(2,512); juce::MidiBuffer om;
    om.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    oscBase.processBlock(ob,om); oscFine.processBlock(of,om); oscPhase.processBlock(op,om); oscLeft.processBlock(ol,om);
    float fineDiff=0;
    for(int i=0;i<512;++i) fineDiff=juce::jmax(fineDiff,std::abs(ob.getSample(0,i)-of.getSample(0,i)));
    ok &= check(fineDiff>1.0e-5f, "Oscillator fine tuning must change pitch");
    ok &= check(std::abs(op.getSample(0,0))>1.0e-7f && std::abs(ob.getSample(0,0))<1.0e-7f,
                "Oscillator initial phase must affect the start of a note");
    ok &= check(ol.getMagnitude(0,0,512)>1.0e-5f && ol.getMagnitude(1,0,512)<1.0e-7f,
                "Oscillator pan must survive the stereo synth filter");
    {
    // Pitch wheel is sample-accurate, channel-local and applies before note-on.
    NoiseCraftProcessor bend, reference, isolated, reset;
    for(auto* p : {&bend,&reference,&isolated,&reset}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1);
        setParameter(*p,"reverbOn",0); setParameter(*p,"delayOn",0);
        setParameter(*p,"shimmerOn",0); setParameter(*p,"synthFilterOn",0);
        p->prepareToPlay(44100.0,512);
    }
    juce::AudioBuffer<float> bb(2,512), br(2,512), bi(2,512), bx(2,512);
    juce::MidiBuffer bm, rm, im, xm;
    bm.addEvent(juce::MidiMessage::pitchWheel(1,0),0);
    bm.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    rm.addEvent(juce::MidiMessage::noteOn(1,67,(juce::uint8)100),0);
    im.addEvent(juce::MidiMessage::pitchWheel(2,0),0);
    im.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    xm.addEvent(juce::MidiMessage::pitchWheel(1,0),0);
    xm.addEvent(juce::MidiMessage::controllerEvent(1,121,0),0);
    xm.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    bend.processBlock(bb,bm); reference.processBlock(br,rm); isolated.processBlock(bi,im); reset.processBlock(bx,xm);
    float samePitch=0, resetDiff=0, changed=0;
    for(int i=0;i<512;++i){
        samePitch=juce::jmax(samePitch,std::abs(bb.getSample(0,i)-br.getSample(0,i)));
        resetDiff=juce::jmax(resetDiff,std::abs(bi.getSample(0,i)-bx.getSample(0,i)));
        changed=juce::jmax(changed,std::abs(bb.getSample(0,i)-bi.getSample(0,i)));
    }
    ok &= check(samePitch<1.0e-6f && changed>1.0e-5f, "Pitch wheel before note-on must bend by two semitones");
    ok &= check(resetDiff<1.0e-7f, "Pitch wheel must be channel-local and CC121 must centre it");
    // An event in the middle of a block cannot alter earlier samples.
    NoiseCraftProcessor timed, untouched;
    for(auto* p : {&timed,&untouched}){
        setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
        p->prepareToPlay(44100.0,512);
    }
    juce::MidiBuffer tm, um;
    tm.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    tm.addEvent(juce::MidiMessage::pitchWheel(1,16383),256);
    um.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
    timed.processBlock(bb,tm); untouched.processBlock(br,um);
    float before=0, after=0;
    for(int i=0;i<512;++i){
        float diff=std::abs(bb.getSample(0,i)-br.getSample(0,i));
        if(i<=256) before=juce::jmax(before,diff); else after=juce::jmax(after,diff);
    }
    ok &= check(before<1.0e-7f && after>1.0e-5f, "Pitch wheel must affect held notes at its MIDI sample offset");
    }
    {
        NoiseCraftProcessor octave, octaveReference;
        for(auto* p : {&octave,&octaveReference}){
            setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1);
            setParameter(*p,"reverbOn",0); setParameter(*p,"pitchBendRange",12);
            p->prepareToPlay(44100.0,512);
        }
        juce::AudioBuffer<float> octaveAudio(2,512), octaveRefAudio(2,512); juce::MidiBuffer octaveMidi, octaveRefMidi;
        octaveMidi.addEvent(juce::MidiMessage::pitchWheel(1,0),0);
        octaveMidi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
        octaveRefMidi.addEvent(juce::MidiMessage::noteOn(1,57,(juce::uint8)100),0);
        octave.processBlock(octaveAudio,octaveMidi); octaveReference.processBlock(octaveRefAudio,octaveRefMidi);
        float octaveDiff=0; for(int i=0;i<512;++i) octaveDiff=juce::jmax(octaveDiff,std::abs(octaveAudio.getSample(0,i)-octaveRefAudio.getSample(0,i)));
        ok &= check(octaveDiff<1.0e-6f,"Pitch bend range of twelve semitones must produce an octave");
        // Compare a wheel moved with range zero, then automated to an octave,
        // against an identical voice receiving the same wheel at the block boundary.
        NoiseCraftProcessor automated, wheelAtBoundary;
        for(auto* p : {&automated,&wheelAtBoundary}){
            setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1);
            setParameter(*p,"reverbOn",0); setParameter(*p,"pitchBendRange",0);
            p->prepareToPlay(44100.0,512);
        }
        juce::AudioBuffer<float> a(2,512), b(2,512); juce::MidiBuffer am, bm;
        am.addEvent(juce::MidiMessage::pitchWheel(1,0),0);
        am.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
        bm.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
        automated.processBlock(a,am); wheelAtBoundary.processBlock(b,bm);
        float diff=0; for(int i=0;i<512;++i) diff=juce::jmax(diff,std::abs(a.getSample(0,i)-b.getSample(0,i)));
        ok &= check(diff<1.0e-7f,"Zero pitch bend range must disable bending");
        am.clear(); bm.clear(); setParameter(automated,"pitchBendRange",12); setParameter(wheelAtBoundary,"pitchBendRange",12);
        bm.addEvent(juce::MidiMessage::pitchWheel(1,0),0);
        automated.processBlock(a,am); wheelAtBoundary.processBlock(b,bm);
        diff=0; for(int i=0;i<512;++i) diff=juce::jmax(diff,std::abs(a.getSample(0,i)-b.getSample(0,i)));
        ok &= check(diff<1.0e-7f,"Changing range must update the currently held pitch wheel");
    }
    {
        NoiseCraftProcessor legato, held;
        for(auto* p : {&legato,&held}){
            setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
            setParameter(*p,"manualMono",1); setParameter(*p,"manualGlide",1);
            setParameter(*p,"sustain",1); p->prepareToPlay(8000.0,512);
        }
        juce::AudioBuffer<float> a(2,512), b(2,512); juce::MidiBuffer ma, mb;
        ma.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
        mb.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
        legato.processBlock(a,ma); held.processBlock(b,mb); ma.clear(); mb.clear();
        ma.addEvent(juce::MidiMessage::noteOn(1,81,(juce::uint8)100),0);
        legato.processBlock(a,ma); held.processBlock(b,mb);
        float changedPitch=0; for(int i=0;i<512;++i) changedPitch=juce::jmax(changedPitch,std::abs(a.getSample(0,i)-b.getSample(0,i)));
        ok &= check(std::abs(a.getSample(0,0)-b.getSample(0,0))<1.0e-7f && changedPitch>1.0e-5f,
                    "Overlapping MIDI notes must glide without restarting phase or envelope");
        ma.clear(); ma.addEvent(juce::MidiMessage::noteOff(1,81),0);
        legato.processBlock(a,ma); ma.clear(); ma.addEvent(juce::MidiMessage::noteOff(1,69),0);
        legato.processBlock(a,ma); ma.clear();
        for(int i=0;i<10;++i) legato.processBlock(a,ma);
        ok &= check(peak(a)<1.0e-7f,"Releasing last held legato key must release the voice");
    }
    {
        NoiseCraftProcessor shortGate, fullGate;
        for(auto* p : {&shortGate,&fullGate}){
            setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
            setParameter(*p,"generatorOn",1); setParameter(*p,"generatorSlide",1);
            setParameter(*p,"generatorInterval",2); setParameter(*p,"generatorDensity",1);
            p->prepareToPlay(8000.0,512);
        }
        setParameter(shortGate,"generatorLength",0.25f); setParameter(fullGate,"generatorLength",1);
        juce::AudioBuffer<float> a(2,512), b(2,512); juce::MidiBuffer empty; float difference=0, latePeak=0;
        for(int n=0;n<40;++n){shortGate.processBlock(a,empty); fullGate.processBlock(b,empty);
            for(int i=0;i<512;++i) difference=juce::jmax(difference,std::abs(a.getSample(0,i)-b.getSample(0,i)));
            if(n==25) latePeak=peak(a);
        }
        ok &= check(difference<1.0e-7f && latePeak>1.0e-5f,
                    "Auto slide must connect consecutive notes even when Length is below one");
    }
    {
        // Chorus must widen an initially mono synth and remain independent of block size.
        auto wide=std::make_unique<NoiseCraftProcessor>(); auto blocks=std::make_unique<NoiseCraftProcessor>();
        for(auto* p : {wide.get(),blocks.get()}){
            setParameter(*p,"noiseOn",0); setParameter(*p,"synthOn",1); setParameter(*p,"reverbOn",0);
            setParameter(*p,"chorusOn",1); setParameter(*p,"chorusMix",1); setParameter(*p,"chorusDepth",1);
            setParameter(*p,"chorusRate",0.4f); p->prepareToPlay(8000.0,64);
        }
        juce::AudioBuffer<float> large(2,256), small(2,64); juce::MidiBuffer first, none;
        first.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
        float stereoDifference=0, blockDifference=0;
        for(int n=0;n<40;++n){
            wide->processBlock(large,n==0?first:none);
            for(int q=0;q<4;++q){
                blocks->processBlock(small,n==0 && q==0?first:none);
                for(int i=0;i<64;++i){
                    blockDifference=juce::jmax(blockDifference,std::abs(large.getSample(0,q*64+i)-small.getSample(0,i)));
                    stereoDifference=juce::jmax(stereoDifference,std::abs(large.getSample(0,q*64+i)-large.getSample(1,q*64+i)));
                }
            }
        }
        ok &= check(stereoDifference>1.0e-5f && blockDifference<1.0e-6f,"Chorus must create stereo width and be block-size independent");
        juce::MemoryBlock saved; wide->getStateInformation(saved);
        auto restoredChorus=std::make_unique<NoiseCraftProcessor>(); restoredChorus->setStateInformation(saved.getData(),(int)saved.getSize());
        ok &= check(restoredChorus->state.getRawParameterValue("chorusOn")->load()>0.5f && restoredChorus->state.getRawParameterValue("chorusMix")->load()==1.0f,
                    "Chorus settings must survive state save and restore");
    }
    return ok ? 0 : 1;
}
