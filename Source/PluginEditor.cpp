#include "PluginEditor.h"
#include <cmath>

using namespace juce;

namespace ui
{
Font F (float h, bool bold) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }

static const Colour kAccent (0xff35e0c2), kAccent2 (0xffff9f43), kMetalHi (0xff4a4f57), kMetalLo (0xff1b1d22);

static void screw (Graphics& g, float cx, float cy, float r, float rot)
{
    ColourGradient grad (Colour (0xffdadde2), cx - r * 0.4f, cy - r * 0.5f, Colour (0xff4b4f56), cx + r, cy + r, true);
    g.setGradientFill (grad);
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 1.0f);
    g.setColour (Colour (0xff1c1e22));
    Path slot; slot.addRectangle (-r * 0.8f, -r * 0.14f, r * 1.6f, r * 0.28f);
    g.fillPath (slot, AffineTransform::rotation (rot).translated (cx, cy));
}

SynthLookAndFeel::SynthLookAndFeel()
{
    setColour (ComboBox::textColourId, Colour (0xffe8ecef));
    setColour (ComboBox::backgroundColourId, Colour (0xff15171b));
    setColour (ComboBox::outlineColourId, Colour (0xff3a3e45));
    setColour (ComboBox::arrowColourId, kAccent);
    setColour (PopupMenu::backgroundColourId, Colour (0xff15171b));
    setColour (PopupMenu::textColourId, Colour (0xffe8ecef));
    setColour (PopupMenu::highlightedBackgroundColourId, kAccent.darker (0.5f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Label::textColourId, Colour (0xffc9ced4));
    setColour (TextButton::textColourOffId, Colour (0xffe8ecef));
    setColour (TextButton::textColourOnId, kAccent);
    setColour (Slider::trackColourId, kAccent.darker (0.2f));
    setColour (Slider::backgroundColourId, Colour (0xff0b0c0e));
    setColour (Slider::thumbColourId, kAccent2);
    setColour (Slider::textBoxTextColourId, Colour (0xff9fe9db));
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
}

void SynthLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&)
{
    const float d = (float) jmin (w, h) - 6.0f;
    const float r = d * 0.5f;
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float ang = a0 + pos * (a1 - a0);

    // value arc
    {
        Path arc; arc.addCentredArc (cx, cy, r + 1.5f, r + 1.5f, 0, a0, a1, true);
        g.setColour (Colour (0xff0b0c0e)); g.strokePath (arc, PathStrokeType (3.0f));
        Path val; val.addCentredArc (cx, cy, r + 1.5f, r + 1.5f, 0, a0, ang, true);
        g.setColour (kAccent); g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    // shadow
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - r + 2.0f, cy - r + 4.0f, d, d);
    // knurled body
    ColourGradient body (Colour (0xff5b6068), cx - r * 0.6f, cy - r, Colour (0xff17191c), cx + r * 0.6f, cy + r, false);
    g.setGradientFill (body); g.fillEllipse (cx - r, cy - r, d, d);
    g.setColour (Colours::black.withAlpha (0.55f));
    for (int i = 0; i < 36; ++i)
    {
        const float t = (float) i / 36.0f * MathConstants<float>::twoPi;
        g.drawLine (cx + std::cos (t) * r * 0.9f, cy + std::sin (t) * r * 0.9f, cx + std::cos (t) * r, cy + std::sin (t) * r, 1.0f);
    }
    // cap
    const float cr = r * 0.72f;
    ColourGradient cap (Colour (0xff9aa0a8), cx - cr * 0.5f, cy - cr * 0.8f, Colour (0xff2a2d32), cx + cr * 0.6f, cy + cr, false);
    g.setGradientFill (cap); g.fillEllipse (cx - cr, cy - cr, cr * 2, cr * 2);
    g.setColour (Colours::white.withAlpha (0.18f)); g.drawEllipse (cx - cr, cy - cr, cr * 2, cr * 2, 1.0f);
    // pointer
    Path p; p.addRoundedRectangle (-1.6f, -cr + 2.0f, 3.2f, cr * 0.55f, 1.5f);
    g.setColour (kAccent2);
    g.fillPath (p, AffineTransform::rotation (ang).translated (cx, cy));
}

void SynthLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool hl, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    ColourGradient base (kMetalHi.brighter (0.1f), 0, r.getY(), kMetalLo, 0, r.getBottom(), false);
    g.setGradientFill (base); g.fillRoundedRectangle (r, 5.0f);
    g.setColour (Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (r, 5.0f, 1.2f);
    const float ly = r.getCentreY();
    const Rectangle<float> led (r.getX() + 8.0f, ly - 4.0f, 8.0f, 8.0f);
    if (on)
    {
        g.setColour (kAccent.withAlpha (0.35f)); g.fillEllipse (led.expanded (4.0f));
        g.setColour (kAccent); g.fillEllipse (led);
    }
    else { g.setColour (Colour (0xff0d0e10)); g.fillEllipse (led); }
    g.setColour (Colours::white.withAlpha (0.25f)); g.drawEllipse (led, 1.0f);
    g.setColour (hl ? Colours::white : Colour (0xffd5dae0));
    g.setFont (F (12.0f, true));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (22.0f), Justification::centredLeft);
}

void SynthLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool hl, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    down = down || b.getToggleState();
    ColourGradient base (down ? kMetalLo : kMetalHi, 0, r.getY(), down ? kMetalHi : kMetalLo, 0, r.getBottom(), false);
    g.setGradientFill (base); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (hl ? kAccent : Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void SynthLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Colour (0xff0b0c0e)); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colour (0xff3a3e45)); g.drawRoundedRectangle (r, 4.0f, 1.0f);
    Path a; a.addTriangle ((float) w - 16.0f, (float) h * 0.4f, (float) w - 6.0f, (float) h * 0.4f, (float) w - 11.0f, (float) h * 0.62f);
    g.setColour (kAccent); g.fillPath (a);
}

// ------------------------------------------------------------------ Knob / Choice
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& text, const String& suffix)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 64, 14);
    slider.setColour (Slider::textBoxTextColourId, Colour (0xff9fe9db));
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setTextValueSuffix (suffix);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible (slider);
    label.setText (text.toUpperCase(), dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (F (10.5f, true));
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
}
void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    slider.setBounds (r);
}

Choice::Choice (AudioProcessorValueTreeState& s, const String& id, const String& text)
{
    if (auto* p = dynamic_cast<AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (p->choices, 1);
    addAndMakeVisible (box);
    label.setText (text.toUpperCase(), dontSendNotification);
    label.setFont (F (10.5f, true));
    label.setJustificationType (Justification::centredLeft);
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
}
void Choice::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    box.setBounds (r.reduced (0, 1));
}

// ------------------------------------------------------------------ Screen
ScreenComponent::ScreenComponent (DualSenseProcessor& p) : proc (p) { startTimerHz (30); }

AffineTransform ScreenComponent::padTransform() const
{
    // controller design space: 460 x 220, drawn in the centre of the screen
    const float s = ((float) getHeight() - 30.0f) / 215.0f;
    return AffineTransform::scale (s).translated (((float) getWidth() - 460.0f * s) * 0.5f, 3.0f);
}

std::vector<ScreenComponent::Hit> ScreenComponent::hits() const
{
    auto rc = [] (float cx, float cy) { return Rectangle<float> (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f); };
    return { { rc (88, 100), ds::DLeft }, { rc (115, 73), ds::DUp }, { rc (142, 100), ds::DRight }, { rc (115, 127), ds::DDown },
             { rc (315, 100), ds::Square }, { rc (345, 70), ds::Triangle }, { rc (375, 100), ds::Circle }, { rc (345, 130), ds::Cross } };
}

void ScreenComponent::mouseDown (const MouseEvent& e)
{
    const auto t = padTransform();
    auto pt = e.position; t.inverted().transformPoint (pt.x, pt.y);
    auto& st = proc.hub->state;
    for (auto& h : hits())
        if (h.r.contains (pt)) { st.virtualButtons = st.virtualButtons.load() | h.bit; return; }
    if (r2Area().contains (pt)) { st.vrt = 1.0f; return; }
    // right stick: click chooses a chord colour direction, click the centre to release
    const Point<float> c (285.0f, 150.0f);
    if (pt.getDistanceFrom (c) < 26.0f)
    {
        const auto d = pt - c;
        if (d.getDistanceFromOrigin() < 8.0f) { st.vrx = 0; st.vry = 0; }
        else { const float m = d.getDistanceFromOrigin(); st.vrx = d.x / m; st.vry = d.y / m; }
    }
}
void ScreenComponent::mouseDrag (const MouseEvent&) {}
void ScreenComponent::mouseUp (const MouseEvent&) { proc.hub->state.virtualButtons = 0; proc.hub->state.vrt = 0.0f; }

