#pragma once
#include "PluginProcessor.h"
#include <memory>
class NoiseCraftEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit NoiseCraftEditor(NoiseCraftProcessor&); ~NoiseCraftEditor() override;
 void paint(juce::Graphics&) override; void resized() override;
private:
 using SliderAttachment=juce::AudioProcessorValueTreeState::SliderAttachment;
 using ButtonAttachment=juce::AudioProcessorValueTreeState::ButtonAttachment;
 using ComboAttachment=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
 struct Knob { juce::Slider slider; juce::Label label; std::unique_ptr<SliderAttachment> attachment; };
 struct Toggle { juce::ToggleButton button; std::unique_ptr<ButtonAttachment> attachment; };
 class Theme : public juce::LookAndFeel_V4 { public: Theme(); void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override; } theme;
 NoiseCraftProcessor& processor;
 std::vector<std::unique_ptr<Knob>> knobs; std::vector<std::unique_ptr<Toggle>> toggles;
 juce::HyperlinkButton telegramLink {"Telegram", juce::URL("https://t.me/cherdakmd")};
 juce::HyperlinkButton websiteLink {"chrdk.space", juce::URL("https://chrdk.space")};
 juce::ComboBox type,mode,continuousNote; juce::Label noteLabel; juce::TooltipWindow tooltips {this, 600}; std::unique_ptr<ComboAttachment> typeAttachment,modeAttachment,noteAttachment;
 juce::TextButton waveform{"Waveform"}, spectrum{"Spectrum"}, synthTab{"Synth"}, fxTab{"Space FX"}, generatorTab{"Auto Notes"}, motionTab{"Motion"}, synthFilterTab{"S-Filter"}, synthLfoTab{"LFOs"}, oscExtraTab{"Osc+"}, newSeed{"New seed"}; bool showSpectrum=false, showSynth=false, showFx=false, showGenerator=false, showMotion=false, showSynthFilter=false, showMod=false, showOscExtra=false;
 juce::ToggleButton manualMono {"MIDI Legato"}; juce::Slider manualGlide; juce::Label manualGlideLabel; std::unique_ptr<ButtonAttachment> manualMonoAttachment; std::unique_ptr<SliderAttachment> manualGlideAttachment;
 juce::Slider pitchBendRange; juce::Label pitchBendRangeLabel; std::unique_ptr<SliderAttachment> pitchBendRangeAttachment;
 std::array<juce::Label,3> extraOscTitles;
 std::array<juce::ComboBox,2> modDestinations; std::array<std::unique_ptr<ComboAttachment>,2> modAttachments;
 juce::ComboBox synthFilterType; juce::Label synthFilterTypeLabel; std::unique_ptr<ComboAttachment> synthFilterTypeAttachment;
 juce::ComboBox generatorRoot, generatorScale; juce::Label generatorRootLabel, generatorScaleLabel;
 std::unique_ptr<ComboAttachment> generatorRootAttachment, generatorScaleAttachment;
 std::array<juce::ComboBox,3> oscWaves;
 std::array<std::unique_ptr<ComboAttachment>,3> oscAttachments;
 void updateSynthVisibility();
 juce::Rectangle<int> graph, mainCard, effectsCard, graphCard, scopeCard, meterArea, modulationCard, outputCard, envelopeCard; juce::dsp::FFT fft{11}; juce::dsp::WindowingFunction<float> window{2048,juce::dsp::WindowingFunction<float>::hann};
 void timerCallback() override;
 void addKnob(const char*,const char*,const char* suffix=""); void addToggle(const char*,const char*);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoiseCraftEditor)
};
