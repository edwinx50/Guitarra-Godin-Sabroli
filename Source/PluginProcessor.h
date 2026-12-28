#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "Engine/GuitarEngine.h"
#include "Engine/Effects.h"
#include "Presets/FactoryPresets.h"

class SabroliProcessor : public juce::AudioProcessor
{
public:
    SabroliProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                 { return true; }
    const juce::String getName() const override     { return juce::String::fromUTF8 (JucePlugin_Name); }
    bool acceptsMidi() const override               { return true; }
    bool producesMidi() const override              { return false; }
    double getTailLengthSeconds() const override    { return 6.0; }

    int getNumPrograms() override                   { return sabroli::numFactoryPresets; }
    int getCurrentProgram() override                { return program.load(); }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Presets
    void loadFactoryPreset (int index);
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    static juce::File userPresetFolder();
    juce::String presetDisplayName() const;

    void setMidiEnabled (bool);
    bool isMidiEnabled() const                      { return midiOn.load(); }

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<int> octave { 0 }, editorWidth { 1075 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParam (int index, float value);
    float value (int index) const                   { return raw[(size_t) index]->load(); }
    juce::ValueTree copyState();
    void applyState (const juce::ValueTree&);

    std::array<std::atomic<float>*, sabroli::numParams> raw {};
    std::atomic<int> program { 0 };
    std::atomic<bool> midiOn { true }, panic { false };
    juce::CriticalSection nameLock;
    juce::String userName;
    sabroli::GuitarEngine engine;
    sabroli::Effects effects;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SabroliProcessor)
};