void ScreenComponent::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    // glass
    ColourGradient bgc (Colour (0xff0b1a1d), 0, 0, Colour (0xff050709), 0, b.getBottom(), false);
    g.setGradientFill (bgc); g.fillRoundedRectangle (b, 10.0f);
    g.setColour (Colour (0x1535e0c2));
    for (float y = 4.0f; y < b.getHeight(); y += 4.0f) g.drawHorizontalLine ((int) y, 6.0f, b.getWidth() - 6.0f);

    auto& st = proc.hub->state;
    const bool connected = st.connected.load();
    const uint32_t btn = st.buttons.load() | st.virtualButtons.load();
    const auto on = [&] (uint32_t bit) { return (btn & bit) != 0; };
    const Colour dim (0xff1f3a3d), lit = kAccent;

    // ---- left column: chord
    {
        const int deg = proc.uiDegree.load();
        g.setColour (kAccent.withAlpha (0.55f)); g.setFont (F (10.0f, true));
        g.drawText ("CHORD", 18, 8, 160, 12, Justification::left);
        g.setColour (deg >= 0 ? Colour (0xffeafffb) : Colour (0xff2c4a4d)); g.setFont (F (38.0f, true));
        g.drawText (deg >= 0 ? ds::chordName (proc.uiRootPc.load(), (uint16_t) proc.uiRelMask.load()) : String ("--"), 16, 22, 240, 44, Justification::left);
        g.setColour (kAccent2); g.setFont (F (11.0f, true));
        const bool jazz = proc.bankJazz.load();
        g.drawText (String (jazz ? "JAZZ BANK  " : "COLOUR BANK  ") + ds::zoneLabel (proc.uiZone.load(), jazz), 18, 70, 240, 14, Justification::left);
        g.setColour (Colour (0xff7fa9a6)); g.setFont (F (11.0f));
        g.drawText (String (ds::noteNames[(int) proc.apvts.getRawParameterValue ("key")->load()]) + " "
                        + ds::scaleNames[(int) proc.apvts.getRawParameterValue ("scale")->load()], 18, 86, 240, 14, Justification::left);
        g.drawText (connected ? "Hold R2 to play, add buttons to change" : "No pad: click R2 / buttons here", 18, 104, 250, 14, Justification::left);
    }

    // ---- right column: tilt / expression / LED
    {
        const float x0 = (float) getWidth() - 270.0f;
        auto tiltBar = [&] (float y, const char* t, float v, float deg)
        {
            g.setColour (kAccent.withAlpha (0.55f)); g.setFont (F (10.0f, true));
            g.drawText (t, (int) x0, (int) y, 140, 12, Justification::left);
            g.setColour (Colour (0xffeafffb));
            g.drawText (String (deg, 1) + String (CharPointer_UTF8 ("\xc2\xb0")), (int) x0 + 160, (int) y, 90, 12, Justification::right);
            const Rectangle<float> r (x0, y + 15.0f, 250.0f, 10.0f);
            g.setColour (Colour (0xff0f2326)); g.fillRoundedRectangle (r, 4.0f);
            g.setColour (lit);
            const float w = std::abs (v) * 125.0f;
            g.fillRect (v >= 0 ? r.getCentreX() : r.getCentreX() - w, r.getY() + 1.0f, w, 8.0f);
            g.setColour (dim.brighter()); g.fillRect (r.getCentreX() - 0.5f, r.getY() - 2.0f, 1.0f, 14.0f);
        };
        tiltBar (8.0f, "TILT LEFT / RIGHT", st.tiltRoll.load(), st.rollDeg.load());
        tiltBar (42.0f, "TILT FRONT / BACK", st.tiltPitch.load(), st.pitchDeg.load());

        g.setColour (kAccent.withAlpha (0.55f)); g.setFont (F (10.0f, true));
        g.drawText ("EXPRESSION", (int) x0, 78, 100, 12, Justification::left);
        g.setColour (Colour (0xff0f2326)); g.fillRoundedRectangle (x0, 93.0f, 250.0f, 10.0f, 4.0f);
        g.setColour (kAccent2); g.fillRoundedRectangle (x0, 93.0f, 250.0f * jlimit (0.0f, 1.0f, proc.uiExpr.load()), 10.0f, 4.0f);
        const uint32_t rgb = st.ledRgb.load();
        const Colour led (Colour::fromRGB ((uint8) (rgb >> 16), (uint8) (rgb >> 8), (uint8) rgb));
        g.setColour (kAccent.withAlpha (0.55f)); g.drawText ("PAD LED", (int) x0, 112, 80, 12, Justification::left);
        g.setColour (led); g.fillRoundedRectangle (x0 + 60.0f, 114.0f, 190.0f, 9.0f, 4.0f);
    }

    // ---- controller
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (padTransform());
        Path body;
        body.addRoundedRectangle (40.0f, 38.0f, 380.0f, 120.0f, 55.0f);
        body.addEllipse (22.0f, 86.0f, 120.0f, 124.0f);
        body.addEllipse (318.0f, 86.0f, 120.0f, 124.0f);
        body.setUsingNonZeroWinding (true);
        ColourGradient bg2 (Colour (0xff1c2b2e), 0, 40, Colour (0xff0d1517), 0, 210, false);
        g.setGradientFill (bg2); g.fillPath (body);
        g.setColour (connected ? kAccent.withAlpha (0.8f) : Colour (0xff2f5154)); g.strokePath (body, PathStrokeType (2.0f));

        // triggers
        auto trig = [&] (float x, float v, const char* t)
        {
            Rectangle<float> r (x, 2.0f, 72.0f, 30.0f);
            g.setColour (Colour (0xff0f2326)); g.fillRoundedRectangle (r, 6.0f);
            g.setColour (lit); g.fillRoundedRectangle (r.withTop (r.getBottom() - 30.0f * v).reduced (1.0f, 0.0f), 5.0f);
            g.setColour (dim); g.drawRoundedRectangle (r, 6.0f, 1.5f);
            g.setColour (Colour (0xffeafffb)); g.setFont (F (12.0f, true)); g.drawText (t, r, Justification::centred);
        };
        trig (68.0f, st.lt.load(), "L2"); trig (320.0f, jmax (st.rt.load(), st.vrt.load()), "R2");
        auto shoulder = [&] (float x, bool d, const char* t)
        {
            Rectangle<float> r (x, 36.0f, 80.0f, 14.0f);
            g.setColour (d ? lit : Colour (0xff12292c)); g.fillRoundedRectangle (r, 5.0f);
            g.setColour (d ? Colours::black : Colour (0xff7fa9a6)); g.setFont (F (10.0f, true)); g.drawText (t, r, Justification::centred);
        };
        shoulder (64.0f, on (ds::L1), "L1"); shoulder (316.0f, on (ds::R1), "R1");

        // touchpad + lightbar
        Rectangle<float> tp (170.0f, 52.0f, 120.0f, 62.0f);
        g.setColour (on (ds::Touchpad) ? lit.withAlpha (0.5f) : Colour (0xff122326)); g.fillRoundedRectangle (tp, 8.0f);
        g.setColour (dim); g.drawRoundedRectangle (tp, 8.0f, 1.5f);
        {
            const uint32_t rgb = st.ledRgb.load();
            const Colour led (Colour::fromRGB ((uint8) (rgb >> 16), (uint8) (rgb >> 8), (uint8) rgb));
            g.setColour (led.withAlpha (0.35f)); g.drawLine (172.0f, 46.0f, 288.0f, 46.0f, 8.0f);
            g.setColour (led); g.drawLine (172.0f, 46.0f, 288.0f, 46.0f, 3.5f);
        }

        // degree buttons
        const char* labels[8] = { "1", "2", "3", "4", "5", "6", "7", "8" };
        const Colour faceCol[4] = { Colour (0xffff7fb0), Colour (0xff4fe0a0), Colour (0xffff6b5e), Colour (0xff7fb2ff) }; // square, triangle, circle, cross
        const auto hs = hits();
        const int dpadIdx[4] = { 0, 1, 2, 3 };
        const uint32_t dpadBits[4] = { ds::DLeft, ds::DUp, ds::DRight, ds::DDown };
        for (int i = 0; i < 4; ++i)
        {
            const bool d = on (dpadBits[i]);
            g.setColour (d ? lit : Colour (0xff142c30)); g.fillRoundedRectangle (hs[(size_t) dpadIdx[i]].r, 5.0f);
            g.setColour (dim); g.drawRoundedRectangle (hs[(size_t) dpadIdx[i]].r, 5.0f, 1.2f);
            g.setColour (d ? Colours::black : Colour (0xff8fd9cf)); g.setFont (F (11.0f, true));
            g.drawText (labels[i], hs[(size_t) dpadIdx[i]].r, Justification::centred);
        }
        const uint32_t faceBits[4] = { ds::Square, ds::Triangle, ds::Circle, ds::Cross };
        for (int i = 0; i < 4; ++i)
        {
            const auto& r = hs[(size_t) (4 + i)].r;
            const bool d = on (faceBits[i]);
            g.setColour (d ? faceCol[i] : faceCol[i].withAlpha (0.18f)); g.fillEllipse (r);
            g.setColour (faceCol[i].withAlpha (0.9f)); g.drawEllipse (r, 1.4f);
            g.setColour (d ? Colours::black : faceCol[i]); g.setFont (F (11.0f, true));
            g.drawText (labels[4 + i], r, Justification::centred);
        }

        // sticks
        auto drawStick = [&] (Point<float> c, float sx, float sy, bool zones, bool pressed)
        {
            g.setColour (Colour (0xff0f2326)); g.fillEllipse (c.x - 26.0f, c.y - 26.0f, 52.0f, 52.0f);
            g.setColour (dim); g.drawEllipse (c.x - 26.0f, c.y - 26.0f, 52.0f, 52.0f, 1.5f);
            if (zones)
            {
                for (int i = 0; i < 8; ++i)
                {
                    const float a = (float) i * MathConstants<float>::twoPi / 8.0f + MathConstants<float>::pi / 8.0f;
                    g.drawLine (c.x + std::sin (a) * 9.0f, c.y - std::cos (a) * 9.0f, c.x + std::sin (a) * 26.0f, c.y - std::cos (a) * 26.0f, 1.0f);
                }
                const int z = proc.uiZone.load();
                if (z > 0)
                {
                    const float a = (float) (z - 1) * MathConstants<float>::twoPi / 8.0f;
                    Path wedge;
                    wedge.addPieSegment (c.x - 26.0f, c.y - 26.0f, 52.0f, 52.0f, a - MathConstants<float>::pi / 8.0f, a + MathConstants<float>::pi / 8.0f, 0.3f);
                    g.setColour (kAccent2.withAlpha (0.45f)); g.fillPath (wedge);
                }
            }
            g.setColour (pressed ? kAccent2 : lit);
            g.fillEllipse (c.x + sx * 12.0f - 8.0f, c.y + sy * 12.0f - 8.0f, 16.0f, 16.0f);
        };
        drawStick ({ 175.0f, 150.0f }, st.lx.load(), st.ly.load(), false, on (ds::L3));
        float vx = st.rx.load(), vy = st.ry.load();
        if (std::abs (st.vrx.load()) + std::abs (st.vry.load()) > 0.1f) { vx = st.vrx.load(); vy = st.vry.load(); }
        drawStick ({ 285.0f, 150.0f }, vx, vy, true, on (ds::R3));

        g.setColour (Colour (0xff7fa9a6)); g.setFont (F (9.5f));
        g.drawText ("LEAD", 150, 180, 50, 12, Justification::centred);
        g.drawText ("COLOUR", 260, 180, 50, 12, Justification::centred);
        auto small = [&] (Rectangle<float> r, bool d, const char* t)
        {
            g.setColour (d ? lit : Colour (0xff12292c)); g.fillRoundedRectangle (r, 3.0f);
            g.setColour (d ? Colours::black : Colour (0xff7fa9a6)); g.setFont (F (8.5f, true)); g.drawText (t, r, Justification::centred);
        };
        small ({ 150.0f, 118.0f, 28.0f, 12.0f }, on (ds::Create), "CRE");
        small ({ 282.0f, 118.0f, 28.0f, 12.0f }, on (ds::Options), "OPT");
    }

    // ---- mini keyboard
    {
        const uint64_t notes = proc.uiNotes.load();
        const int first = 36, last = 96;
        const float kx = 14.0f, kw = (float) getWidth() - 28.0f, ky = (float) getHeight() - 24.0f, kh = 18.0f;
        int whites = 0;
        for (int n = first; n <= last; ++n) { const int pc = n % 12; if (pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7 || pc == 9 || pc == 11) ++whites; }
        const float ww = kw / (float) whites;
        float x = kx;
        for (int n = first; n <= last; ++n)
        {
            const int pc = n % 12;
            if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) continue;
            const bool a = n - 36 < 64 && (notes >> (n - 36)) & 1;
            g.setColour (a ? kAccent : Colour (0xffc9d6d4)); g.fillRect (x + 0.5f, ky, ww - 1.0f, kh);
            x += ww;
        }
        x = kx;
        for (int n = first; n <= last; ++n)
        {
            const int pc = n % 12;
            const bool black = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
            if (! black) { x += ww; continue; }
            const bool a = n - 36 < 64 && (notes >> (n - 36)) & 1;
            g.setColour (a ? kAccent2 : Colour (0xff0b1012)); g.fillRect (x - ww * 0.3f, ky, ww * 0.6f, kh * 0.62f);
        }
    }

    // glass reflection + bevel
    ColourGradient gloss (Colours::white.withAlpha (0.07f), 0, 0, Colours::transparentWhite, 0, b.getHeight() * 0.45f, false);
    g.setGradientFill (gloss); g.fillRoundedRectangle (b.reduced (2.0f).withHeight (b.getHeight() * 0.45f), 9.0f);
    g.setColour (Colours::black); g.drawRoundedRectangle (b, 10.0f, 2.0f);
}
} // namespace ui

