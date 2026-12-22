#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
juce::Font F (float h, bool bold = false);

class SynthLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SynthLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return F (12.0f); }
};

// Glass screen showing the live controller, chord and keyboard.
class ScreenComponent : public juce::Component, private juce::Timer
{
public:
    explicit ScreenComponent (DualSenseProcessor&);
    ~ScreenComponent() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    void timerCallback() override { repaint(); }
    juce::AffineTransform padTransform() const;
    struct Hit { juce::Rectangle<float> r; uint32_t bit; };
    std::vector<Hit> hits() const;
    DualSenseProcessor& proc;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& text, const juce::String& suffix = {});
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class Choice : public juce::Component
{
public:
    Choice (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& text);
    void resized() override;
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};
} // namespace ui

class DualSenseEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DualSenseEditor (DualSenseProcessor&);
    ~DualSenseEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshDevices();
    void drawBackground (juce::Graphics&, int w, int h);

    DualSenseProcessor& proc;
    ui::SynthLookAndFeel lnf;
    ui::ScreenComponent screen;

    juce::ComboBox deviceBox, presetBox;
    juce::TextButton rescanBtn { "Scan" }, reconnectBtn { "Reconnect" }, recentreBtn { "Recentre tilt" };
    juce::Label status;
    juce::ToggleButton bankBtn { "Jazz bank" }, arpBtn { "Arp" }, latchBtn { "Latch" }, r2Btn { "R2 = volume" }, ledBtn { "Pad LED" };

    std::vector<std::unique_ptr<ui::Knob>> knobs;
    std::vector<std::unique_ptr<ui::Choice>> choices;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> r2Att, ledAtt;
    juce::Image bg;
    int lastDevVersion = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualSenseEditor)
};
