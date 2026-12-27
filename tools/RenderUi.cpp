#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_gui_extra/juce_gui_extra.h>
#include <iostream>

namespace
{
bool writePng (const juce::Image& image, const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::FileOutputStream stream (file);
    if (! stream.openedOk())
        return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream (image, stream);
}

juce::Image renderEditor (SlabScrewProcessor& proc, float scale)
{
    SlabScrewEditor editor (proc);
    editor.applyScale (scale, false);
    editor.setVisible (true);
    editor.resized();
    for (int i = 0; i < 12; ++i)
        editor.refreshUi();

    juce::Image image (juce::Image::ARGB, editor.getWidth(), editor.getHeight(), true);
    juce::Graphics g (image);
    editor.paintEntireComponent (g, true);
    return image;
}
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::ignoreUnused (argc, argv);

    SlabScrewProcessor proc;
    proc.prepareToPlay (44100.0, 512);

    // Feed a short burst so live waveforms are not empty.
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int blk = 0; blk < 24; ++blk)
    {
        for (int i = 0; i < 512; ++i)
        {
            const float t = static_cast<float> (blk * 512 + i) / 44100.0f;
            const float s = 0.18f * (std::sin (2.0f * 3.14159265f * 196.00f * t)
                                   + std::sin (2.0f * 3.14159265f * 233.08f * t)
                                   + std::sin (2.0f * 3.14159265f * 293.66f * t));
            buf.setSample (0, i, s);
            buf.setSample (1, i, s * 0.92f);
        }
        proc.processBlock (buf, midi);
    }

    juce::Thread::sleep (900);

    const auto img75 = renderEditor (proc, 0.75f);
    const auto img100 = renderEditor (proc, 1.00f);

    const juce::File docs ("/agent/repos/tmp-08b738105b9639f4/docs/slab-screw.png");
    const juce::File a75 ("/opt/cursor/artifacts/slab-screw-75.png");
    const juce::File a100 ("/opt/cursor/artifacts/slab-screw-100.png");

    const bool okDocs = writePng (img100, docs);
    const bool ok75 = writePng (img75, a75);
    const bool ok100 = writePng (img100, a100);

    std::cout << "Wrote " << docs.getFullPathName() << " " << (okDocs ? "ok" : "FAIL") << "\n";
    std::cout << "Wrote " << a75.getFullPathName() << " " << (ok75 ? "ok" : "FAIL") << "\n";
    std::cout << "Wrote " << a100.getFullPathName() << " " << (ok100 ? "ok" : "FAIL") << "\n";
    return (okDocs && ok75 && ok100) ? 0 : 1;
}
