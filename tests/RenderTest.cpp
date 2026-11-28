// Testi: soittaa jokaisen tehdaspresetin pluginin läpi (NaN-, taso- ja
// hiljaisuustarkistus) ja tallentaa käyttöliittymästä kuvan.
//   cmake -B build -DMI_BUILD_TESTS=ON && cmake --build build --target RenderTest
//   ./build/RenderTest_artefacts/Release/RenderTest [kuva.png]
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    MiauProcessor proc;
    const double sr = 48000;
    const int block = 256;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    int failures = 0;

    for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
    {
        proc.setCurrentProgram (pr);
        proc.prepareToPlay (sr, block); // nollaa tilan
        juce::AudioBuffer<float> buf (2, block);
        double sum = 0;
        float peak = 0;
        bool bad = false;
        const int blocks = (int) (3.5 * sr / block);
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            if (b == 2) midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 90), 10);
            if (b == blocks / 2) { midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0); midi.addEvent (juce::MidiMessage::noteOff (1, 64), 0); }
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i)
                {
                    const float x = buf.getSample (ch, i);
                    if (! std::isfinite (x)) bad = true;
                    peak = std::max (peak, std::abs (x));
                    sum += (double) x * x;
                }
        }
        const double rms = std::sqrt (sum / (blocks * block * 2.0));
        const bool silent = rms < 1e-4;
        if (bad || silent) ++failures;
        std::printf ("%-26s huippu %.3f  rms %.4f %s\n", proc.getProgramName (pr).toRawUTF8(), peak, rms,
                     bad ? "NaN!" : (silent ? "HILJAINEN!" : ""));
    }

    if (argc > 1)
    {
        int snap = 3;
        for (int i = 0; i < proc.getNumPrograms(); ++i)
            if (proc.getProgramName (i).startsWith ("Kirjoitettu")) { snap = i; break; }
        proc.setCurrentProgram (snap);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("kuva: %s\n", out.getFullPathName().toRawUTF8());
    }
    std::printf (failures == 0 ? "OK\n" : "VIRHEITÄ: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
