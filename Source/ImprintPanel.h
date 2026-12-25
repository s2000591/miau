#pragma once
#include "PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>

// Lukija elää vain tuonnin ajan. Tuloksen vastaanotto ja kaikki muutokset
// projektin tilaan tapahtuvat viestisäikeessä.
class ImprintPanel final : public juce::Component, private juce::Thread, private juce::Timer
{
public:
    explicit ImprintPanel (MiauProcessor& p) : Thread ("Miau WAV"), proc (p)
    {
        addAndMakeVisible (load);
        addAndMakeVisible (clear);
        addAndMakeVisible (status);
        load.setTooltip (mi::u8 ("Yksi maukaisu, WAV, 80 ms – 8 s. Voit myös pudottaa tiedoston ikkunaan. Projektiin jäävät vain käyrät."));
        clear.setTooltip (mi::u8 ("Poista tuodun maukaisun sävel-, voimakkuus- ja sointikäyrät projektista."));
        status.setFont (juce::FontOptions (13.0f));
        const juce::Component::SafePointer<ImprintPanel> safe (this);
        load.onClick = [this, safe]
        {
            chooser = std::make_unique<juce::FileChooser> ("Miau WAV", juce::File(), "*.wav");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe] (const juce::FileChooser& f)
            {
                if (safe && f.getResult().existsAsFile()) safe->open (f.getResult());
            });
        };
        clear.onClick = [this] { proc.setImprint ({}); errorTicks = 0; refresh(); };
        refresh();
        startTimerHz (8);
    }

    ~ImprintPanel() override
    {
        stopTimer();
        stopThread (-1);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (8, 2);
        auto buttons = r.removeFromTop (28);
        load.setBounds (buttons.removeFromLeft (122));
        buttons.removeFromLeft (6);
        clear.setBounds (buttons.removeFromLeft (70));
        status.setBounds (r.removeFromTop (26));
    }

    void open (const juce::File& file)
    {
        if (busy) return;
        source = file;
        load.setEnabled (false);
        clear.setEnabled (false);
        status.setText (mi::u8 ("Tutkitaan…"), juce::dontSendNotification);
        busy = startThread();
        if (! busy) refresh();
    }

    static miau::Imprint readWave (const juce::File& file, juce::String& error)
    {
        error = mi::u8 ("WAV-tiedostoa ei voitu lukea");
        juce::WavAudioFormat format;
        auto stream = file.createInputStream();
        if (! stream) return {};
        std::unique_ptr<juce::AudioFormatReader> reader (format.createReaderFor (stream.release(), true));
        if (! reader) return {};
        const auto rate = reader->sampleRate;
        const auto length = reader->lengthInSamples;
        if (reader->numChannels < 1 || reader->numChannels > 2 || ! (rate >= 8000 && rate <= 192000))
        {
            error = mi::u8 ("Tarvitaan mono/stereo, 8–192 kHz");
            return {};
        }
        if ((double) length < .08 * rate || (double) length > 8 * rate)
        {
            error = mi::u8 ("Rajaa ääni välille 0,08–8 s");
            return {};
        }
        juce::AudioBuffer<float> audio ((int) reader->numChannels, (int) length);
        if (! reader->read (&audio, 0, (int) length, 0, true, true)) return {};
        // Älä kumoa vastavaiheista stereota summauksella.
        const int ch = audio.getNumChannels() == 2 && audio.getRMSLevel (1, 0, (int) length)
                       > audio.getRMSLevel (0, 0, (int) length) ? 1 : 0;
        auto curve = miau::analysis::analyse (audio.getReadPointer (ch), (int) length, rate);
        error = curve.valid() ? juce::String() : mi::u8 ("Ei selvää sävelkorkeutta");
        return curve;
    }

private:
    void run() override
    {
        result = readWave (source, error);
        ready.store (true);
    }

    void timerCallback() override
    {
        if (busy)
        {
            if (! ready.load() || isThreadRunning()) return;
            ready.store (false);
            busy = false;
            if (result.valid()) { proc.setImprint (result); errorTicks = 0; }
            else errorTicks = 36;
        }
        refresh();
    }

    void refresh()
    {
        const float duration = proc.imprintDuration();
        load.setEnabled (true);
        clear.setEnabled (duration > 0);
        const auto label = duration > 0 ? mi::u8 ("Oma kaari  ·  ") + juce::String (duration, 2) + " s"
                                        : mi::u8 ("Pudota WAV  ·  0,08–8 s");
        status.setText (errorTicks > 0 ? error : label, juce::dontSendNotification);
        if (errorTicks > 0) --errorTicks;
    }

    MiauProcessor& proc;
    juce::TextButton load { "Tuo maukaisu" }, clear { "Poista" };
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File source;
    juce::String error;
    miau::Imprint result;
    std::atomic<bool> ready { false };
    bool busy = false;
    int errorTicks = 0;
};