// ------------------------------------------------------------------ Page
namespace ui
{
void Page::paint (Graphics& g)
{
    for (auto& p : panels)
    {
        const auto r = p.r.toFloat();
        g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r, 8.0f);
        g.setColour (Colours::white.withAlpha (0.09f)); g.drawRoundedRectangle (r, 8.0f, 1.0f);
        g.setColour (kAccent2); g.setFont (F (11.0f, true));
        g.drawText (p.title, p.r.getX() + 12, p.r.getY() + 5, p.r.getWidth() - 24, 14, Justification::left);
    }
}
} // namespace ui

// =================================================================== Editor
DualSenseEditor::DualSenseEditor (DualSenseProcessor& p)
    : AudioProcessorEditor (&p), proc (p), screen (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (screen);
    for (auto* page : { &soundPage, &modPage, &playPage }) addChildComponent (*page);

    auto& a = proc.apvts;
    auto addKnob = [&] (Component& parent, const char* id, const char* text, const char* suffix = "")
    {
        knobs[id] = std::make_unique<ui::Knob> (a, id, text, suffix);
        parent.addAndMakeVisible (*knobs[id]);
    };
    auto addChoice = [&] (Component& parent, const char* id, const char* text)
    {
        choices[id] = std::make_unique<ui::Choice> (a, id, text);
        parent.addAndMakeVisible (*choices[id]);
    };
    auto attach = [&] (ToggleButton& b, const char* id)
    { buttonAtts.push_back (std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (a, id, b)); };

    // global row
    addChoice (*this, "key", "Key"); addChoice (*this, "scale", "Scale");

    // sound page
    auto& s = soundPage;
    addChoice (s, "wave", "Wave A"); addChoice (s, "waveB", "Wave B"); addChoice (s, "leadWave", "Lead wave");
    for (auto [id, text] : { std::pair<const char*, const char*> { "unison", "Unison" }, { "detune", "Detune" }, { "spread", "Stereo" },
                             { "pw", "Pulse width" }, { "bass", "Bass note" }, { "bLevel", "B level" }, { "bOct", "B octave" },
                             { "bSemi", "B semi" }, { "sub", "Sub" }, { "noise", "Noise" }, { "attack", "Attack" }, { "decay", "Decay" },
                             { "sustain", "Sustain" }, { "release", "Release" }, { "glide", "Glide" }, { "cutoff", "Cutoff" },
                             { "res", "Reso" }, { "drive", "Drive" }, { "fenvAmt", "Env amount" }, { "fenvDecay", "Env decay" },
                             { "chorus", "Chorus" }, { "delay", "Delay" }, { "delayFb", "Feedback" }, { "reverb", "Reverb" },
                             { "revSize", "Room size" }, { "volume", "Volume" } })
        addKnob (s, id, text);
    addChoice (s, "filterType", "Filter type"); addChoice (s, "delayDiv", "Delay time");

    // mod page
    for (auto [id, text] : { std::pair<const char*, const char*> { "bendRange", "Pitch range" }, { "tiltRange", "Tilt angle" },
                             { "tiltDead", "Dead zone" }, { "tiltSmooth", "Smoothing" }, { "lfoRate", "LFO rate" },
                             { "lfoPitch", "LFO>Pitch" }, { "lfoCut", "LFO>Filter" } })
        addKnob (modPage, id, text);
    addChoice (modPage, "lfoShape", "LFO shape");
    for (int i = 0; i < ds::kNumSlots; ++i)
    {
        auto& sl = slots[i];
        const String n (i + 1);
        sl.number.setText (n, dontSendNotification);
        sl.number.setFont (ui::F (13.0f, true));
        for (int k = 0; k < ds::kNumSources; ++k) sl.source.addItem (ds::sourceNames[k], k + 1);
        for (int k = 0; k < ds::kNumDests; ++k) sl.target.addItem (ds::destNames[k], k + 1);
        sl.amount.setSliderStyle (Slider::LinearHorizontal);
        sl.amount.setTextBoxStyle (Slider::TextBoxRight, false, 46, 18);
        for (Component* c : std::initializer_list<Component*> { &sl.number, &sl.source, &sl.target, &sl.amount, &sl.learn })
            modPage.addAndMakeVisible (c);
        sl.sa = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (a, "modS" + n, sl.source);
        sl.ta = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (a, "modD" + n, sl.target);
        sl.aa = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (a, "modA" + n, sl.amount);
        sl.learn.onClick = [this, i]
        {
            learnSlot = learnSlot == i ? -1 : i;
            for (int k = 1; k < ds::kNumSources; ++k) learnBase[k] = ds::sourceValue (proc.hub->state, k);
        };
    }
    hint.setText ("Learn: click, then move the control you want (tilt, stick, trigger, touchpad).", dontSendNotification);
    hint.setFont (ui::F (11.0f));
    modPage.addAndMakeVisible (hint);

    // play page
    for (int i = 0; i < ds::kNumAssignable; ++i) addChoice (playPage, ds::assignableIds[i], ds::assignableNames[i]);
    addChoice (playPage, "baseDegree", "R2 base chord"); addChoice (playPage, "arpRate", "Arp rate"); addChoice (playPage, "arpPattern", "Arp pattern");
    for (auto [id, text] : { std::pair<const char*, const char*> { "octave", "Octave" }, { "leadOct", "Lead octave" }, { "inversion", "Inversion" },
                             { "strum", "Strum (ms)" }, { "r2Curve", "R2 curve" }, { "arpRange", "Arp range" } })
        addKnob (playPage, id, text);
    playPage.addAndMakeVisible (leadBtn); playPage.addAndMakeVisible (colourBtn);
    attach (leadBtn, "leadStick"); attach (colourBtn, "colourStick");

    for (auto* c : { &deviceBox, &presetBox }) addAndMakeVisible (*c);
    for (auto* b : { &rescanBtn, &reconnectBtn, &recentreBtn }) addAndMakeVisible (*b);
    for (auto* b : { &bankBtn, &arpBtn, &latchBtn, &r2Btn, &ledBtn }) addAndMakeVisible (*b);
    status.setFont (ui::F (11.0f, true));
    status.setJustificationType (Justification::centredRight);
    addAndMakeVisible (status);
    presetLabel.setText ("PRESET", dontSendNotification);
    presetLabel.setFont (ui::F (10.5f, true));
    addAndMakeVisible (presetLabel);

    const char* tabNames[3] = { "SOUND", "TILT & ASSIGN", "BUTTONS & CHORDS" };
    for (int i = 0; i < 3; ++i)
    {
        tabs[i].setButtonText (tabNames[i]);
        tabs[i].onClick = [this, i] { showPage (i); };
        addAndMakeVisible (tabs[i]);
    }

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Choose a sound...");
    presetBox.onChange = [this] { proc.loadPreset (presetBox.getSelectedId() - 1); };

    deviceBox.onChange = [this]
    {
        const int id = deviceBox.getSelectedId();
        if (id == 1) proc.hub->selectDevice ({});
        else if (id >= 2) proc.hub->selectDevice (deviceBox.getText());
    };
    rescanBtn.onClick = [this] { proc.hub->rescan(); refreshDevices(); };
    reconnectBtn.onClick = [this] { proc.hub->reconnect(); refreshDevices(); };
    recentreBtn.onClick = [this] { proc.hub->requestRecentre(); };
    bankBtn.onClick = [this] { proc.bankJazz = bankBtn.getToggleState(); };
    arpBtn.onClick = [this] { proc.arpOn = arpBtn.getToggleState(); };
    latchBtn.onClick = [this] { proc.latch = latchBtn.getToggleState(); };
    attach (r2Btn, "r2expr"); attach (ledBtn, "ledOn");

    setSize (1100, 720);
    showPage (0);
    refreshDevices();
    startTimerHz (20);
}

