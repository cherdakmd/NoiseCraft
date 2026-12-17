#pragma once
#include <JuceHeader.h>
#include <array>
#include <cstdint>

class NoiseCraftProcessor : public juce::AudioProcessor {
public:
 NoiseCraftProcessor();
 void prepareToPlay(double, int) override;
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override;
 bool hasEditor() const override { return true; }
 const juce::String getName() const override { return "NoiseCraft"; }
 bool acceptsMidi() const override { return true; }
 bool producesMidi() const override { return false; }
 double getTailLengthSeconds() const override;
 int getNumPrograms() override { return 1; }
 int getCurrentProgram() override { return 0; }
 void setCurrentProgram(int) override {}
 const juce::String getProgramName(int) override { return {}; }
 void changeProgramName(int, const juce::String&) override {}
 void getStateInformation(juce::MemoryBlock&) override;
 void setStateInformation(const void*, int) override;
 static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
 juce::AudioProcessorValueTreeState state;
 // Lock-free snapshots for the visualizer. Individual samples need not form a transaction.
 static constexpr int visualSize = 2048;
 std::array<std::atomic<float>, visualSize> visual {}, visualRight {};
 std::array<std::atomic<float>, 2> outputPeak {};
 std::atomic<int> visualPos {0};
private:
 struct Noise { float pink[7] {}, brown = 0; float next(int type, juce::Random&); };
 struct Voice { int note = -1, channel = 0; bool keyDown = false; float velocity = 0; juce::ADSR env, synthFilterEnv; std::array<float,2> synthFilterState1{}, synthFilterState2{}; Noise noise[2]; float filter[2] {}; double oscPhase[3] {}; double frequency = 0, glideTarget = 0, glideMultiplier = 1; int glideRemaining = 0; unsigned long age = 0; };
 std::array<Voice, 16> voices;
 std::array<bool, 16> sustainDown {};
 struct HeldKey { int count=0; unsigned long age=0; };
 std::unique_ptr<std::array<std::array<HeldKey,128>,16>> heldKeys = std::make_unique<std::array<std::array<HeldKey,128>,16>>();
 bool manualMonoActive=false;
 void glideVoice(Voice&, int note, float seconds);
 void clearHeld(int channel);
 // Pitch-wheel state is transient MIDI controller state, independent per channel.
 std::array<double, 16> pitchBendRatio {}, pitchBendPosition {};
 float lastPitchBendRange = -1.0f;
 juce::SmoothedValue<float> smoothedLevel, smoothedPan, smoothedWidth, smoothedSynthGain, smoothedCutoff, smoothedTone, smoothedSfCutoff, smoothedSfResonance, smoothedSfAmount, smoothedSfMix;
 std::array<juce::SmoothedValue<float>,2> modDepth;
 std::array<juce::SmoothedValue<float>,3> oscPanSmoothed;
 std::array<float,3> oscPhaseOffsets {};
 std::array<double,2> modPhase {};
 std::array<Voice, 6> generatedVoices, bassVoices;
 int generatorCountdown = 0, generatorGate = 0, generatorStep = 0, generatorVoiceIndex = -1;
 bool generatorRunning = false, bassWasEnabled = false, generatorHeld = false, generatedSynthHeld = false, generatedBassHeld = false;
 std::uint32_t generatorRng = 1, generatorLastSeed = 0;
 Noise continuous[2]; float contFilter[2] {};
 juce::Random random; juce::Reverb reverb, shimmerReverb;
 juce::AudioBuffer<float> shimmerRing, shimmerScratch;
 int shimmerWrite=0, shimmerValid=0, shimmerWindow=0;
 double shimmerPhase=0.0;
 bool shimmerWasOn=false;
 juce::AudioBuffer<float> chorusBuffer;
 juce::SmoothedValue<float> chorusMixSmooth, chorusDepthSmooth, chorusRateSmooth;
 int chorusWrite=0, chorusValid=0; double chorusPhase=0;
 juce::AudioBuffer<float> delayBuffer;
 int delayWrite = 0, delayValidSamples = 0;
 int delayCurrentSamples = 1, delayNextSamples = 1, delayFadeRemaining = 0, delayFadeLength = 1;
 double sampleRate = 44100.0, phase = 0; unsigned long counter = 0;
 float p(const char* id) const { return state.getRawParameterValue(id)->load(); }
 static void releaseVoice(Voice& voice);
 void noteOn(int channel, int note, float velocity);
 void noteOff(int channel, int note);
 void allNotesOff(int channel);
 void allSoundOff(int channel);
 void setSustain(int channel, bool down);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoiseCraftProcessor)
};
