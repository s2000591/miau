#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace mi
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

namespace id
{
    // ÄÄNTELY
    inline constexpr auto type = "type", transpose = "transpose", size = "size", variation = "variation",
                          contour = "contour", formTrack = "formTrack", tension = "tension", breath = "breath",
                          vibrato = "vibrato", screech = "screech";
    // AIKA
    inline constexpr auto stretch = "stretch", holdMode = "holdMode", holdPos = "holdPos", holdLen = "holdLen",
                          melt = "melt", scrubRate = "scrubRate", scrubDepth = "scrubDepth";
    // OUTOUS
    inline constexpr auto weird = "weird", weirdTime = "weirdTime", chaos = "chaos", rough = "rough",
                          biphon = "biphon", formShift = "formShift", quant = "quant", scale = "scale",
                          comb = "comb", combTune = "combTune";
    // TRANCEGATE
    inline constexpr auto gateOn = "gateOn", gateMode = "gateMode", gateRate = "gateRate", gateLen = "gateLen",
                          gateSmooth = "gateSmooth", gateDepth = "gateDepth", gateSwing = "gateSwing",
                          gateSteps = "gateSteps", gateRise = "gateRise";
    inline const char* const step[16] = { "gs0", "gs1", "gs2", "gs3", "gs4", "gs5", "gs6", "gs7",
                                          "gs8", "gs9", "gs10", "gs11", "gs12", "gs13", "gs14", "gs15" };
    // ULOS
    inline constexpr auto room = "room", volume = "volume", mono = "mono", glide = "glide";
    inline constexpr auto trace = "trace", tone = "tone", strain = "strain", purity = "purity", cat = "cat", mood = "mood", fur = "fur", chatter = "chatter",
                          freeze = "freeze", vowel = "vowel", conversation = "conversation",
                          partner = "partner", replyTime = "replyTime", width = "width";
    // MORPH (eivät tallennu lokeroihin)
    inline constexpr auto morphOn = "morphOn", morph = "morph", morphCount = "morphCount";
}

inline juce::StringArray typeNames()
{
    juce::StringArray n;
    for (auto& t : miau::types()) n.add (u8 (t.name));
    return n;
}
inline juce::StringArray holdNames() { return { "Kerta", u8 ("Pysäytä"), "Edestakaisin", "Luuppi" }; }
inline juce::StringArray gateModeNames() { return { "Voimakkuus", "Suu", "Pilko", "Toisto" }; }
inline juce::StringArray gateRateNames() { return { "1/8", "1/16", "1/32", "1/8T", "1/16T" }; }
inline float gateRateQuarters (int i)
{
    static const float q[] = { 0.5f, 0.25f, 0.125f, 1.0f / 3.0f, 1.0f / 6.0f };
    return q[juce::jlimit (0, 4, i)];
}
inline juce::StringArray scaleNameArray()
{
    juce::StringArray n;
    for (int i = 0; i < miau::numScales; ++i) n.add (u8 (miau::scaleNames()[i]));
    return n;
}

