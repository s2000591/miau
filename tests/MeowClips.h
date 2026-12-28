#pragma once
#include "PluginProcessor.h"
#include "ImprintPanel.h"
#include <juce_audio_formats/juce_audio_formats.h>

// Kuuntelutesti. Kukin esimerkki on yksittäinen ääntely samalla koskettimella.
// Näytteet kulkevat oikean prosessorin ja kuulon turvaketjun läpi.
namespace clips
{
inline int preset (MiauProcessor& p, const char* name)
{
    for (int i = 0; i < p.getNumPrograms(); ++i)
        if (p.getProgramName (i) == mi::u8 (name)) return i;
    throw std::runtime_error (name);
}
inline void set (MiauProcessor& p, const char* name, float value)
{
    auto* param = p.apvts.getParameter (name);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

inline void run (MiauProcessor& p, juce::File directory, const juce::File& example)
{
    constexpr int rate = 48000, block = 192;
    directory.createDirectory();
    auto clip = [&] (const char* name, const char* patch, float seconds, float release,
                     int count, auto setup, auto motion)
    {
        const int span = (int) std::ceil (seconds * rate / block);
        const int total = count * span * block;
        juce::AudioBuffer<float> out (2, total);
        out.clear();
        p.setCurrentProgram (preset (p, patch));
        for (int i = 0; i < count; ++i)
        {
            setup (i);
            p.prepareToPlay (rate, block);
            for (int b = 0; b < span; ++b)
            {
                motion ((float) (b * block) / rate);
                juce::MidiBuffer midi;
                if (b == 12) midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 101), 0);
                if (b == (int) (release * rate / block)) midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
                juce::AudioBuffer<float> part (out.getArrayOfWritePointers(), 2, (i * span + b) * block, block);
                p.processBlock (part, midi);
            }
            const int fade = seconds > 7 ? rate : 2400;
            out.applyGainRamp ((i + 1) * span * block - fade, fade, 1, 0);
        }
        const float peak = out.getMagnitude (0, total);
        if (! (peak > .001f && peak <= .892f)) throw std::runtime_error (name);
        std::printf ("%s  %.2f s  peak %.3f\n", name, (double) total / rate, peak);
        auto file = directory.getChildFile (juce::String (name) + ".wav");
        if (file.exists()) throw std::runtime_error ("Valitse tyhjä kansio");
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        if (! stream) throw std::runtime_error (name);
        auto options = juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (2).withBitsPerSample (24);
        auto writer = juce::WavAudioFormat().createWriterFor (stream, options);
        if (! writer || ! writer->writeFromAudioSampleBuffer (out, 0, total)) throw std::runtime_error (name);
    };
    auto still = [] (float) {};
    auto unchanged = [] (int) {};
    clip ("01-Kissakoe", "Kissa", 1.36f, .35f, 7, [&] (int i)
    {
        p.setMeowText ("njiiAAuu");
        set (p, "cat", (float) i);
        set (p, "variation", 0);
        set (p, "fur", .8f);
    }, still);
    clip ("02-Paju-ja-Rontti", "Paju ja Rontti", 2.25f, .45f, 3, [&] (int i)
    {
        const char* text[] = { "njiiAAuu? | mrrRAU!", "mrrrAu | nnii?", "nJaaaaoou | hrraa!" };
        p.setMeowText (text[i]);
        set (p, "replyTime", i == 2 ? .17f : .63f);
        set (p, "mood", i == 1 ? -.56f : .36f);
    }, still);
    clip ("03-Lintu", "Lintu!", 2.85f, 1.64f, 2, [&] (int i)
    {
        if (i) p.setMeowText ("niiirra");
    }, still);
    clip ("04-Sulava-vokaali", "Siru sanoo ö", 5.6f, 4.3f, 1, unchanged, [&] (float t)
    {
        set (p, "vowel", std::clamp (.12f + t * .18f, .12f, .91f));
    });
    clip ("05-Muodonmuutos", "Kissa", 8.5f, 6.2f, 1, [&] (int)
    {
        const char* names[] = { "Kirjoitettu: njiiaaauu", "Siru sanoo ö", "Pakkasyön portinvartija" };
        for (int k = 0; k < 3; ++k) p.loadPresetToSlot (k, preset (p, names[k]));
        set (p, "morphCount", 1);
        set (p, "morphOn", 1);
    }, [&] (float t) { set (p, "morph", std::clamp ((t - .45f) / 5.25f, 0.0f, 1.0f)); });
    clip ("06-Riita-kuussa", "Riita kuussa", 1.92f, .42f, 3, [&] (int i)
    {
        const char* words[] = { "rriiÄÄou! | nJiii?", "hrrEEi | naa!", "nnJaaAAU! | hrriuu?" };
        p.setMeowText (mi::u8 (words[i]));
    }, still);
    if (example.existsAsFile())
    {
        juce::String error;
        const auto curve = ImprintPanel::readWave (example, error);
        if (! curve.valid()) throw std::runtime_error (error.toStdString());
        clip ("07-Lainattu-kaari", "Kissa", std::max (1.7f, curve.duration * 1.5f + .5f), .45f, 3, [&] (int i)
        {
            set (p, "variation", 0);
            set (p, "fur", .8f);
            if (i == 1) p.setImprint (curve);
            if (i == 2) set (p, "cat", 2);
        }, still);
    }
}
} // namespace clips
