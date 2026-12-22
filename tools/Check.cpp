// Headless smoke test + editor screenshots, run by CI. Usage: ds_check <output-dir>
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static int failures = 0;
static void expect (bool ok, const char* what, double value)
{
    std::printf ("%s %s (%.5f)\n", ok ? "PASS" : "FAIL", what, value);
    if (! ok) { std::printf ("::error::FAIL %s (%.5f)\n", what, value); ++failures; }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> base (createPluginFilter());
    auto& proc = static_cast<DualSenseProcessor&> (*base);
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    auto& st = proc.hub->state;

    auto run = [&] (int blocks)
    {
        double peak = 0;
        for (int i = 0; i < blocks; ++i)
        {
            proc.processBlock (buf, midi);
            peak = juce::jmax (peak, (double) buf.getMagnitude (0, 512));
        }
        return peak;
    };

    expect (run (20) < 0.001, "silent at rest", run (1));
    st.vrt = 1.0f;
    const double on = run (100);
    expect (on > 0.02, "R2 alone plays the base chord", on);
    expect (proc.uiDegree.load() == 0, "base chord is degree I", proc.uiDegree.load());
    st.virtualButtons = ds::Square;
    run (20);
    expect (proc.uiDegree.load() == 4, "R2 + square plays degree V", proc.uiDegree.load());
    st.virtualButtons = 0;
    st.tiltRoll = 1.0f;
    const double bent = run (50);
    expect (bent > 0.02, "tilted chord still sounds", bent);
    st.tiltRoll = 0.0f;
    st.vrt = 0.0f;
    run (600);
    const double tail = run (20);
    expect (tail < 0.02, "fades after R2 release", tail);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.loadPreset (i);
        st.vrt = 1.0f;
        const double p = run (80);
        expect (p > 0.01 && p <= 1.0, proc.getProgramName (i).toRawUTF8(), p);
        st.vrt = 0.0f;
        run (100);
    }

    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "shots"));
    out.createDirectory();
    proc.loadPreset (0);
    st.vrt = 0.8f;
    run (20);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    for (int i = 0; i < 3; ++i)
    {
        static_cast<DualSenseEditor&> (*ed).showPage (i);
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const auto f = out.getChildFile ("page" + juce::String (i + 1) + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    return failures == 0 ? 0 : 1;
}