// Oletuskuvio: klassinen trancegate (uudet presetit voivat muuttaa)
inline constexpr bool defaultSteps[16] = { 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 1 };

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto fl = [&v] (const char* pid, const char* name, float lo, float hi, float def, float centre = -1.0f,
                    const char* unit = "")
    {
        NormalisableRange<float> r (lo, hi);
        if (centre > lo && centre < hi) r.setSkewForCentre (centre);
        const int dec = (hi - lo) >= 10.0f ? 1 : 2;
        const String u (unit);
        auto toText = [dec, u] (float x, int) { return String (x, dec) + (u.isEmpty() ? String() : " " + u); };
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, u8 (name), r, def,
                                                            AudioParameterFloatAttributes().withLabel (unit)
                                                                .withStringFromValueFunction (toText)));
    };
    auto ch = [&v] (const char* pid, const char* name, const StringArray& items, int def)
    { v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { pid, 1 }, u8 (name), items, def)); };
    auto bo = [&v] (const char* pid, const char* name, bool def)
    { v.push_back (std::make_unique<AudioParameterBool> (ParameterID { pid, 1 }, u8 (name), def)); };
    auto in = [&v] (const char* pid, const char* name, int lo, int hi, int def)
    { v.push_back (std::make_unique<AudioParameterInt> (ParameterID { pid, 1 }, u8 (name), lo, hi, def)); };

    ch (id::type, "Ääntely", typeNames(), 0);
    in (id::transpose, "Transponointi", -36, 36, 12);
    fl (id::size, "Koko", 0.5f, 2.0f, 1.0f, 1.0f);
    fl (id::variation, "Vaihtelu", 0, 1, 0.5f);
    fl (id::contour, "Kaari", 0, 2, 1);
    fl (id::formTrack, "Formanttiseuranta", 0, 1, 0.3f);
    fl (id::tension, "Jännitys", 0, 1, 0.5f);
    fl (id::breath, "Henkäys", 0, 1, 0.5f);
    fl (id::vibrato, "Vibrato", 0, 1, 0);
    fl (id::screech, "Rääkäisy", 0, 1, 0.5f);

    fl (id::stretch, "Venytys", 0.1f, 16.0f, 1.0f, 1.0f, "x");
    ch (id::holdMode, "Pito", holdNames(), 2);
    fl (id::holdPos, "Pitokohta", -1, 1, 0);
    fl (id::holdLen, "Pitoalue", 0, 3, 1, 1.0f);
    fl (id::melt, "Venyminen", 0, 1, 0);
    fl (id::scrubRate, "Selausnopeus", 0, 1, 0.3f);
    fl (id::scrubDepth, "Selaus", 0, 1, 0);

    fl (id::weird, "Outous", 0, 1, 0);
    fl (id::weirdTime, "Muutosaika", 0, 20, 0, 3.0f, "s");
    fl (id::chaos, "Kaaos", 0, 1, 0);
    fl (id::rough, "Karheus", 0, 1, 0);
    fl (id::biphon, "Kaksoisääni", 0, 1, 0);
    fl (id::formShift, "Formanttisiirto", -24, 24, 0, -1.0f, "st");
    fl (id::quant, "Kvantisointi", 0, 1, 0);
    ch (id::scale, "Asteikko", scaleNameArray(), 0);
    fl (id::comb, "Kampa", -1, 1, 0);
    fl (id::combTune, "Kampavire", -24, 24, 0, -1.0f, "st");

    bo (id::gateOn, "Trancegate", false);
    ch (id::gateMode, "Gate-tila", gateModeNames(), 1);
    ch (id::gateRate, "Gate-tahti", gateRateNames(), 1);
    fl (id::gateLen, "Gate-pituus", 0.05f, 1, 0.6f);
    fl (id::gateSmooth, "Pehmeys", 0, 1, 0.3f);
    fl (id::gateDepth, "Gate-syvyys", 0, 1, 1);
    fl (id::gateSwing, "Swing", 0, 1, 0);
    in (id::gateSteps, "Askelia", 2, 16, 16);
    fl (id::gateRise, "Gate-nousu", 0, 16, 0, 2.0f, "s");
    for (int i = 0; i < 16; ++i)
        bo (id::step[i], (juce::String ("Askel ") + juce::String (i + 1)).toRawUTF8(), defaultSteps[i]);

    fl (id::room, "Huone", 0, 1, 0.15f);
    fl (id::volume, "Voimakkuus", -36, 6, -3, -1.0f, "dB");
    bo (id::mono, "Yksi kissa", false);
    fl (id::glide, "Liuku", 0, 1, 0.08f, 0.15f, "s");

    bo (id::morphOn, "Morph", false);
    fl (id::morph, "Morph-asento", 0, 1, 0);
    ch (id::morphCount, "Morph-lokerot", { u8 ("A–B"), u8 ("A–B–C") }, 1);
    // Lisätään aina loppuun, jotta vanhat parametri-indeksit eivät muutu.
    StringArray names;
    for (auto name : miau::catNames) names.add (u8 (name));
    ch (id::cat, "Kissa", names, 0);
    fl (id::mood, "Mieliala", -1, 1, 0);
    fl (id::fur, "Turkki", 0, 1, 0);
    fl (id::chatter, "Säksätys", 0, 1, 0);
    fl (id::freeze, "Vokaalilukko", 0, 1, 0);
    fl (id::vowel, "Vokaalikohta", 0, 1, .5f);
    ch (id::conversation, "Keskustelu", { "Yksin", "Vuorotellen", "Vastaus" }, 0);
    ch (id::partner, "Kaveri", names, 2);
    fl (id::replyTime, "Vastausviive", 0, 1.5f, .45f, .45f, "s");
    fl (id::width, "Kissojen etäisyys", 0, 1, .6f);
    fl (id::trace, "Oma kaari", 0, 1, 0);
    fl (id::tone, "Oma sointi", 0, 1, 0);
    fl (id::strain, "Paine", 0, 1, 0);
    fl (id::purity, "Puhtaus", 0, 1, 0);
    return { v.begin(), v.end() };
}

// Tehdaspresetit: nimi + muutokset oletuksiin (parametri, selväkielinen arvo).
// Valintaparametrit ottavat indeksin. type: 0 Miau (oikeat kissat), 1 Mouru, 2 Trilli,
// 3 Kehräys, 4 Sähinä, 5 Murina, 6 Ruokamiau, 7 Harjausmiau, 8 Yksinäinen miau, 9 Piirretty miau. holdMode: 0 Kerta, 1 Pysäytä,
// 2 Edestakaisin, 3 Luuppi. gateMode: 0 Voimakkuus, 1 Suu, 2 Pilko, 3 Toisto.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
    const char* text = ""; // kirjoitettu maukaisu (tyhjä = pois)
};