DualSenseEditor::~DualSenseEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DualSenseEditor::showPage (int index)
{
    currentPage = index;
    soundPage.setVisible (index == 0);
    modPage.setVisible (index == 1);
    playPage.setVisible (index == 2);
    for (int i = 0; i < 3; ++i) tabs[i].setToggleState (i == index, dontSendNotification);
}

void DualSenseEditor::refreshDevices()
{
    lastDevVersion = proc.hub->getDevicesVersion();
    deviceBox.clear (dontSendNotification);
    deviceBox.addItem ("Auto (first controller)", 1);
    int sel = 1, id = 2;
    for (auto& d : proc.hub->getDevices())
    {
        deviceBox.addItem (d.name, id);
        if (d.name == proc.hub->getPreferred()) sel = id;
        ++id;
    }
    deviceBox.setSelectedId (sel, dontSendNotification);
}

void DualSenseEditor::timerCallback()
{
    if (proc.hub->getDevicesVersion() != lastDevVersion) refreshDevices();
    if (learnSlot >= 0)
    {
        int best = 0;
        float bestDelta = 0.45f;
        for (int k = 1; k < ds::kNumSources - 1; ++k)
        {
            const float d = std::abs (ds::sourceValue (proc.hub->state, k) - learnBase[k]);
            if (d > bestDelta) { bestDelta = d; best = k; }
        }
        if (best > 0)
        {
            if (auto* prm = proc.apvts.getParameter ("modS" + String (learnSlot + 1)))
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) best));
            learnSlot = -1;
        }
    }
    for (int i = 0; i < ds::kNumSlots; ++i)
        slots[i].learn.setButtonText (i == learnSlot ? "Move..." : "Learn");
    bankBtn.setToggleState (proc.bankJazz.load(), dontSendNotification);
    arpBtn.setToggleState (proc.arpOn.load(), dontSendNotification);
    latchBtn.setToggleState (proc.latch.load(), dontSendNotification);
    const bool c = proc.hub->state.connected.load();
    const String on  = String (CharPointer_UTF8 ("\xe2\x97\x8f ")) + proc.hub->getConnectedName() + "  -  " + proc.hub->getBatteryText();
    const String off = String (CharPointer_UTF8 ("\xe2\x97\x8b ")) + "No controller - pair the DualSense in Bluetooth settings (PS + Create), then press Scan";
    status.setText (c ? on : off, dontSendNotification);
    status.setColour (Label::textColourId, c ? Colour (0xff35e0c2) : Colour (0xffff9f43));
}

