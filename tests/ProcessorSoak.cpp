#include "PluginProcessor.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>

static void setParameter(NoiseCraftProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.state.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

// Offline DSP stress test. Duration is simulated audio time, not wall-clock time.
int main(int argc, char** argv)
{
    const int seconds = argc > 1 ? std::atoi(argv[1]) : 30;
    const int sampleRate = argc > 2 ? std::atoi(argv[2]) : 48000;
    if (seconds < 1 || seconds > 86400 || sampleRate < 8000 || sampleRate > 192000) {
        std::cerr << "Usage: NoiseCraftSoak [audio-seconds 1..86400] [sample-rate 8000..192000]\n";
        return 2;
    }

    NoiseCraftProcessor p;
    setParameter(p,"level",-18); setParameter(p,"noiseOn",1); setParameter(p,"synthOn",1);
    setParameter(p,"generatorOn",1); setParameter(p,"bassOn",1); setParameter(p,"generatorInterval",2);
    setParameter(p,"generatorRandom",0.7f); setParameter(p,"generatorDensity",0.8f);
    setParameter(p,"generatorLength",1); setParameter(p,"generatorSlide",1);
    setParameter(p,"synthFilterOn",1); setParameter(p,"synthFilterCutoff",2500);
    setParameter(p,"synthFilterResonance",0.5f); setParameter(p,"synthFilterAmount",2);
    setParameter(p,"modOn1",1); setParameter(p,"modRate1",0.1f); setParameter(p,"modDepth1",0.5f);
    setParameter(p,"modOn2",1); setParameter(p,"modDest2",2); setParameter(p,"modDepth2",0.5f);
    setParameter(p,"oscLevel2",0.5f); setParameter(p,"oscLevel3",0.3f);
    setParameter(p,"oscFine2",-8); setParameter(p,"oscFine3",9);
    setParameter(p,"oscPan2",-0.6f); setParameter(p,"oscPan3",0.6f);
    setParameter(p,"delayOn",1); setParameter(p,"delayTime",350); setParameter(p,"delayMix",0.3f);
    setParameter(p,"delayFeedback",0.6f); setParameter(p,"reverbOn",1); setParameter(p,"reverbSize",0.8f);
    setParameter(p,"chorusOn",1); setParameter(p,"chorusMix",0.5f); setParameter(p,"chorusDepth",0.8f);
    setParameter(p,"shimmerOn",1); setParameter(p,"shimmerMix",0.2f);
    p.prepareToPlay((double)sampleRate, 64); // Exercise blocks larger than the host's estimate.

    constexpr int sizes[] = {64, 257, 512, 1024};
    juce::AudioBuffer<float> storage(2,1024);
    juce::MidiBuffer midi;
    const std::int64_t total = (std::int64_t)seconds * sampleRate;
    std::int64_t processed=0, nextEvent=0;
    int blockIndex=0, lastNote=-1;
    float maxPeak=0.0f;
    const auto start=std::chrono::steady_clock::now();
    while(processed<total){
        const int n=(int)std::min<std::int64_t>(sizes[blockIndex++ % 4],total-processed);
        juce::AudioBuffer<float> block(storage.getArrayOfWritePointers(),2,n);
        midi.clear();
        if(processed>=nextEvent){
            if(lastNote>=0) midi.addEvent(juce::MidiMessage::noteOff(1,lastNote),0);
            lastNote=60+(int)((nextEvent/sampleRate)%8);
            midi.addEvent(juce::MidiMessage::noteOn(1,lastNote,(juce::uint8)80),0);
            const bool alternate=((nextEvent/sampleRate)%2)!=0;
            setParameter(p,"cutoff",alternate?2000.0f:10000.0f);
            setParameter(p,"delayTime",alternate?240.0f:470.0f);
            nextEvent+=sampleRate;
        }
        p.processBlock(block,midi);
        for(int c=0;c<2;++c) for(int i=0;i<n;++i){
            const float x=block.getSample(c,i);
            if(!std::isfinite(x)){
                std::cerr << "Non-finite sample at " << (processed+i) << " channel " << c << '\n';
                return 1;
            }
            maxPeak=std::max(maxPeak,std::abs(x));
        }
        processed+=n;
    }
    const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout << "Processed " << seconds << " s at " << sampleRate << " Hz in " << elapsed
              << " s; offline real-time factor=" << seconds/elapsed
              << "; peak=" << maxPeak << "\n";
    // Peak is reported, not limited or treated as a pass/fail clipping threshold.
    return 0;
}
