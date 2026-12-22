#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Gamepad.h"
#include "Engine.h"
#include "Chords.h"

class DualSenseProcessor : public juce::AudioProcessor
{
public:
    DualSenseProcessor();
    ~DualSenseProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DualSense Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::SharedResourcePointer<ds::GamepadHub> hub;

    // Runtime toggles (controller buttons or UI). Saved with the project.
    std::atomic<bool> bankJazz { false }, arpOn { false }, latch { false };

    // Information for the editor
    std::atomic<int> uiDegree { -1 }, uiZone { 0 }, uiRootPc { 0 }, uiLeadDeg { -1 };
    std::atomic<uint32_t> uiRelMask { 0 };
    std::atomic<uint64_t> uiNotes { 0 }; // bit (midiNote - 36)
    std::atomic<float> uiExpr { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float pf (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void retriggerChord (int degree, int zone, int octaveShift);
    void arpStep();
    void applyPreset (int index);

    ds::Engine engine;
    juce::Reverb reverb;
    std::vector<float> delayL, delayR;
    int delayPos = 0;
    double sr = 44100.0;

    // controller logic
    uint32_t prevButtons = 0;
    int lastDegree = -1, activeDegree = -1, activeZone = 0, activeOct = 0;
    int lastChordKey = -1;
    bool lastArp = false;
    float exprSmoothed = 0.0f;
    bool leadHeld = false;
    int leadNote = -1;
    int currentProgram = 0;

    int chordNotes[10] {};
    float chordGains[10] {};
    int chordCount = 0;

    // arp
    int arpIndex = 0, arpDir = 1;
    double arpCounter = 0.0;
    juce::Random rnd;

    double beatPhase = 0.0;
    float vibPhase = 0.0f, bendSm = 0.0f;
    float ledFlash = 0.0f;
    double bpm = 120.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualSenseProcessor)
};
