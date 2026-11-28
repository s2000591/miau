#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Params.h"
#include "SafetyChain.h"
#include "TextMeow.h"
#include "Morph.h"

class MiauProcessor : public juce::AudioProcessor,
                      private juce::AudioProcessorValueTreeState::Listener,
                      private juce::AsyncUpdater
{
public:
    MiauProcessor();
    ~MiauProcessor() override;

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
    // rakennetaan viestisäikeessä ja vaihdetaan äänisäikeelle atomisella osoittimella.
    void setMeowText (const juce::String& text);
    juce::String getMeowText() const { return apvts.state.getProperty ("meowText", "").toString(); }
    const miau::Vocalization* writtenVoc() const { return written.load(); }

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
    void writeSlot (int slot, const juce::String& name, const std::function<float (const juce::String&)>& value);
    void ensureSlots();
    void rebuildSlotCache();

    juce::SpinLock slotLock;
    miau::EngineParams slotParams[numSlots];   // viestisäie kirjoittaa (lukko)
    miau::EngineParams slotAudio[numSlots];    // äänisäikeen kopio
    float p (const char* pid) const { return apvts.getRawParameterValue (pid)->load(); }

    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { rebuildWritten(); }
    void rebuildWritten();

    std::atomic<const miau::Vocalization*> written { nullptr };
    // vanhat rakennelmat pidetään elossa (soiva ääni voi vielä käyttää niitä); pieniä
    std::vector<std::unique_ptr<miau::WrittenMeow>> writtenKeep;
    miau::Engine engine;
    kh::SafetyChain safety;
    int currentProgram = 0;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiauProcessor)
};
