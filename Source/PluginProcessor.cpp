#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace { juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); } }

MiauProcessor::MiauProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", mi::createLayout())
{
    ensureSlots();
}

// ---------------------------------------------------------------------------
// Morph-lokerot
juce::ValueTree MiauProcessor::slotTree (int slot)
{
    auto morph = apvts.state.getOrCreateChildWithName ("MORPH", nullptr);
    while (morph.getNumChildren() < numSlots) morph.appendChild (juce::ValueTree ("SLOT"), nullptr);
    return morph.getChild (juce::jlimit (0, numSlots - 1, slot));
}

void MiauProcessor::writeSlot (int slot, const juce::String& name, const juce::String& text, const std::function<float (const juce::String&)>& value)
{
    auto t = slotTree (slot);
    t.removeAllProperties (nullptr);
    t.setProperty ("name", name, nullptr);
    t.setProperty ("meowText", text, nullptr);
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (! mi::isMorphParam (rp->paramID))
                t.setProperty (juce::Identifier (rp->paramID), value (rp->paramID), nullptr);
    rebuildSlotCache();
}

void MiauProcessor::storeSlotFromCurrent (int slot)
{
    writeSlot (slot, u8 ("Omat säädöt"), getMeowText(), [this] (const juce::String& pid) { return apvts.getRawParameterValue (pid)->load(); });
}

void MiauProcessor::loadPresetToSlot (int slot, int presetIndex)
{
    const auto& presets = mi::factoryPresets();
    if (! juce::isPositiveAndBelow (presetIndex, (int) presets.size())) return;
    const auto& pr = presets[(size_t) presetIndex];
    writeSlot (slot, mi::u8 (pr.name), mi::u8 (pr.text), [this, &pr] (const juce::String& pid)
    {
        for (const auto& [id, v] : pr.values)
            if (pid == id) return v;
        auto* rp = apvts.getParameter (pid);
        return rp->convertFrom0to1 (rp->getDefaultValue());
    });
}

void MiauProcessor::applySlotToKnobs (int slot)
{
    auto t = slotTree (slot);
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            if (mi::isMorphParam (rp->paramID)) continue;
            const juce::Identifier key (rp->paramID);
            const float v = t.hasProperty (key) ? (float) (double) t.getProperty (key) : rp->convertFrom0to1 (rp->getDefaultValue());
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
        }
    setMeowText (t.getProperty ("meowText").toString());
    if (auto* m = apvts.getParameter (mi::id::morphOn)) m->setValueNotifyingHost (0.0f);
}

juce::String MiauProcessor::slotName (int slot) const
{
    auto morph = apvts.state.getChildWithName ("MORPH");
    if (! morph.isValid() || slot >= morph.getNumChildren()) return {};
    return morph.getChild (slot).getProperty ("name").toString();
}

void MiauProcessor::ensureSlots()
{
    auto morph = apvts.state.getChildWithName ("MORPH");
    bool ok = morph.isValid() && morph.getNumChildren() >= numSlots;
    for (int i = 0; ok && i < numSlots; ++i) ok = morph.getChild (i).hasProperty ("name");
    if (! ok)
    {
        const auto& presets = mi::factoryPresets();
        for (int k = 0; k < numSlots; ++k)
            for (int i = 0; i < (int) presets.size(); ++i)
                if (juce::String (presets[(size_t) i].name) == mi::defaultSlotPresets[k]) { loadPresetToSlot (k, i); break; }
    }
    rebuildSlotCache();
}

void MiauProcessor::rebuildSlotCache()
{
    miau::EngineParams tmp[numSlots];
    miau::Dialogue words[numSlots];
    for (int k = 0; k < numSlots; ++k)
    {
        auto t = slotTree (k);
        // 0.4: sama teksti kaikilla lokeroilla. Tallenna se kerran siirrossa.
        if (! t.hasProperty ("meowText")) t.setProperty ("meowText", getMeowText(), nullptr);
        tmp[k] = paramsFrom ([this, &t] (const char* pid)
        {
            const juce::Identifier key (pid);
            if (t.hasProperty (key)) return (float) (double) t.getProperty (key);
            auto* rp = apvts.getParameter (pid);
            return rp->convertFrom0to1 (rp->getDefaultValue());
        });
        words[k] = miau::buildDialogue (t.getProperty ("meowText").toString().substring (0, miau::maxDialogue).toStdString(), tmp[k].type);
    }
    const juce::SpinLock::ScopedLockType sl (slotLock);
    for (int k = 0; k < numSlots; ++k)
    {
        slotParams[k] = tmp[k];
        std::swap (slotText[k], words[k]);
    }
    dirty = true;
}