inline bool isMorphParam (const juce::String& pid)
{
    return pid == id::morphOn || pid == id::morph || pid == id::morphCount || pid == id::trace || pid == id::tone;
}

// Morph-lokeroiden oletukset uudessa instanssissa (tehdaspresettien nimet)
inline const char* const defaultSlotPresets[3] = { "Kissa", "Trancekissa", "Avaruuskissa" };

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> presets {
        { "Kissa", { { "holdMode", 0 }, { "variation", 0.6f } } },
        { "Ruokaa!", { { "type", 6 }, { "holdMode", 0 }, { "variation", 0.6f } } },
        { "Harjattava kissa", { { "type", 7 }, { "holdMode", 0 }, { "variation", 0.6f }, { "room", 0.1f } } },
        { "Yksinäinen kissa", { { "type", 8 }, { "holdMode", 0 }, { "variation", 0.6f }, { "room", 0.35f } } },
        { "Venyvä kissa", { { "holdLen", 1.5f }, { "stretch", 1.3f } } },
        { "Kissa muuttuu oudoksi", { { "holdLen", 1.5f }, { "weird", 1.0f }, { "weirdTime", 5.0f }, { "melt", 0.6f },
                                     { "variation", 0.3f }, { "room", 0.2f } } },
        { "Trancekissa", { { "stretch", 2.0f }, { "holdLen", 2.0f }, { "gateOn", 1 }, { "gateMode", 1 },
                           { "gateLen", 0.55f }, { "gateSmooth", 0.25f }, { "weird", 0.35f }, { "weirdTime", 6.0f },
                           { "quant", 0.6f }, { "scale", 4 } } },
        { "Miau-tavut", { { "stretch", 0.28f }, { "variation", 0.8f }, { "gateOn", 1 }, { "gateMode", 3 },
                          { "gateLen", 0.9f }, { "gateSmooth", 0.15f },
                          { "gs0", 1 }, { "gs1", 0 }, { "gs2", 1 }, { "gs3", 1 }, { "gs4", 0 }, { "gs5", 1 }, { "gs6", 1 }, { "gs7", 0 },
                          { "gs8", 1 }, { "gs9", 0 }, { "gs10", 1 }, { "gs11", 1 }, { "gs12", 0 }, { "gs13", 1 }, { "gs14", 1 }, { "gs15", 1 } } },
        { "Pilkottu mouru", { { "type", 1 }, { "transpose", 8 }, { "stretch", 3.0f }, { "holdMode", 0 }, { "gateOn", 1 },
                              { "gateMode", 2 }, { "gateLen", 0.7f }, { "rough", 0.2f }, { "room", 0.25f } } },
        { "Kiima-ulvonta", { { "type", 1 }, { "transpose", 8 }, { "holdMode", 3 }, { "holdLen", 1.3f }, { "rough", 0.3f },
                             { "chaos", 0.25f }, { "vibrato", 0.3f }, { "mono", 1 }, { "glide", 0.25f }, { "room", 0.3f } } },
        { "Kissakuoro", { { "variation", 1.0f }, { "holdLen", 1.6f }, { "stretch", 1.6f }, { "room", 0.45f },
                          { "vibrato", 0.15f } } },
        { "Kissanpentu", { { "size", 0.62f }, { "transpose", 19 }, { "stretch", 0.7f }, { "holdMode", 0 },
                           { "tension", 0.65f }, { "breath", 0.65f } } },
        { "Trilli", { { "type", 2 }, { "holdMode", 0 }, { "variation", 0.7f } } },
        { "Kehräys", { { "type", 3 }, { "transpose", 0 }, { "holdMode", 3 }, { "room", 0.08f } } },
        { "Kehräysbasso", { { "type", 3 }, { "transpose", 36 }, { "holdMode", 3 }, { "formTrack", 0.0f },
                            { "breath", 0.3f }, { "room", 0.05f }, { "mono", 1 }, { "glide", 0.03f } } },
        { "Sähinä", { { "type", 4 }, { "holdMode", 0 }, { "room", 0.1f } } },
        { "Sähisevä virveli", { { "type", 4 }, { "holdMode", 0 }, { "stretch", 0.18f }, { "room", 0.15f } } },
        { "Murina", { { "type", 5 }, { "transpose", 0 }, { "holdMode", 2 } } },
        { "Leijona", { { "type", 1 }, { "transpose", -10 }, { "size", 1.9f }, { "rough", 0.45f }, { "chaos", 0.2f },
                       { "holdMode", 0 }, { "stretch", 1.4f }, { "room", 0.3f } } },
        { "Robottikissa", { { "quant", 1.0f }, { "scale", 0 }, { "comb", 0.7f }, { "tension", 0.9f },
                            { "variation", 0.0f }, { "holdLen", 1.5f } } },
        { "Putkikissa", { { "comb", 0.85f }, { "combTune", -12.0f }, { "formShift", -5.0f }, { "holdLen", 1.5f },
                          { "stretch", 1.8f }, { "room", 0.3f } } },
        { "Piirroskissa", { { "type", 9 }, { "holdMode", 0 }, { "variation", 0.6f } } },
        { "Kirjoitettu: nnjjiaau", { { "holdMode", 0 }, { "variation", 0.4f } }, "nnjjiaau" },
        { "Kirjoitettu: mrrrau", { { "holdMode", 0 }, { "variation", 0.4f }, { "type", 2 } }, "mrrrAAu" },
        { "Kirjoitettu: nau nau (gate)", { { "stretch", 1.0f }, { "gateOn", 1 }, { "gateMode", 3 }, { "gateLen", 0.9f } }, "nau" },
        { "Kirjoitettu: njiiaaauu", { { "holdMode", 2 }, { "holdLen", 1.5f }, { "stretch", 1.4f } }, "njiiAAAauu" },
        { "Avaruuskissa", { { "type", 1 }, { "transpose", 8 }, { "weird", 0.8f }, { "weirdTime", 2.0f },
                            { "biphon", 0.5f }, { "scrubDepth", 0.4f }, { "scrubRate", 0.15f }, { "holdMode", 2 },
                            { "holdLen", 2.0f }, { "room", 0.5f } } },
        { "Paju kysyy", { { "cat", 1 }, { "mood", .27f }, { "holdMode", 0 }, { "fur", .83f }, { "variation", .23f } } },
        { "Rontti vastaa", { { "cat", 2 }, { "mood", .31f }, { "holdMode", 0 }, { "fur", .76f }, { "type", 6 } }, "mrrrAAu" },
        { "Paju ja Rontti", { { "cat", 1 }, { "partner", 2 }, { "conversation", 2 }, { "replyTime", .61f },
                               { "mood", .32f }, { "width", .81f }, { "holdMode", 0 }, { "variation", .16f }, { "fur", .8f } }, "njiiAAuu? | mrrRAU!" },
        { "Kumpi söi tonnikalan?", { { "cat", 4 }, { "partner", 5 }, { "conversation", 1 }, { "mood", .61f },
                                     { "width", .9f }, { "holdMode", 0 }, { "fur", .88f }, { "variation", .1f } } },
        { "Sumu ikkunalla", { { "cat", 3 }, { "mood", -.6f }, { "fur", .78f }, { "room", .32f }, { "holdMode", 0 } }, "hniiaau" },
        { "Lintu!", { { "cat", 4 }, { "chatter", 1 }, { "mood", .7f }, { "stretch", 2.4f }, { "holdLen", 1.5f },
                      { "breath", .81f }, { "variation", .2f } }, "nrrrriih" },
        { "Siru sanoo ö", { { "cat", 6 }, { "freeze", 1 }, { "vowel", .55f }, { "vibrato", .26f }, { "stretch", 1.8f },
                            { "holdMode", 3 }, { "comb", -.43f } }, "miiaöööuu" },
        { "Pakkasyön portinvartija", { { "type", 1 }, { "cat", 5 }, { "transpose", -4 }, { "weird", .66f },
                                        { "weirdTime", 2 }, { "freeze", .86f }, { "vowel", .34f }, { "melt", .41f }, { "room", .43f } } },
        { "Riita kuussa", { { "cat", 6 }, { "partner", 4 }, { "conversation", 2 }, { "replyTime", .26f }, { "width", 1 },
                             { "weird", .64f }, { "chatter", .84f }, { "holdMode", 0 }, { "room", .42f }, { "comb", -.52f } }, "rriiÄÄou! | nJiii?" },
        { "Radio Mörkö", { { "cat", 5 }, { "mood", .54f }, { "type", 5 }, { "formShift", 8 }, { "comb", .86f },
                           { "combTune", -16 }, { "chaos", .45f }, { "width", .82f }, { "chatter", .83f }, { "room", .33f } } },
        { "Pehmeä mouru", { { "type", 1 }, { "purity", 1 }, { "strain", .55f }, { "holdMode", 0 },
                             { "variation", 0 }, { "room", .07f }, { "screech", .07f }, { "fur", .73f },
                             { "breath", .34f }, { "formTrack", 0 }, { "stretch", 1.02f }, { "size", 1.24f },
                             { "tension", .33f }, { "vibrato", .15f }, { "transpose", 0 } } },
    };
    return presets;
}
} // namespace mi
