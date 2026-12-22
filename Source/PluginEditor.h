#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include <map>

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
    static juce::Rectangle<float> r2Area() { return { 320.0f, 2.0f, 72.0f, 30.0f }; }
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

namespace ui
{
// A tab page: draws titled panels behind its controls.
class Page : public juce::Component
{
public:
    struct Panel { juce::String title; juce::Rectangle<int> r; };
    std::vector<Panel> panels;
    void paint (juce::Graphics&) override;
};
} // namespace ui

class DualSenseEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DualSenseEditor (DualSenseProcessor&);
    ~DualSenseEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showPage (int index);

private:
    struct Slot
    {
        juce::Label number;
        juce::ComboBox source, target;
        juce::Slider amount;
        juce::TextButton learn { "Learn" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sa, ta;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aa;
    };

    void timerCallback() override;
    void refreshDevices();
    void drawBackground (juce::Graphics&, int w, int h);
    ui::Knob& knob (const char* id) const { return *knobs.at (id); }
    ui::Choice& choice (const char* id) const { return *choices.at (id); }

    DualSenseProcessor& proc;
    ui::SynthLookAndFeel lnf;
    ui::ScreenComponent screen;
    ui::Page soundPage, modPage, playPage;
    int currentPage = 0;

    juce::ComboBox deviceBox, presetBox;
    juce::Label presetLabel;
    juce::TextButton rescanBtn { "Scan" }, reconnectBtn { "Reconnect" }, recentreBtn { "Recentre tilt" };
    juce::TextButton tabs[3];
    juce::Label status, hint;
    juce::ToggleButton bankBtn { "Jazz bank" }, arpBtn { "Arp" }, latchBtn { "Latch" }, r2Btn { "R2 = volume" }, ledBtn { "Pad LED" };
    juce::ToggleButton leadBtn { "Left stick = melody" }, colourBtn { "Right stick = chord colour" };

    std::map<juce::String, std::unique_ptr<ui::Knob>> knobs;
    std::map<juce::String, std::unique_ptr<ui::Choice>> choices;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtts;
    Slot slots[ds::kNumSlots];
    int learnSlot = -1;
    float learnBase[ds::kNumSources] {};
    juce::Image bg;
    int lastDevVersion = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualSenseEditor)
};