void MiauProcessor::setMeowText (const juce::String& text)
{
    apvts.state.setProperty ("meowText", text.substring (0, miau::maxDialogue), nullptr);
    rebuildWritten();
}

void MiauProcessor::rebuildWritten()
{
    // Ääntely voi vaihtua automaatiolla. Sen sävelkaari sidotaan vasta nuotin alussa.
    auto next = miau::buildDialogue (getMeowText().substring (0, miau::maxDialogue).toStdString(), 0);
    const juce::SpinLock::ScopedLockType sl (slotLock);
    std::swap (written, next);
    dirty = true;
}

void MiauProcessor::setImprint (const miau::Imprint& curve)
{
    juce::ValueTree data ("IMPRINT");
    if (curve.valid())
    {
        data.setProperty ("duration", curve.duration, nullptr);
        if (curve.hasTone) data.setProperty ("toneVersion", 1, nullptr);
        for (size_t i = 0; i < curve.pitch.size(); ++i)
        {
            juce::ValueTree point ("POINT");
            point.setProperty ("pitch", curve.pitch[i], nullptr);
            point.setProperty ("energy", curve.energy[i], nullptr);
            if (curve.hasTone)
            {
                point.setProperty ("air", curve.air[i], nullptr);
                for (size_t k = 0; k < curve.partial.size(); ++k)
                    point.setProperty (juce::Identifier ("h" + juce::String ((int) k + 1)), curve.partial[k][i], nullptr);
            }
            data.appendChild (point, nullptr);
        }
    }
    const auto old = apvts.state.getChildWithName ("IMPRINT");
    if (old.isValid()) apvts.state.removeChild (old, nullptr);
    if (curve.valid()) apvts.state.appendChild (data, nullptr);
    readImprint();
    auto setAmount = [this] (const char* id, bool active)
    {
        auto* amount = apvts.getParameter (id);
        amount->beginChangeGesture();
        amount->setValueNotifyingHost (active ? 1.0f : 0.0f);
        amount->endChangeGesture();
    };
    setAmount (mi::id::trace, curve.valid());
    setAmount (mi::id::tone, curve.valid() && curve.hasTone);
}

float MiauProcessor::imprintDuration() const
{
    const juce::SpinLock::ScopedLockType sl (slotLock);
    return imprint.duration;
}

void MiauProcessor::readImprint()
{
    const auto data = apvts.state.getChildWithName ("IMPRINT");
    miau::Imprint tmp;
    if (data.getNumChildren() == miau::Imprint::count)
    {
        const float duration = (float) (double) data.getProperty ("duration");
        if (duration >= .07f && duration <= 8.01f) tmp.duration = duration;
        tmp.hasTone = tmp.valid() && (int) data.getProperty ("toneVersion", 0) == 1;
        for (int i = 0; i < miau::Imprint::count; ++i)
        {
            const auto point = data.getChild (i);
            const float pitch = (float) (double) point.getProperty ("pitch");
            const float energy = (float) (double) point.getProperty ("energy");
            if (! (pitch >= -12 && pitch <= 12 && energy >= 0 && energy <= 1.001f))
            {
                tmp = {};
                break;
            }
            tmp.pitch[(size_t) i] = pitch;
            tmp.energy[(size_t) i] = energy;
            // Vanha projekti tai vajaa sointidata säilyttää toimivan kaaren.
            if (tmp.hasTone)
            {
                const auto readLevel = [&] (const juce::Identifier& key)
                {
                    const float x = (float) (double) point.getProperty (key, -1.0);
                    if (x >= 0 && x <= 1.001f) return x;
                    tmp.hasTone = false;
                    return 0.0f;
                };
                tmp.air[(size_t) i] = readLevel ("air");
                for (size_t k = 0; k < tmp.partial.size(); ++k)
                    tmp.partial[k][(size_t) i] = readLevel (juce::Identifier ("h" + juce::String ((int) k + 1)));
            }
        }
    }
    const juce::SpinLock::ScopedLockType sl (slotLock);
    imprint = tmp;
    dirty = true;
}