void DualSenseEditor::drawBackground (Graphics& g, int w, int h)
{
    // gunmetal brushed faceplate
    ColourGradient plate (Colour (0xff3b3f46), 0, 0, Colour (0xff1a1c20), 0, (float) h, false);
    g.setGradientFill (plate); g.fillAll();
    Random r (7);
    for (int y = 0; y < h; ++y)
    {
        g.setColour (Colour::fromFloatRGBA (1, 1, 1, r.nextFloat() * 0.035f));
        g.drawHorizontalLine (y, 0.0f, (float) w);
        if (r.nextInt (3) == 0) { g.setColour (Colours::black.withAlpha (r.nextFloat() * 0.07f)); g.drawHorizontalLine (y, 0.0f, (float) w); }
    }
    // walnut cheeks
    const int cw = 26;
    for (int side = 0; side < 2; ++side)
    {
        const int x0 = side == 0 ? 0 : w - cw;
        ColourGradient wood (Colour (0xff6a3f22), (float) x0, 0, Colour (0xff3c2212), (float) (x0 + cw), 0, false);
        g.setGradientFill (wood); g.fillRect (x0, 0, cw, h);
        Random wr (side * 99 + 3);
        for (int i = 0; i < 70; ++i)
        {
            const float x = (float) x0 + wr.nextFloat() * (float) cw;
            g.setColour ((wr.nextBool() ? Colours::black : Colour (0xffb07a4a)).withAlpha (0.10f + wr.nextFloat() * 0.12f));
            g.drawLine (x, 0, x + wr.nextFloat() * 4.0f - 2.0f, (float) h, 0.6f + wr.nextFloat());
        }
        g.setColour (Colours::black.withAlpha (0.5f)); g.drawVerticalLine (side == 0 ? cw : w - cw - 1, 0.0f, (float) h);
        g.setColour (Colours::white.withAlpha (0.12f)); g.drawVerticalLine (side == 0 ? cw + 1 : w - cw - 2, 0.0f, (float) h);
    }
    // top strip
    g.setColour (Colour (0xff101215)); g.fillRect (cw, 0, w - 2 * cw, 58);
    g.setColour (Colours::black); g.drawHorizontalLine (58, (float) cw, (float) (w - cw));
    g.setColour (Colours::white.withAlpha (0.1f)); g.drawHorizontalLine (59, (float) cw, (float) (w - cw));
    // screen bezel
    const auto sb = screen.getBounds().toFloat().expanded (8.0f);
    ColourGradient bez (Colour (0xff0a0b0d), 0, sb.getY(), Colour (0xff373b42), 0, sb.getBottom(), false);
    g.setGradientFill (bez); g.fillRoundedRectangle (sb, 14.0f);
    g.setColour (Colours::black); g.drawRoundedRectangle (sb, 14.0f, 2.0f);
    // screws
    for (float sx : { (float) cw + 10.0f, (float) w - cw - 10.0f })
        for (float sy : { 10.0f, (float) h - 10.0f })
            ui::screw (g, sx, sy, 5.0f, sx * 0.37f + sy);
    // title
    g.setColour (Colours::black.withAlpha (0.8f)); g.setFont (ui::F (24.0f, true));
    g.drawText ("DUALSENSE SYNTH", cw + 18, 7, 320, 30, Justification::left);
    g.setColour (Colour (0xffe9edf1)); g.drawText ("DUALSENSE SYNTH", cw + 18, 6, 320, 30, Justification::left);
    g.setColour (Colour (0xff35e0c2)); g.setFont (ui::F (10.0f, true));
    g.drawText ("GAMEPAD CHORD INSTRUMENT", cw + 20, 31, 320, 14, Justification::left);
}

