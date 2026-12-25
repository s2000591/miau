// Testi: soittaa jokaisen tehdaspresetin pluginin läpi (NaN-, taso- ja
// hiljaisuustarkistus) ja tallentaa käyttöliittymästä kuvan.
//   cmake -B build -DMI_BUILD_TESTS=ON && cmake --build build --target RenderTest
//   ./build/RenderTest_artefacts/Release/RenderTest [kuva.png]
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MeowClips.h"
#include <juce_gui_basics/juce_gui_basics.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    MiauProcessor proc;
    const double sr = 48000;
    const int block = 256;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    if (argc >= 3 && juce::String (argv[1]) == "--inspect")
    {
        for (int arg = 2; arg < argc; ++arg)
        {
            const auto directory = juce::File::getCurrentWorkingDirectory().getChildFile (argv[arg]);
            auto paths = directory.findChildFiles (juce::File::findFiles, true, "*.wav");
            if (paths.isEmpty()) return 1;
            int valid = 0;
            for (const auto& file : paths)
            {
                juce::String error;
                auto curve = ImprintPanel::readWave (file, error);
                if (! curve.valid()) continue;
                if (! curve.hasTone) return 1;
                for (size_t j = 0; j < curve.pitch.size(); ++j)
                {
                    if (! (std::abs (curve.pitch[j]) <= 12 && curve.energy[j] >= 0 && curve.energy[j] <= 1.001f
                           && curve.air[j] >= 0 && curve.air[j] <= 1)) return 1;
                    for (const auto& partial : curve.partial)
                        if (! (partial[j] >= 0 && partial[j] <= 1.001f)) return 1;
                }
                ++valid;
            }
            std::printf ("%s  %d / %d\n", directory.getFileName().toRawUTF8(), valid, paths.size());
        }
        return 0;
    }
    if (argc >= 3 && juce::String (argv[1]) == "--meows")
    {
        const auto cwd = juce::File::getCurrentWorkingDirectory();
        clips::run (proc, cwd.getChildFile (argv[2]), argc > 3 ? cwd.getChildFile (argv[3]) : juce::File());
        return 0;
    }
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

    { // morph: A–B–C-pyyhkäisy ja lokeroiden tallennus projektin mukana
        proc.setCurrentProgram (0);
        proc.storeSlotFromCurrent (0);
        proc.loadPresetToSlot (1, 6);
        proc.loadPresetToSlot (2, clips::preset (proc, "Avaruuskissa"));
        auto set = [&proc] (const char* pid, float v) { auto* rp = proc.apvts.getParameter (pid); rp->setValueNotifyingHost (rp->convertTo0to1 (v)); };
        set (mi::id::morphOn, 1); set (mi::id::morphCount, 1);
        proc.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block);
        double sum = 0; bool bad = false;
        const int blocks = (int) (6 * sr / block);
        for (int b = 0; b < blocks; ++b)
        {
            set (mi::id::morph, (float) b / (float) blocks);
            juce::MidiBuffer midi;
            if (b % 120 == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100), 0);
            if (b % 120 == 110) midi.addEvent (juce::MidiMessage::noteOff (1, 62), 0);
            proc.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) { const float x = buf.getSample (0, i); bad |= ! std::isfinite (x); sum += (double) x * x; }
        }
        const double rms = std::sqrt (sum / (blocks * block));
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        MiauProcessor other;
        other.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool stateOk = other.slotName (1) == proc.slotName (1) && other.slotName (2) == proc.slotName (2)
                             && other.apvts.getRawParameterValue (mi::id::morphOn)->load() > 0.5f;
        if (bad || rms < 1e-4 || ! stateOk) ++failures;
        std::printf ("%-26s rms %.4f  lokerot: %s / %s / %s  tila %s\n", "MORPH A-B-C", rms, proc.slotName (0).toRawUTF8(),
                     proc.slotName (1).toRawUTF8(), proc.slotName (2).toRawUTF8(), stateOk ? "ok" : "VIRHE");
    }

    {
        proc.setCurrentProgram (0);
        proc.setMeowText ("mrrrAAu");
        proc.storeSlotFromCurrent (0);
        proc.loadPresetToSlot (1, clips::preset (proc, "Kirjoitettu: nnjjiaau"));
        proc.setMeowText ("");
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        proc.setStateInformation (state.getData(), (int) state.getSize());
        proc.applySlotToKnobs (0);
        const bool okA = proc.getMeowText() == "mrrrAAu";
        proc.applySlotToKnobs (1);
        const bool okB = proc.getMeowText() == "nnjjiaau";
        proc.applySlotToKnobs (2);
        if (! okA || ! okB || proc.getMeowText().isNotEmpty()) ++failures;
        std::puts ("Tekstilokerot ja tilan palautus tarkistettu");
    }

    {
        miau::Imprint curve;
        curve.duration = .93f;
        curve.pitch[7] = 4;
        curve.energy[7] = .83f;
        proc.setImprint (curve);
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        proc.setImprint ({});
        if (proc.imprintDuration() > 0) ++failures;
        proc.setStateInformation (state.getData(), (int) state.getSize());
        miau::Phrase copies[3];
        auto params = proc.preview (copies);
        if (! params.imprint.valid() || params.trace < .99f || std::abs (params.imprint.energy[7] - .83f) > .001f
            || std::abs (params.imprint.pitch[7] - 4) > .001f) ++failures;
        if (params.imprint.hasTone || params.tone != 0) ++failures;
        curve.hasTone = true;
        curve.partial[2][7] = .61f;
        curve.air[7] = .53f;
        proc.setImprint (curve);
        if (proc.preview (copies).tone != 1) ++failures;
        proc.apvts.getParameter (mi::id::tone)->setValueNotifyingHost (.4f);
        proc.getStateInformation (state);
        proc.setImprint ({});
        if (proc.preview (copies).tone != 0) ++failures;
        proc.setStateInformation (state.getData(), (int) state.getSize());
        params = proc.preview (copies);
        if (! params.imprint.hasTone || std::abs (params.tone - .4f) > .001f
            || std::abs (params.imprint.partial[2][7] - .61f) > .001f
            || std::abs (params.imprint.air[7] - .53f) > .001f) ++failures;
        proc.apvts.state.getChildWithName ("IMPRINT").getChild (7).removeProperty ("h3", nullptr);
        proc.getStateInformation (state);
        proc.setImprint ({});
        proc.setStateInformation (state.getData(), (int) state.getSize());
        params = proc.preview (copies);
        if (! params.imprint.valid() || params.imprint.hasTone) ++failures;
        proc.setImprint ({});
        std::puts ("Oma kaari, Oma sointi ja tilan palautus tarkistettu");
    }

    if (argc > 1)
    {
        proc.setCurrentProgram (clips::preset (proc, "Paju ja Rontti"));
        proc.prepareToPlay (sr, block);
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