void MiauProcessor::syncCache()
{
    if (! dirty) return;
    audioImprint = imprint;
    audioText.capture (written.get(), 0);
    audioAnswer.capture (written.answer ? written.get (true) : nullptr, 0);
    for (int k = 0; k < numSlots; ++k)
    {
        slotAudio[k] = slotParams[k];
        slotAudio[k].written = slotAudioText[k].capture (slotText[k].get(), slotParams[k].type);
        slotAudio[k].answer = slotAnswer[k].capture (slotText[k].answer ? slotText[k].get (true) : nullptr, slotParams[k].type);
    }
    dirty = false;
}

miau::EngineParams MiauProcessor::preview (miau::Phrase (&phrases)[3], bool second) const
{
    auto e = readParams();
    const juce::SpinLock::ScopedLockType sl (slotLock);
    e.imprint = imprint;
    if (p (mi::id::morphOn) < 0.5f)
    {
        e.written = phrases[0].capture (written.get (second), e.type);
        return e;
    }
    auto m = miau::morphParams (slotParams, (int) p (mi::id::morphCount) + 2, p (mi::id::morph));
    for (int k = 0; k < numSlots; ++k)
        m.mWritten[k] = phrases[k].capture (slotText[k].get (second), slotParams[k].type);
    m.trace = e.trace;
    m.tone = e.tone;
    m.imprint = imprint;
    return m;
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
    {
        const juce::SpinLock::ScopedLockType sl (slotLock);
        syncCache();
    }
    prepared = true;
}

miau::EngineParams MiauProcessor::readParams() const
{
    auto e = paramsFrom ([this] (const char* pid) { return p (pid); });
    e.trace = p (mi::id::trace);
    e.tone = p (mi::id::tone);
    return e;
}

miau::EngineParams MiauProcessor::paramsFrom (const std::function<float (const char*)>& p)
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

    auto cat = [&p] (const char* name)
    {
        return miau::cats[(size_t) std::clamp ((int) std::lround (p (name)), 0, (int) std::size (miau::cats) - 1)];
    };
    e.cat = cat (id::cat);
    e.partner = cat (id::partner);
    e.conversation = std::clamp ((int) std::lround (p (id::conversation)), 0, 2);
    e.mood = p (id::mood);
    e.purity = p (id::purity);
    e.strain = p (id::strain);
    e.fur = p (id::fur);
    e.chatter = p (id::chatter);
    e.freeze = p (id::freeze);
    e.vowel = p (id::vowel);
    e.replyTime = p (id::replyTime);
    e.width = p (id::width);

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
    e.gateRise = p (id::gateRise);
    return e;
}

void MiauProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    auto ep = readParams();
    {
        const juce::SpinLock::ScopedTryLockType sl (slotLock);
        if (sl.isLocked()) syncCache();
    }
    ep.written = audioText.get();
    ep.answer = audioAnswer.get();
    if (p (mi::id::morphOn) > 0.5f)
    {
        const int count = (int) std::lround (p (mi::id::morphCount)) + 2;
        auto m = miau::morphParams (slotAudio, count, p (mi::id::morph));
        m.volumeDb = ep.volumeDb; // voimakkuus pysyy aina säätimessä
        m.trace = ep.trace;
        m.tone = ep.tone;
        ep = m;
    }
    ep.imprint = audioImprint;
    engine.setParams (ep);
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
            if (! tree.getChildWithProperty ("id", mi::id::strain).isValid())
                apvts.getParameter (mi::id::strain)->setValueNotifyingHost (0.f);
            if (! tree.getChildWithProperty ("id", mi::id::purity).isValid())
                apvts.getParameter (mi::id::purity)->setValueNotifyingHost (0.f);
            apvts.replaceState (tree);
            readImprint();
            ensureSlots(); // vanha projekti ilman lokeroita saa oletukset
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
