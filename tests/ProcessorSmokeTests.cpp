#include "PluginProcessor.h"
#include <cmath>
#include <iostream>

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
    return ok ? 0 : 1;
}
