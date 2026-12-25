#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Params.h"
#include "SafetyChain.h"
#include "TextMeow.h"
#include "Morph.h"

class MiauProcessor : public juce::AudioProcessor
{
public:
    MiauProcessor();
    ~MiauProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Miau"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    miau::Telemetry& telemetry() { return engine.tele; }

    // Kirjoitettu maukaisu: teksti tallentuu tilaan (ValueTree-ominaisuus), liikerata
    // rakennetaan editorissa ja kopioidaan äänisäikeelle ilman odotusta.
    void setMeowText (const juce::String& text);
    juce::String getMeowText() const { return apvts.state.getProperty ("meowText", "").toString(); }
    void setImprint (const miau::Imprint& curve);
    float imprintDuration() const;
    miau::EngineParams preview (miau::Phrase (&phrases)[3], bool second = false) const;

    // Morph-lokerot A, B, C: kukin on tilannekuva kaikista säätimistä (paitsi morph-säätimet).
    // Tallentuvat projektin mukana (ValueTree-lapsi MORPH).
    static constexpr int numSlots = 3;
    void storeSlotFromCurrent (int slot);
    void loadPresetToSlot (int slot, int presetIndex);
    void applySlotToKnobs (int slot);   // lokero säätimiin ja Morph pois, jotta muokkaus kuuluu
    juce::String slotName (int slot) const;

private:
    miau::EngineParams readParams() const;
    static miau::EngineParams paramsFrom (const std::function<float (const char*)>& get);
    juce::ValueTree slotTree (int slot);
    void writeSlot (int slot, const juce::String& name, const juce::String& text, const std::function<float (const juce::String&)>& value);
    void ensureSlots();
    void rebuildSlotCache();

    mutable juce::SpinLock slotLock;
    miau::Dialogue written, slotText[numSlots];
    miau::Phrase audioText, audioAnswer, slotAudioText[numSlots], slotAnswer[numSlots];
    miau::Imprint imprint, audioImprint;
    void readImprint();
    bool dirty = true;
    void syncCache(); // slotLock hallussa
    miau::EngineParams slotParams[numSlots];   // viestisäie kirjoittaa (lukko)
    miau::EngineParams slotAudio[numSlots];    // äänisäikeen kopio
    float p (const char* pid) const { return apvts.getRawParameterValue (pid)->load(); }

    void rebuildWritten();

    miau::Engine engine;
    kh::SafetyChain safety;
    int currentProgram = 0;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiauProcessor)
};
