#include "PluginProcessor.h"
#include "PluginEditor.h"

MiauProcessor::MiauProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", mi::createLayout())
{
    apvts.addParameterListener (mi::id::type, this);
}

MiauProcessor::~MiauProcessor()
{
    apvts.removeParameterListener (mi::id::type, this);
    cancelPendingUpdate();
}

void MiauProcessor::setMeowText (const juce::String& text)
{
    apvts.state.setProperty ("meowText", text, nullptr);
    rebuildWritten();
}

void MiauProcessor::rebuildWritten()
{
    const auto text = getMeowText().trim();
    if (text.isEmpty()) { written.store (nullptr); return; }
    const int type = juce::jlimit (0, miau::numTypes - 1, (int) std::lround (p (mi::id::type)));
    auto w = miau::buildWrittenMeow (text.toStdString(), miau::vocFor (type, 0));
    if (w == nullptr) { written.store (nullptr); return; }
    written.store (&w->voc);
    writtenKeep.push_back (std::move (w));
    // pidetään vain viimeisimmät; soiva ääni käyttää korkeintaan muutaman sekunnin vanhaa
    if (writtenKeep.size() > 64) writtenKeep.erase (writtenKeep.begin(), writtenKeep.begin() + 32);
}

bool MiauProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MiauProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    engine.setParams (readParams());
    prepared = true;
}

miau::EngineParams MiauProcessor::readParams() const
{
    using namespace mi;
    miau::EngineParams e;
    e.type = juce::jlimit (0, miau::numTypes - 1, (int) std::lround (p (id::type)));
    e.transpose = p (id::transpose);
    e.size = p (id::size);
    e.variation = p (id::variation);
    e.contour = p (id::contour);
    e.formTrack = p (id::formTrack);
    e.tension = p (id::tension);
    e.breath = p (id::breath);
    e.vibrato = p (id::vibrato);
    e.screech = p (id::screech);

    e.stretch = p (id::stretch);
    e.holdMode = juce::jlimit (0, 3, (int) std::lround (p (id::holdMode)));
    e.holdPos = p (id::holdPos);
    e.holdLen = p (id::holdLen);
    e.melt = p (id::melt);
    e.scrubRate = p (id::scrubRate);
    e.scrubDepth = p (id::scrubDepth);

    e.weird = p (id::weird);
    e.weirdTime = p (id::weirdTime);
    e.chaos = p (id::chaos);
    e.rough = p (id::rough);
    e.biphon = p (id::biphon);
    e.formShift = p (id::formShift);
    e.quant = p (id::quant);
    e.scale = juce::jlimit (0, miau::numScales - 1, (int) std::lround (p (id::scale)));
    e.comb = p (id::comb);
    e.combTune = p (id::combTune);

    e.gateOn = p (id::gateOn) > 0.5f;
    e.gateMode = juce::jlimit (0, 3, (int) std::lround (p (id::gateMode)));
    e.gateStepQ = gateRateQuarters ((int) std::lround (p (id::gateRate)));
    e.gateLen = p (id::gateLen);
    e.gateSmooth = p (id::gateSmooth);
    e.gateDepth = p (id::gateDepth);
    e.gateSwing = p (id::gateSwing);
    e.gateSteps = juce::jlimit (2, 16, (int) std::lround (p (id::gateSteps)));
    for (int i = 0; i < 16; ++i) e.steps[i] = p (id::step[i]) > 0.5f;

    e.room = p (id::room);
    e.volumeDb = p (id::volume);
    e.mono = p (id::mono) > 0.5f;
    e.glide = p (id::glide);
    e.written = written.load();
    return e;
}

void MiauProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    engine.setParams (readParams());
    {
        double bpm = 120.0, ppqPos = 0.0;
        bool playing = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) ppqPos = *q;
                playing = pos->getIsPlaying();
            }
        engine.setTransport (bpm, ppqPos, playing);
    }

    const int total = buffer.getNumSamples();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    int cursor = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > cursor)
        {
            engine.render (L + cursor, R + cursor, at - cursor);
            cursor = at;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff (m.isAllSoundOff());
        else if (m.isPitchWheel()) engine.setPitchBend ((m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
        else if (m.isControllerOfType (1)) engine.setModWheel (m.getControllerValue() / 127.0f);
    }
    if (cursor < total)
        engine.render (L + cursor, R + cursor, total - cursor);

    // kuulon turvaketju: aina viimeisenä, ei ohitusta
    safety.process (L, R, total);
}

int MiauProcessor::getNumPrograms() { return (int) mi::factoryPresets().size(); }

const juce::String MiauProcessor::getProgramName (int index)
{
    const auto& p = mi::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? mi::u8 (p[(size_t) index].name) : juce::String();
}

void MiauProcessor::setCurrentProgram (int index)
{
    const auto& presets = mi::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;
    currentProgram = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [pid, value] : presets[(size_t) index].values)
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    setMeowText (mi::u8 (presets[(size_t) index].text));
}

juce::AudioProcessorEditor* MiauProcessor::createEditor() { return new MiauEditor (*this); }

void MiauProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MiauProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            apvts.replaceState (tree);
            // asetetaan kaikki arvot suoraan (APVTS voi jättää pyöristetyn arvon päivittämättä)
            for (auto c : tree)
                if (auto* rp = apvts.getParameter (c.getProperty ("id").toString()))
                    rp->setValueNotifyingHost (rp->convertTo0to1 ((float) (double) c.getProperty ("value")));
            rebuildWritten();
        }
}

#ifndef MI_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MiauProcessor(); }
#endif