void DualSenseEditor::paint (Graphics& g)
{
    if (bg.isNull() || bg.getWidth() != getWidth() || bg.getHeight() != getHeight())
    {
        bg = Image (Image::ARGB, getWidth(), getHeight(), true);
        Graphics bgg (bg);
        drawBackground (bgg, getWidth(), getHeight());
    }
    g.drawImageAt (bg, 0, 0);
}

void DualSenseEditor::resized()
{
    const int cw = 26, x0 = cw + 12, width = getWidth() - 2 * (cw + 12);

    // top bar: controller selector, small, top right
    {
        Rectangle<int> right (x0 + width - 560, 8, 560, 42);
        auto row = right.removeFromTop (24);
        recentreBtn.setBounds (row.removeFromRight (92).reduced (1));
        reconnectBtn.setBounds (row.removeFromRight (82).reduced (1));
        rescanBtn.setBounds (row.removeFromRight (50).reduced (1));
        deviceBox.setBounds (row.reduced (1));
        status.setBounds (right.withTrimmedTop (3));
    }
    screen.setBounds (x0, 68, width, 176);

    // global row
    {
        Rectangle<int> row (x0, 254, width, 42);
        auto pr = row.removeFromLeft (200);
        presetLabel.setBounds (pr.removeFromTop (14));
        presetBox.setBounds (pr.reduced (0, 1));
        row.removeFromLeft (10);
        choice ("key").setBounds (row.removeFromLeft (80)); row.removeFromLeft (10);
        choice ("scale").setBounds (row.removeFromLeft (140)); row.removeFromLeft (14);
        row = row.withTrimmedTop (14);
        const int tw = (row.getWidth() - 4 * 8) / 5;
        for (auto* b : { &bankBtn, &arpBtn, &latchBtn, &r2Btn, &ledBtn }) { b->setBounds (row.removeFromLeft (tw)); row.removeFromLeft (8); }
    }
    {
        Rectangle<int> row (x0, 305, width, 26);
        for (auto& t : tabs) { t.setBounds (row.removeFromLeft (180)); row.removeFromLeft (6); }
    }
    const Rectangle<int> page (x0, 338, width, 370);
    soundPage.setBounds (page); modPage.setBounds (page); playPage.setBounds (page);

    auto rowOfKnobs = [this] (Rectangle<int> r, std::initializer_list<const char*> ids)
    {
        const int w = r.getWidth() / (int) ids.size();
        for (auto* id : ids) knob (id).setBounds (r.removeFromLeft (w));
    };
    auto rowOfChoices = [this] (Rectangle<int> r, std::initializer_list<const char*> ids)
    {
        const int w = r.getWidth() / (int) ids.size();
        for (auto* id : ids) choice (id).setBounds (r.removeFromLeft (w).reduced (4, 0));
    };

    // ---- SOUND
    soundPage.panels = { { "OSCILLATORS", { 0, 0, 508, 252 } }, { "ENVELOPE", { 0, 260, 508, 110 } },
                         { "FILTER", { 516, 0, width - 516, 160 } }, { "EFFECTS", { 516, 168, width - 516, 202 } } };
    rowOfChoices ({ 6, 22, 496, 38 }, { "wave", "waveB", "leadWave" });
    rowOfKnobs ({ 6, 68, 496, 88 }, { "unison", "detune", "spread", "pw", "bass" });
    rowOfKnobs ({ 6, 158, 496, 88 }, { "bLevel", "bOct", "bSemi", "sub", "noise" });
    rowOfKnobs ({ 6, 276, 496, 90 }, { "attack", "decay", "sustain", "release", "glide" });
    const int rw = width - 516 - 12;
    choice ("filterType").setBounds (526, 22, 160, 38);
    rowOfKnobs ({ 522, 64, rw, 90 }, { "cutoff", "res", "drive", "fenvAmt", "fenvDecay" });
    choice ("delayDiv").setBounds (526, 190, 160, 38);
    rowOfKnobs ({ 522, 250, rw, 96 }, { "chorus", "delay", "delayFb", "reverb", "revSize", "volume" });

    // ---- TILT & ASSIGN
    modPage.panels = { { "ASSIGNMENTS  (source  >  target, amount)", { 0, 0, 656, 370 } },
                       { "TILT", { 664, 0, width - 664, 130 } }, { "LFO", { 664, 138, width - 664, 232 } } };
    for (int i = 0; i < ds::kNumSlots; ++i)
    {
        auto& sl = slots[i];
        const int y = 26 + i * 39;
        sl.number.setBounds (8, y, 22, 28);
        sl.source.setBounds (32, y + 2, 164, 24);
        sl.target.setBounds (204, y + 2, 150, 24);
        sl.amount.setBounds (360, y, 222, 28);
        sl.learn.setBounds (588, y + 2, 60, 24);
    }
    hint.setBounds (10, 342, 636, 20);
    rowOfKnobs ({ 668, 26, width - 672, 94 }, { "bendRange", "tiltRange", "tiltDead", "tiltSmooth" });
    choice ("lfoShape").setBounds (676, 164, 160, 38);
    rowOfKnobs ({ 668, 220, width - 672, 100 }, { "lfoRate", "lfoPitch", "lfoCut" });

    // ---- BUTTONS & CHORDS
    playPage.panels = { { "CONTROLLER BUTTONS", { 0, 0, 500, 370 } }, { "CHORDS, MELODY, ARPEGGIO", { 508, 0, width - 508, 370 } } };
    for (int i = 0; i < ds::kNumAssignable; ++i)
    {
        auto& c = choice (ds::assignableIds[i]);
        c.setBounds (i % 2 == 0 ? 12 : 256, 30 + (i / 2) * 62, 232, 40);
    }
    rowOfChoices ({ 514, 26, width - 520, 38 }, { "baseDegree", "arpRate", "arpPattern" });
    rowOfKnobs ({ 514, 90, width - 520, 100 }, { "octave", "leadOct", "inversion" });
    rowOfKnobs ({ 514, 202, width - 520, 100 }, { "strum", "r2Curve", "arpRange" });
    leadBtn.setBounds (522, 320, 230, 30);
    colourBtn.setBounds (762, 320, 240, 30);
    bg = {};
    repaint();
}
