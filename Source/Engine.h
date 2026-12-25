#pragma once
// Miau – kissaäänisyntikan DSP-moottori. Ei JUCE-riippuvuuksia, joten sama
// koodi toimii pluginissa ja komentorivin demorenderöijässä (tools/render.cpp).
//
// Rakenne yhden äänen sisällä:
//   liikerata (avainkehykset: sävel, formantit, voimakkuus, suu, henkäys, karheus)
//        └─ toistopää (nopeus = Venytys, pito = Pito-tila, scrubbaus, trancegate)
//   äänihuulilähde (Rosenberg-pulssin derivaatta + polyBLEP, jitter, alisävel,
//                   kaaos, kaksoisääni) + pulssitahdistettu henkäyskohina
//        └─ 4 formanttia kaskadina (TPT-SVF) → suu (m-sulku) → kampa → ulos
// Lopuksi kaikki äänet → pieni huone (FDN) → voimakkuus. Turvaketju on erikseen.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include <memory>
#include "Imprint.h"

#ifndef FORMANT_G1
#define FORMANT_G1 1.0f
#define FORMANT_G2 1.0f
#define FORMANT_G3 0.8f
#define FORMANT_DIRECT 0.2f
#endif
#ifndef AGC_TARGET
#define AGC_TARGET 0.04f
#endif
#ifndef HOARSE_DRIFT
#define HOARSE_DRIFT 0.12f
#endif
#ifndef JITTER
#define JITTER 0.012f
#endif
#ifndef SHIMMER
#define SHIMMER 0.10f
#endif
#ifndef NOISE_GAIN
#define NOISE_GAIN 1.0f
#endif
#ifndef HI_SRC
#define HI_SRC 0.12f
#endif
#ifndef SRC_LP_HZ
#define SRC_LP_HZ 4500.0f
#endif
#ifndef SRC_LP_MIX
#define SRC_LP_MIX 0.9f
#endif
#ifndef FORMANT_REAL
#define FORMANT_REAL 1.1f
#endif
#ifndef REAL_BW
#define REAL_BW 2.4f
#endif
#ifndef HI_NOISE
#define HI_NOISE 0.1f
#endif
#ifndef ONSET_NASAL_END
#define ONSET_NASAL_END 0.11f
#endif
#ifndef ONSET_J_END
#define ONSET_J_END 0.30f
#endif
#ifndef ONSET_SEC
#define ONSET_SEC 0.015f
#endif
#ifndef F0HP_RATIO
#define F0HP_RATIO 1.3f
#endif
namespace miau
{
constexpr float pi = 3.14159265358979f;

inline float clampf (float x, float a, float b) { return std::min (b, std::max (a, x)); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
inline float st2ratio (float st) { return std::exp2 (st * (1.0f / 12.0f)); }
inline float noteHz (float note) { return 440.0f * std::exp2 ((note - 69.0f) * (1.0f / 12.0f)); }

struct Rng
{
    uint32_t s = 0x9e3779b9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (next() >> 8) * (1.0f / 16777216.0f); } // 0..1
    float bip() { return uni() * 2.0f - 1.0f; }                  // -1..1
    float gauss() { return (uni() + uni() + uni() + uni() - 2.0f) * 1.7f; }
};

// ---------------------------------------------------------------------------
// Liikeradat
// ---------------------------------------------------------------------------
struct Key { float t, v; };

// Monotoninen kuutiollinen Hermite-interpolointi (Fritsch–Carlson): sileä,
// ei ylilyöntejä avainkehysten välissä.
struct Track
{
    const Key* k = nullptr;
    int n = 0;
    float eval (float t) const
    {
        if (n <= 0) return 0.0f;
        if (n == 1 || t <= k[0].t) return k[0].v;
        if (t >= k[n - 1].t) return k[n - 1].v;
        int i = 0;
        if (n > 12) // pitkät (sekoitetut) liikeradat: binäärihaku
        {
            int lo = 0, hi = n - 2;
            while (lo < hi) { const int mid = (lo + hi + 1) / 2; if (t > k[mid].t) lo = mid; else hi = mid - 1; }
            i = lo;
        }
        else
            while (i < n - 2 && t > k[i + 1].t) ++i;
        auto slope = [this] (int j) { return (k[j + 1].v - k[j].v) / std::max (1e-6f, k[j + 1].t - k[j].t); };
        auto tangent = [&] (int j)
        {
            if (j == 0) return slope (0);
            if (j == n - 1) return slope (n - 2);
            const float a = slope (j - 1), b = slope (j);
            if (a * b <= 0.0f) return 0.0f;
            return 2.0f / (1.0f / a + 1.0f / b); // harmoninen keskiarvo pitää monotonisuuden
        };
        const float h = k[i + 1].t - k[i].t;
        const float u = (t - k[i].t) / std::max (1e-6f, h);
        const float u2 = u * u, u3 = u2 * u;
        return (2 * u3 - 3 * u2 + 1) * k[i].v + (u3 - 2 * u2 + u) * h * tangent (i)
             + (-2 * u3 + 3 * u2) * k[i + 1].v + (u3 - u2) * h * tangent (i + 1);
    }
};

template <size_t N> constexpr Track track (const Key (&a)[N]) { return { a, (int) N }; }
} // namespace miau

#include "RealMeows.h" // oikeista kissoista poimitut maukaisut (tools/build_real_meows.py)

namespace miau
{

enum class Kind { voiced, purr };

struct Vocalization
{
    const char* name;
    Kind kind;
    float dur;       // sekunteina, kun Venytys = 1
    float refNote;   // sävel, jolla formantit ovat "luonnolliset" (Formanttiseuranta)
    float noteTrackMin; // formanttien vähimmäisseuranta (sähinässä 1: sävel siirtää kohinaa)
    Track pitch, f1, f2, f3, amp, mouth, breath, rough, voiced;
    float holdPos, holdLen; // pitoalue (oletus; säätimet liikuttavat suhteessa tähän)
    float vibrato;          // luontainen vibrato (puolisävelaskelia)
    float flutterHz, flutterDepth; // trillin amplitudivärinä
    float air;                     // kohinan osuus, joka ohittaa kaskadin (sähinä)
    float gain;                    // tasoitus ääntelytyyppien välillä
    Track g1 {}, g2 {}, g3 {};     // formanttien voimakkuudet (oikeat maukaisut; tyhjä = vakio)
    Track flutter {};              // r-värinän määrä (kirjoitettu maukaisu)
    Track nasalN {};               // 0 = m, 1 = n suljetulla suulla (kirjoitettu maukaisu)
    bool written = false;          // kirjoitettu maukaisu: ei Rääkäisy-alkua (teksti määrää alun)
    float inflection = 0;         // ? tai ! tekstin lopussa, puolisävelaskelia
    float onsetMix = 1;           // kirjoitus sammuttaa automaattisen nj-alun asteittain morphissa
    float realMix = -1;            // morph: oikean kissan osuus (-1 = päätellään g1:stä)
};

// oikean kissan äänenväri (leveämmät formantit): 0 = piirretty, 1 = oikea, välissä = morph
inline float realOf (const Vocalization& v) { return v.realMix >= 0 ? v.realMix : (v.g1.n > 0 ? 1.0f : 0.0f); }

// Arvot ovat kissan mittakaavassa (lyhyempi ääntöväylä kuin ihmisellä).
// Käsin piirretty tunnetuista piirteistä; tools/extract_trajectory.py
// tuottaa samanmuotoiset taulukot oikeista äänitteistä.
namespace voc
{
    // --- MIAU: m-i-a-u, sävel nousee ja laskee loppua kohti --------------------
    inline const Key miPitch[] = { { 0, -4 }, { .12f, 0 }, { .38f, 3.5f }, { .6f, 2.5f }, { .85f, -2 }, { 1, -6 } };
    inline const Key miF1[] = { { 0, 420 }, { .1f, 520 }, { .3f, 1050 }, { .6f, 1100 }, { .85f, 700 }, { 1, 480 } };
    inline const Key miF2[] = { { 0, 2900 }, { .1f, 2750 }, { .3f, 1950 }, { .6f, 1750 }, { .85f, 1300 }, { 1, 1150 } };
    inline const Key miF3[] = { { 0, 4400 }, { .3f, 4100 }, { 1, 3800 } };
    inline const Key miAmp[] = { { 0, 0 }, { .06f, .55f }, { .2f, 1 }, { .6f, .95f }, { .85f, .6f }, { 1, 0 } };
    inline const Key miMouth[] = { { 0, 1 }, { .07f, .35f }, { .15f, 0 }, { .8f, .1f }, { 1, .6f } };
    inline const Key miBreath[] = { { 0, .3f }, { .15f, .1f }, { .8f, .12f }, { 1, .35f } };
    inline const Key miRough[] = { { 0, .12f }, { .5f, .05f }, { 1, .25f } };
    inline const Key one[] = { { 0, 1 } };
    inline const Key zero[] = { { 0, 0 } };

    // --- MOURU: pitkä, vaeltava wau-uaa-oo, karhea ja huojuva -----------------
    inline const Key moPitch[] = { { 0, -7 }, { .1f, 0 }, { .25f, 5 }, { .4f, 2 }, { .55f, 7 }, { .7f, 3 }, { .85f, -2 }, { 1, -9 } };
    inline const Key moF1[] = { { 0, 500 }, { .15f, 900 }, { .3f, 650 }, { .45f, 1000 }, { .6f, 700 }, { .75f, 950 }, { .9f, 600 }, { 1, 450 } };
    inline const Key moF2[] = { { 0, 1300 }, { .15f, 1700 }, { .3f, 1200 }, { .45f, 1800 }, { .6f, 1250 }, { .75f, 1600 }, { .9f, 1100 }, { 1, 1000 } };
    inline const Key moF3[] = { { 0, 3900 }, { .5f, 4100 }, { 1, 3700 } };
    inline const Key moAmp[] = { { 0, 0 }, { .08f, .7f }, { .3f, 1 }, { .5f, .85f }, { .7f, 1 }, { .9f, .6f }, { 1, 0 } };
    inline const Key moMouth[] = { { 0, .8f }, { .1f, .1f }, { .9f, .2f }, { 1, .7f } };
    inline const Key moBreath[] = { { 0, .2f }, { .5f, .15f }, { 1, .25f } };
    inline const Key moRough[] = { { 0, .2f }, { .3f, .5f }, { .5f, .35f }, { .7f, .6f }, { 1, .3f } };

    // --- TRILLI: lyhyt "mrrp", suu lähes kiinni, nouseva, amplitudi värisee ---
    inline const Key trPitch[] = { { 0, -4 }, { .5f, 0 }, { 1, 3 } };
    inline const Key trF1[] = { { 0, 420 }, { 1, 620 } };
    inline const Key trF2[] = { { 0, 1500 }, { 1, 2100 } };
    inline const Key trF3[] = { { 0, 3800 }, { 1, 4200 } };
    inline const Key trAmp[] = { { 0, 0 }, { .1f, .8f }, { .6f, 1 }, { .85f, .7f }, { 1, 0 } };
    inline const Key trMouth[] = { { 0, 1 }, { .3f, .6f }, { .7f, .4f }, { 1, .8f } };
    inline const Key trBreath[] = { { 0, .15f } };
    inline const Key trRough[] = { { 0, .1f } };

    // --- KEHRÄYS: ~25 Hz pulssit, uloshengitys + lyhyt tauko + sisäänhengitys --
    inline const Key puPitch[] = { { 0, 0 }, { .55f, 0 }, { .6f, 1.5f }, { 1, 1.5f } }; // sisään hieman tiheämpi
    inline const Key puF1[] = { { 0, 300 } };
    inline const Key puF2[] = { { 0, 900 } };
    inline const Key puF3[] = { { 0, 2900 } };
    inline const Key puAmp[] = { { 0, 0 }, { .05f, 1 }, { .5f, .9f }, { .55f, 0 }, { .6f, 0 }, { .65f, .6f }, { .92f, .55f }, { .97f, 0 }, { 1, 0 } };
    inline const Key puMouth[] = { { 0, .9f } };
    inline const Key puBreath[] = { { 0, .35f }, { .55f, .35f }, { .6f, .55f }, { 1, .55f } };
    inline const Key puRough[] = { { 0, .15f } };

    // --- SÄHINÄ: pelkkää kohinaa, alussa sylkäisy --------------------------------
    inline const Key hiF1[] = { { 0, 1300 }, { 1, 1050 } };
    inline const Key hiF2[] = { { 0, 2600 }, { 1, 2300 } };
    inline const Key hiF3[] = { { 0, 5200 }, { 1, 4700 } };
    inline const Key hiAmp[] = { { 0, 0 }, { .02f, 1.3f }, { .06f, .55f }, { .12f, .9f }, { .7f, .75f }, { 1, 0 } };
    inline const Key hiMouth[] = { { 0, .3f }, { .1f, 0 }, { 1, .15f } };

    // --- MURINA: matala, hyvin karhea, suu puoliksi kiinni ----------------------
    inline const Key muPitch[] = { { 0, -1 }, { .3f, .5f }, { .6f, -.3f }, { 1, -1.5f } };
    inline const Key muF1[] = { { 0, 480 }, { .5f, 560 }, { 1, 450 } };
    inline const Key muF2[] = { { 0, 1100 }, { .5f, 1250 }, { 1, 1000 } };
    inline const Key muF3[] = { { 0, 3200 } };
    inline const Key muAmp[] = { { 0, 0 }, { .1f, .8f }, { .4f, 1 }, { .8f, .9f }, { 1, 0 } };
    inline const Key muMouth[] = { { 0, .35f }, { .5f, .25f }, { 1, .4f } };
    inline const Key muBreath[] = { { 0, .45f } };
    inline const Key muRough[] = { { 0, .85f } };
}

// Käsin piirretyt ääntelyt (indeksit 0–5 = Piirretty miau, Mouru, Trilli, Kehräys, Sähinä, Murina)
inline const std::array<Vocalization, 6>& drawnVocalizations()
{
    using namespace voc;
    static const std::array<Vocalization, 6> v { {
        { "Piirretty miau", Kind::voiced, 0.75f, 74, 0, track (miPitch), track (miF1), track (miF2), track (miF3), track (miAmp),
          track (miMouth), track (miBreath), track (miRough), track (one), 0.45f, 0.2f, 0.08f, 0, 0, 0.15f, 1.0f },
        { "Mouru", Kind::voiced, 2.6f, 70, 0, track (moPitch), track (moF1), track (moF2), track (moF3), track (moAmp),
          track (moMouth), track (moBreath), track (moRough), track (one), 0.5f, 0.4f, 0.5f, 0, 0, 0.15f, 1.0f },
        { "Trilli", Kind::voiced, 0.4f, 72, 0, track (trPitch), track (trF1), track (trF2), track (trF3), track (trAmp),
          track (trMouth), track (trBreath), track (trRough), track (one), 0.6f, 0.3f, 0.0f, 27.0f, 0.75f, 0.05f, 2.6f },
        { "Kehräys", Kind::purr, 2.2f, 57, 0, track (puPitch), track (puF1), track (puF2), track (puF3), track (puAmp),
          track (puMouth), track (puBreath), track (puRough), track (one), 0.5f, 1.0f, 0.0f, 0, 0, 0.0f, 1.8f },
        { "Sähinä", Kind::voiced, 1.2f, 72, 1, track (zero), track (hiF1), track (hiF2), track (hiF3), track (hiAmp),
          track (hiMouth), track (one), track (zero), track (zero), 0.4f, 0.4f, 0.0f, 0, 0, 0.75f, 1.4f },
        { "Murina", Kind::voiced, 2.0f, 50, 0, track (muPitch), track (muF1), track (muF2), track (muF3), track (muAmp),
          track (muMouth), track (muBreath), track (muRough), track (one), 0.5f, 0.5f, 0.05f, 0, 0, 0.2f, 1.5f },
    } };
    return v;
}

// Oikeat maukaisut liikeradoiksi: sama rakenne kuin käsin piirretyissä
inline const std::array<Vocalization, real::numVariants>& realVocalizations()
{
    static const std::array<Vocalization, real::numVariants> v = []
    {
        std::array<Vocalization, real::numVariants> a {};
        static const Key rough[] = { { 0, .15f }, { .5f, .06f }, { 1, .15f } };
        for (int i = 0; i < real::numVariants; ++i)
        {
            const auto& r = real::variants[i];
            a[(size_t) i] = { "Miau", Kind::voiced, r.dur, r.refNote, 0, r.pitch, r.f1, r.f2, r.f3, r.amp, r.mouth,
                              r.breath, track (rough), track (voc::one), r.holdPos, r.holdLen, 0.05f, 0, 0, 0.04f, 1.0f,
                              r.g1, r.g2, r.g3 };
        }
        return a;
    }();
    return v;
}

// Ääntelytyypit (Ääntely-valinta). Uudet lisätään aina loppuun, jotta
// tallennetut projektit säilyvät.
struct TypeDef { const char* name; bool real; int first, count; char context; };
inline const std::array<TypeDef, 10>& types()
{
    static const std::array<TypeDef, 10> t { {
        { "Miau", true, 0, 0, 0 },          // kaikki oikeat maukaisut
        { "Mouru", false, 1, 1, 0 },
        { "Trilli", false, 2, 1, 0 },
        { "Kehräys", false, 3, 1, 0 },
        { "Sähinä", false, 4, 1, 0 },
        { "Murina", false, 5, 1, 0 },
        { "Ruokamiau", true, 0, 0, 'F' },   // odottaa ruokaa
        { "Harjausmiau", true, 0, 0, 'B' }, // harjattavana
        { "Yksinäinen miau", true, 0, 0, 'I' }, // yksin vieraassa paikassa
        { "Piirretty miau", false, 0, 1, 0 },
    } };
    return t;
}
constexpr int numTypes = 10;

inline int variantCount (int type)
{
    const auto& td = types()[(size_t) std::clamp (type, 0, numTypes - 1)];
    if (! td.real) return td.count;
    int n = 0;
    for (int i = 0; i < real::numVariants; ++i) n += (td.context == 0 || real::variants[i].context == td.context) ? 1 : 0;
    return n;
}

// variant = 0 on aina tyypillisin (suurimman ryhmän medoidi)
inline const Vocalization& vocFor (int type, int variant)
{
    const auto& td = types()[(size_t) std::clamp (type, 0, numTypes - 1)];
    if (! td.real) return drawnVocalizations()[(size_t) td.first];
    const int n = std::max (1, variantCount (type));
    variant = ((variant % n) + n) % n;
    if (td.context == 0)
    {
        // kaikki tilanteet: järjestetään niin, että eri tilanteiden tyypillisimmät tulevat ensin
        static const int perCtx = real::numVariants / 3;
        const int idx = (variant % 3) * perCtx + variant / 3;
        return realVocalizations()[(size_t) std::clamp (idx, 0, real::numVariants - 1)];
    }
    for (int i = 0, k = 0; i < real::numVariants; ++i)
        if (real::variants[i].context == td.context && k++ == variant) return realVocalizations()[(size_t) i];
    return realVocalizations()[0];
}

// ---------------------------------------------------------------------------
// Parametrit
// ---------------------------------------------------------------------------
enum HoldMode { holdOnce = 0, holdFreeze, holdPingPong, holdLoop };
enum GateMode { gateAmp = 0, gateMouth, gateChop, gateRetrig };

// Kirjoitus voi vaihtua pitkänkin pidon aikana. Äänellä on omat avaimet,
// ei viitteitä editorin vektoreihin. Pitch sidotaan staattiseen ääntelyyn.
constexpr int maxLetters = 40;
struct Phrase
{
    static constexpr int capacity = maxLetters * 2 + 2;
    Key keys[10][capacity];
    Vocalization voc {};
    Phrase() = default;
    Phrase (const Phrase&) = delete;
    Phrase& operator= (const Phrase&) = delete;

    const Vocalization* capture (const Vocalization* src, int type)
    {
        if (! src) { voc = {}; return nullptr; }
        voc = *src;
        const auto& base = vocFor (type, 0);
        voc.pitch = base.pitch;
        voc.refNote = base.refNote;
        voc.vibrato = base.vibrato;
        voc.onsetMix = 0;
        Track* tracks[] = { &voc.f1, &voc.f2, &voc.f3, &voc.amp, &voc.mouth,
                            &voc.breath, &voc.rough, &voc.flutter, &voc.nasalN, &voc.voiced };
        for (int i = 0; i < 10; ++i)
        {
            auto& tr = *tracks[i];
            tr.n = std::clamp (tr.n, 0, capacity);
            if (tr.n) std::copy_n (tr.k, tr.n, keys[i]);
            tr.k = keys[i];
        }
        return &voc;
    }
    const Vocalization* get() const { return voc.written ? &voc : nullptr; }
};

// Pysyvä yksilö säilyy, vaikka nuottikohtainen vaihtelu suljetaan.
// Luvut ovat äänisuunnittelua, eivät tunnistettuja eläimiä.
struct Cat
{
    float size, duration, arc, pressure, rasp, air, trill, ending;
};
inline constexpr Cat cats[] = {
    { 1, 1, 1, 0, 0, 1, 1, 0 },                               // Oma
    { .83f, .78f, 1.28f, .09f, 0, .76f, 1.3f, 2.4f },          // Paju
    { 1.24f, 1.17f, .73f, .11f, .32f, 1.25f, .82f, -2.0f },  // Rontti
    { 1.06f, 1.42f, .61f, -.23f, 0, 2.15f, .7f, -.8f },      // Sumu
    { .71f, .55f, 1.5f, .25f, .08f, 1.42f, 1.6f, 3.8f },     // Kipinä
    { 1.52f, 1.64f, .84f, -.08f, .52f, .7f, .54f, -3.4f },   // Mörkö
    { .92f, .98f, 1.08f, -.04f, .16f, 1.12f, 2.1f, 1.0f }    // Siru
};
inline constexpr const char* catNames[] = { "Oma", "Paju", "Rontti", "Sumu", "Kipinä", "Mörkö", "Siru" };
static_assert (std::size (cats) == std::size (catNames));
enum Conversation { solo, alternate, reply };

struct EngineParams
{
    int type = 0;            // Ääntely
    float transpose = 0;     // st
    float size = 1;          // Koko: >1 isompi kissa (matalammat formantit)
    float variation = 0.5f;  // Vaihtelu
    float contour = 1;       // Kaari: sävelkaaren syvyys
    float formTrack = 0.3f;  // Formanttiseuranta
    float tension = 0.5f;    // Jännitys: äänihuulten puristus (kirkkaus)
    float breath = 0.5f;     // Henkäys (0.5 = luonnollinen)
    float vibrato = 0;       // lisävibrato
    float screech = 0.5f;    // Rääkäisy: maukaisun alun m-murina, j-kohina ja karheus
    const Vocalization* answer = nullptr;
    const Vocalization* written = nullptr; // kirjoitettu maukaisu (TextMeow.h), nullptr = pois

    Imprint imprint;
    float trace = 0, tone = 0, strain = 0, purity = 0;
    Cat cat = cats[0], partner = cats[2];
    float mood = 0, freeze = 0, vowel = 0.5f, fur = 0, chatter = 0;
    int conversation = solo;
    float replyTime = 0.45f, width = 0.6f;

    float stretch = 1;       // Venytys (kesto ×)
    int holdMode = holdFreeze;
    float holdPos = 0;       // -1..1 siirto oletuspitokohdasta
    float holdLen = 1;       // pitoalueen pituus × oletus
    float melt = 0;          // Venyminen: toistopää hidastuu outouden kasvaessa
    float scrubRate = 0.5f, scrubDepth = 0;

    float weird = 0;         // Outous
    float weirdTime = 0;     // Muutosaika (s), 0 = heti
    float chaos = 0;         // Kaaos
    float rough = 0;         // Karheus (alisävel)
    float biphon = 0;        // Kaksoisääni
    float formShift = 0;     // Formanttisiirto (st)
    float quant = 0;         // Kvantisointi
    int scale = 0;
    float comb = 0;          // Kampa: -1..1 takaisinkytkentä
    float combTune = 0;      // Kampavire (st suhteessa perustaajuuteen)

    bool gateOn = false;
    int gateMode = gateMouth;
    float gateStepQ = 0.25f; // askeleen pituus neljäsosina
    float gateLen = 0.6f, gateSmooth = 0.3f, gateDepth = 1, gateSwing = 0;
    int gateSteps = 16;
    bool steps[16] { true, false, true, true, true, false, true, false, true, false, true, true, true, false, true, true };

    float room = 0.15f;
    float volumeDb = -6;
    bool mono = false;
    float glide = 0.08f;     // s

    float gateRise = 0;      // Gate-nousu (s): gate tulee mukaan pehmeästi nuotin alusta
    // Morph: ääntelytyyppien liikeradat sekoitetaan (Morph.h täyttää)
    bool typeMorph = false;
    const Vocalization* mWritten[3] {}, *mAnswer[3] {};
    int mType[3] { 0, 0, 0 };
    float mW[3] { 1, 0, 0 };
};

// ---------------------------------------------------------------------------
// Morph: kahden tai kolmen liikeradan sekoitus samassa normalisoidussa ajassa.
// Formantit sekoitetaan logaritmisesti (Hz), muut lineaarisesti. Eri lajit
// (ääntely vs. kehräys) eivät sekoitu: hallitseva laji voittaa.
// ---------------------------------------------------------------------------
struct BlendVoc
{
    static constexpr int NB = 48, NT = 14;
    Key k[NT][NB];
    Vocalization voc {};
};

inline void buildBlend (BlendVoc& b, const Vocalization* const src[3], const float wIn[3])
{
    int dom = 0;
    for (int i = 1; i < 3; ++i) if (src[i] && wIn[i] > wIn[dom]) dom = i;
    const Vocalization& d = *src[dom];
    float w[3], sum = 0;
    for (int i = 0; i < 3; ++i) { w[i] = (src[i] && src[i]->kind == d.kind) ? std::max (0.0f, wIn[i]) : 0.0f; sum += w[i]; }
    for (float& x : w) x /= std::max (1e-6f, sum);

    Vocalization& o = b.voc;
    o = d;
    auto mixS = [&] (float Vocalization::* f) { float s = 0; for (int i = 0; i < 3; ++i) if (w[i] > 0) s += w[i] * (src[i]->*f); return s; };
    float logDur = 0;
    for (int i = 0; i < 3; ++i) if (w[i] > 0) logDur += w[i] * std::log (std::max (0.01f, src[i]->dur));
    o.dur = std::exp (logDur);
    o.refNote = mixS (&Vocalization::refNote);
    o.noteTrackMin = mixS (&Vocalization::noteTrackMin);
    o.holdPos = mixS (&Vocalization::holdPos);
    o.holdLen = mixS (&Vocalization::holdLen);
    o.vibrato = mixS (&Vocalization::vibrato);
    o.inflection = mixS (&Vocalization::inflection);
    o.onsetMix = mixS (&Vocalization::onsetMix);
    o.air = mixS (&Vocalization::air);
    o.gain = mixS (&Vocalization::gain);
    o.flutterDepth = mixS (&Vocalization::flutterDepth);
    o.flutterHz = 0;
    for (int i = 0; i < 3; ++i) if (w[i] > 0 && src[i]->flutterHz > 0 && (o.flutterHz <= 0 || i == dom)) o.flutterHz = src[i]->flutterHz;
    o.realMix = 0;
    for (int i = 0; i < 3; ++i) if (w[i] > 0) o.realMix += w[i] * realOf (*src[i]);

    using TP = Track Vocalization::*;
    static const TP tr[BlendVoc::NT] = { &Vocalization::pitch, &Vocalization::f1, &Vocalization::f2, &Vocalization::f3,
                                         &Vocalization::amp, &Vocalization::mouth, &Vocalization::breath, &Vocalization::rough,
                                         &Vocalization::voiced, &Vocalization::g1, &Vocalization::g2, &Vocalization::g3,
                                         &Vocalization::flutter, &Vocalization::nasalN };
    // tyhjä voimakkuuskäyrä = moottorin vakio (FORMANT_Gi), muut tyhjät = 0
    static const float gEmpty[3] = { FORMANT_G1 / FORMANT_REAL, FORMANT_G2 / FORMANT_REAL, FORMANT_G3 / FORMANT_REAL };
    for (int j = 0; j < BlendVoc::NT; ++j)
    {
        const bool logDomain = j >= 1 && j <= 3;
        for (int n = 0; n < BlendVoc::NB; ++n)
        {
            const float t = (float) n / (float) (BlendVoc::NB - 1);
            float acc = 0;
            for (int i = 0; i < 3; ++i)
            {
                if (w[i] <= 0) continue;
                const Track& T = src[i]->*tr[j];
                float x = T.n > 0 ? T.eval (t) : (j >= 9 && j <= 11 ? gEmpty[j - 9] : 0.0f);
                acc += w[i] * (logDomain ? std::log (std::max (20.0f, x)) : x);
            }
            b.k[j][n] = { t, logDomain ? std::exp (acc) : acc };
        }
        o.*tr[j] = Track { b.k[j], BlendVoc::NB };
    }
}

inline const char* const* scaleNames()
{
    static const char* const n[] = { "Kromaattinen", "Duuri", "Molli", "Pentatoninen", "Fryyginen", "Kvintit" };
    return n;
}
constexpr int numScales = 6;

inline float quantizeSt (float st, int scale)
{
    static const int sc[numScales][8] = { { 0, 1, 2, 3, 4, 5, 6, 7 }, { 0, 2, 4, 5, 7, 9, 11, -1 }, { 0, 2, 3, 5, 7, 8, 10, -1 },
                                          { 0, 2, 4, 7, 9, -1, -1, -1 }, { 0, 1, 3, 5, 7, 8, 10, -1 }, { 0, 7, -1, -1, -1, -1, -1, -1 } };
    if (scale == 0) return std::round (st);
    const float oct = std::floor (st / 12.0f);
    const float r = st - oct * 12.0f;
    float best = 0, bestD = 1e9f;
    for (int i = 0; i < 8 && sc[scale][i] >= 0; ++i)
        for (int o = 0; o <= 1; ++o)
        {
            const float c = (float) sc[scale][i] + 12.0f * o;
            if (std::abs (c - r) < bestD) { bestD = std::abs (c - r); best = c; }
        }
    return oct * 12.0f + best;
}

// ---------------------------------------------------------------------------
// Rakennuspalikat
// ---------------------------------------------------------------------------
// Rosenbergin glottispulssin derivaatta, sulkeutumisen hyppy polyBLEP:llä.
// Ulostulo viivästyy yhdellä näytteellä (BLEP tarvitsee edellisen näytteen).
struct Glottal
{
    float phase = 0, prev = 0, flow = 0;
    float oq = 0.6f, amp = 1, perMul = 1;
    bool newPeriod = false;

    float tick (float inc)
    {
        newPeriod = false;
        inc *= perMul;
        const float tp = oq * 0.62f, tc = oq; // avautuminen päättyy tp:ssä, sulkeutuminen tc:ssä
        const float tn = tc - tp;
        const float norm = 2.0f * tn / pi; // sulkeutumishypyn korkeus → 1
        const float oldPhase = phase;
        phase += inc;
        if (phase >= 1.0f) { phase -= 1.0f; newPeriod = true; }

        float y;
        if (phase < tp) { y = 0.5f * pi / tp * std::sin (pi * phase / tp) * norm; flow = 0.5f - 0.5f * std::cos (pi * phase / tp); }
        else if (phase < tc) { y = -(pi / (2 * tn)) * std::sin (pi * (phase - tp) / (2 * tn)) * norm; flow = std::cos (pi * (phase - tp) / (2 * tn)); }
        else { y = 0; flow = 0; }
        y *= amp;

        // ylitettiinkö sulkeutumishetki tällä näytteellä? (hyppy -amp → 0 = +amp)
        float tau = -1.0f;
        if (newPeriod) { if (oldPhase < tc) tau = (phase + 1.0f - tc) / inc; }
        else if (oldPhase < tc && phase >= tc) tau = (phase - tc) / inc;
        if (tau >= 0.0f && inc > 0.0f)
        {
            tau = clampf (tau, 0.0f, 1.0f);
            const float h = 0.5f * amp;
            prev += h * tau * tau;
            y += h * (2 * tau - tau * tau - 1);
        }
        const float out = prev;
        prev = y;
        return out;
    }
};

struct SVF // TPT-tilamuuttujasuodin (Zavalishin), alipäästö
{
    float ic1 = 0, ic2 = 0, a1 = 1, a2 = 0, a3 = 0;
    void set (float g, float kq) { a1 = 1.0f / (1.0f + g * (g + kq)); a2 = g * a1; a3 = g * a2; }
    float bpOut = 0;
    float k = 1.4142f;
    void setHp (float g, float kk) { k = kk; set (g, kk); }
    float hp (float v0) { const float l = lp (v0); return v0 - k * bpOut - l; }
    float lp (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        bpOut = v1;
        return v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

struct OnePole
{
    float z = 0;
    float lp (float x, float c) { z += c * (x - z); return z; }
};

// Pieni huone: 4 viiveen takaisinkytketty viiveverkko (Householder-matriisi)
class Room
{
public:
    void prepare (double sr)
    {
        static const int base[4] = { 1031, 1327, 1523, 1801 };
        for (int i = 0; i < 4; ++i)
        {
            len[i] = std::max (16, (int) std::lround (base[i] * sr / 48000.0 * 0.7));
            buf[i].assign ((size_t) len[i], 0.0f);
            pos[i] = 0;
            lp[i].z = 0;
            lp[i].z = 0;
        }
        damp = 1.0f - std::exp (-2.0f * pi * 4500.0f / (float) sr);
    }
    void process (const float* in, float* L, float* R, int n, float wet)
    {
        if (wet <= 0.0005f) return;
        for (int s = 0; s < n; ++s)
        {
            float d[4];
            for (int i = 0; i < 4; ++i) d[i] = buf[i][(size_t) pos[i]];
            const float sum = 0.5f * (d[0] + d[1] + d[2] + d[3]);
            for (int i = 0; i < 4; ++i)
            {
                const float fb = lp[i].lp (d[i] - sum, damp) * 0.78f;
                buf[i][(size_t) pos[i]] = in[s] * 0.35f + fb;
                if (++pos[i] >= len[i]) pos[i] = 0;
            }
            L[s] += wet * (d[0] - d[2] * 0.6f);
            R[s] += wet * (d[1] - d[3] * 0.6f);
        }
    }

private:
    std::vector<float> buf[4];
    int len[4] {}, pos[4] {};
    OnePole lp[4];
    float damp = 0.4f;
};

// Käyttöliittymälle: uusimman äänen tila (lukituksettomasti)
struct Telemetry
{
    std::atomic<float> playhead { -1.0f }, weird { 0.0f }, gate { 0.0f };
    std::atomic<float> jaw[2] { { 0.0f }, { 0.0f } };
    std::atomic<bool> second { false };
    std::atomic<int> type { 0 }, variant { 0 }, gateStep { -1 };
};

// ---------------------------------------------------------------------------
// Ääni
// ---------------------------------------------------------------------------
class Engine;

// Ohjausjakso jatkuu lohkorajan yli. MIDI-tapahtuma toisella äänellä
// tai isännän puskurikoko ei muuta satunnaisluvun kulutusta eikä äänen kestoa.
struct Frame
{
    float rise, hiGain, srcC, mouthC, mouthGain, inc1, biphon, inc2, combFb, combDelay,
          a0, a1, breathC, chaosT, roughT, voicedT, breathT, fur;
};

// Soivan kurkun osasävelet. Vaihe kulkee saman pulssin mukana kuin
// formanttimallissa. Kohina ja äänihuulten vaihtelu syntyvät soitettaessa.
struct ToneModel
{
    std::array<float, Imprint::harmonics> level {};
    float amount = 0, air = 0;

    void follow (const Imprint& curve, float phase, float mix, float f0, float sr, float dt)
    {
        const float c = 1 - std::exp (-dt / .004f);
        amount += c * (mix - amount);
        air += c * (Imprint::at (curve.air, phase) - air);
        for (size_t i = 0; i < level.size(); ++i)
        {
            const float edge = clampf ((.44f - f0 * (float) (i + 1) / sr) * 20, 0, 1);
            const float a = Imprint::at (curve.partial[i], phase);
            level[i] += c * (a - level[i]);
            // Ylärajan ylittävä osasävel vaimenee heti myös sävelhypyn jälkeen.
            level[i] = std::min (level[i], edge);
        }
    }

    float signal (float phase, float amp, float inc) const
    {
        const float c = std::cos (2 * pi * phase), s = std::sin (2 * pi * phase);
        float u = c, v = s, sum = 0;
        for (size_t i = 0; i < level.size(); ++i)
        {
            // Perustaajuuden säätövälin lisäksi huomioi jakson huojunta.
            const float edge = clampf ((.47f - inc * (float) (i + 1)) * 20, 0, 1);
            sum += edge * level[i] * v;
            const float tmp = u * c - v * s;
            v = u * s + v * c;
            u = tmp;
        }
        return sum * (.25f + .07f * amp);
    }
};

struct Voice
{
    // Paine kasvaa äänen mukana. Oma satunnaisjono jättää vanhan lähteen ennalleen.
    float pressure = 0, wobble = 0, purity = 0;
    Rng pressureRng;
    ToneModel tone;
    Imprint imprint;
    Frame frame {};
    bool second = false, answering = false;
    int wait = 0;
    float pan = 0;
    SVF coat[3];
    OnePole furSm;
    int framePos = 0;
    bool pendingTrig = false;
    bool active = false, held = false, releasing = false;
    int note = 60;
    float vel = 1;
    uint64_t age = 0;
    double tNote = 0;   // aika nuotin alusta (s), outouden kasvua varten
    float ph = 0;       // toistopää 0..1
    int dir = 1;        // edestakaisin-suunta
    float tail = 0;     // jälkisoiton laskuri lopussa (s)
    float pitchNote = 60, pitchNoteTarget = 60; // glide (mono)
    Glottal g1, g2;
    SVF f[4];
    OnePole mouthLp, fSm[4], ampSm, mouthSm, noiseLp;
    float chaosX = 0.4f;
    bool subFlip = false;
    float purrEnv = 0;
    std::vector<float> comb;
    int combPos = 0;
    Rng rng;
    // nuottikohtainen vaihtelu
    float vContour = 1, vDur = 1, vF[4] { 1, 1, 1, 1 }, vDetune = 0, vibPh = 0, vibRate = 5.5f;
    float wob[3] {}, wobRate[3] {};
    float prevAmp = 0;
    float lastGate = 1;
    int type = 0, variant = 0;
    const Vocalization* vc = nullptr;
    SVF hi[2];          // rinnakkaiset korkeat formantit (F4, F5)
    float fk[3] { 1, 1, 1 }; // formanttien 1/Q (kaistanpäästön normalisointi)
    SVF f0Hp;            // heikentää perustaajuutta (kissalla heikko, mitattu)
    float fg[3] { 1, 1, 0.8f }; // formanttien voimakkuudet tällä hetkellä
    float drift = 0;     // käheä huojunta (satunnaiskulku, puolisävelaskelia)
    OnePole srcLp, srcLp2; // äänilähteen yläpää: harmoniset hiipuvat 4 kHz:n yläpuolella (2 napaa)
    float agcEnv = 1e-3f, agcGain = 1;
    // morph: lokeroiden liikeradat (arvottu nuotin alussa) ja niiden sekoitus
    bool morphing = false;
    const Vocalization* src[3] { nullptr, nullptr, nullptr };
    int srcVar[3] { 0, 0, 0 };
    float blendW[3] { -1, -1, -1 };
    BlendVoc blend;
    // Varataan vain luotaessa, ei koskaan renderöidessä.
    std::unique_ptr<Phrase[]> phrases = std::make_unique<Phrase[]> (3);
};

class Engine
{
public:
    static constexpr int maxVoices = 8;
    static constexpr int ctl = 16; // ohjausnopeuden jakso (näytettä)

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& v : voices)
        {
            v.comb.assign (8192, 0.0f);
            v.combPos = 0;
            v.active = false;
        }
        room.prepare (sampleRate);
        mix.assign (4096, 0.0f);
        side.assign (4096, 0.0f);
        turn = false;
        // Loiva korostus 5 kHz:n ympärillä, neljännen asteen Butterworth ylärajalla.
        for (auto& v : voices)
        {
            const float top = std::tan (pi * std::min (7200.0f / sr, .43f));
            v.coat[0].set (std::tan (pi * std::min (5200.0f / sr, .36f)), .55f);
            v.coat[1].set (top, .765367f);
            v.coat[2].set (top, 1.847759f);
        }
        gateBuf.assign (4096, 1.0f);
        trigBuf.assign (4096, 0);
        gateSm = 1;
        freePpq = 0;
        lastStep = -1;
        ageCounter = 0;
        monoStack.clear();
        bend = modWheel = 0;
        tele.playhead.store (-1);
        for (auto& j : tele.jaw) j.store (0);
        monoStack.reserve (256);
        purrDecay = std::exp (-1.0f / (0.012f * sr));
        agcC = 1 - std::exp (-1.0f / (0.06f * sr));
        agcAtt = 1 - std::exp (-1.0f / (0.004f * sr));
        agcG = 1 - std::exp (-1.0f / (0.008f * sr));
    }

    void setParams (const EngineParams& np)
    {
        // Vaihtuva mono-asetus ei saa jättää polyääniä pysyvästi pitoon.
        if (np.mono != p.mono) allNotesOff (false);
        if (p.conversation != np.conversation) turn = false;
        p = np;
    }
    void setTransport (double bpm_, double ppq_, bool playing_)
    {
        bpm = bpm_ > 1 ? bpm_ : 120.0;
        if (playing_) { hostPpq = ppq_; usingHost = true; }
        else usingHost = false;
    }
    void setPitchBend (float st) { bend = st; }
    void setModWheel (float v) { modWheel = clampf (v, 0, 1); }

    void noteOn (int note, float velocity)
    {
        if (p.mono)
        {
            Voice& v = voices[0];
            const bool legato = v.active && v.held && ! v.releasing;
            if (monoStack.size() < 250) monoStack.push_back (note);
            if (legato) { v.note = note; v.pitchNoteTarget = (float) note; return; }
            for (int i = 1; i < maxVoices; ++i) voices[(size_t) i].active = false;
            start (v, note, velocity, false);
            return;
        }
        start (available(), note, velocity, false);
        if (p.conversation == reply) start (available(), note, velocity * .78f, true);
    }

    void noteOff (int note)
    {
        if (p.mono)
        {
            monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
            Voice& v = voices[0];
            if (! v.active) return;
            if (! monoStack.empty()) { v.note = monoStack.back(); v.pitchNoteTarget = (float) v.note; return; }
            v.held = false;
            v.releasing = true;
            return;
        }
        for (auto& v : voices)
            if (v.active && v.held && v.note == note) { v.held = false; v.releasing = true; }
    }

    void allNotesOff (bool hard)
    {
        monoStack.clear();
        for (auto& v : voices) { v.held = false; v.releasing = true; if (hard || v.wait > 0) v.active = false; }
    }

    void render (float* L, float* R, int n)
    {
        while (n > 0)
        {
            const int len = std::min (n, 4096);
            renderChunk (L, R, len);
            L += len; R += len; n -= len;
        }
    }

    Telemetry tele;
    const EngineParams& params() const { return p; }

private:
    Voice& available()
    {
        for (auto& v : voices) if (! v.active) return v;
        return *std::min_element (voices.begin(), voices.end(), [] (const Voice& a, const Voice& b)
                                 { return a.age < b.age; });
    }

    void start (Voice& v, int note, float velocity, bool answering)
    {
        v.active = true; v.held = ! answering; v.releasing = answering;
        v.imprint = p.imprint;
        v.tone = {};
        v.pressure = v.wobble = 0;
        v.purity = clampf (p.purity, 0, 1);
        v.second = answering || (p.conversation == alternate && turn);
        if (p.conversation == alternate) turn = ! turn;
        v.answering = answering;
        v.wait = answering ? (int) std::lround (sr * clampf (p.replyTime, 0, 1.5f)) : 0;
        const bool pair = p.conversation == alternate || (p.conversation == reply && ! p.mono);
        v.pan = pair ? (v.second ? 1.0f : -1.0f) : 0.0f;
        v.note = note; v.vel = clampf (velocity, 0.05f, 1.0f);
        v.age = ++ageCounter;
        v.framePos = 0; v.pendingTrig = false;
        v.tNote = 0; v.ph = 0; v.dir = 1; v.tail = 0;
        v.pitchNote = v.pitchNoteTarget = (float) note;
        v.rng.s = 0x1234567u + (p.variation > 0 ? (uint32_t) ageCounter : 1u) * 2654435761u;
        v.pressureRng.s = v.rng.s | 1u;
        roll (v);
        v.g1.phase = v.g2.phase = 0;
        {
            v.g1 = {}; v.g2 = {};
            v.drift = v.purrEnv = 0;
            v.subFlip = false; v.chaosX = 0.4f;
            v.srcLp.z = v.srcLp2.z = v.noiseLp.z = 0;
            v.f0Hp.reset();
            for (auto& filter : v.coat) filter.reset();
            v.combPos = 0;
            for (auto& f : v.f) f.reset();
            v.hi[0].reset(); v.hi[1].reset();
            v.agcEnv = AGC_TARGET; v.agcGain = 1;
            std::fill (v.comb.begin(), v.comb.end(), 0.0f);
            v.mouthLp.z = 0;
            v.g1.prev = v.g2.prev = 0;
        }
        v.furSm.z = p.fur;
        v.ampSm.z = 0;
        v.mouthSm.z = 1; // alkaa suu kiinni (m-)
        v.prevAmp = 0;
        v.lastGate = 1;
        // formanttien silotus alkaa suoraan liikeradan alusta
        const auto& vc = *v.vc;
        const Track* fts[3] = { &vc.f1, &vc.f2, &vc.f3 };
        for (int i = 0; i < 3; ++i) v.fSm[i].z = std::log (fts[i]->eval (0));
        v.fSm[3].z = std::log (5600.0f);
    }

    void roll (Voice& v)
    {
        const float var = p.variation;
        // oikeista maukaisuista arvotaan nuottikohtaisesti yksi (Vaihtelu 0 = aina tyypillisin)
        v.type = std::clamp (p.type, 0, numTypes - 1);
        const int nv = variantCount (v.type);
        v.variant = (nv > 1 && var > 0.05f) ? (int) (v.rng.uni() * (float) nv) % nv : 0;
        v.vc = &vocFor (v.type, v.variant);
        v.morphing = p.typeMorph;
        if (v.morphing)
        {
            for (int k = 0; k < 3; ++k)
            {
                const int ty = std::clamp (p.mType[k], 0, numTypes - 1);
                const int n = variantCount (ty);
                v.srcVar[k] = (n > 1 && var > 0.05f) ? (int) (v.rng.uni() * (float) n) % n : 0;
                const auto* text = v.second && p.mAnswer[k] ? p.mAnswer[k] : p.mWritten[k];
                v.src[k] = text ? v.phrases[(size_t) k].capture (text, ty) : &vocFor (ty, v.srcVar[k]);
            }
            v.blendW[0] = -1;
            updateBlend (v);
        }
        else if (v.second && p.answer) v.vc = v.phrases[0].capture (p.answer, v.type);
        else if (p.written) v.vc = v.phrases[0].capture (p.written, v.type);
        v.vContour = 1 + 0.35f * var * v.rng.bip();
        v.vDur = 1 + 0.25f * var * v.rng.bip();
        const float common = 0.08f * var * v.rng.bip();
        for (float& f : v.vF) f = 1 + common + 0.04f * var * v.rng.bip();
        v.vDetune = 0.25f * var * v.rng.bip();
        // suurella vaihtelulla myös oikean kissan oma sävelkorkeus vaikuttaa hieman
        if (types()[(size_t) v.type].real && var > 0.5f)
            v.vDetune += clampf ((v.vc->refNote - 74.0f) * (var - 0.5f), -4.0f, 4.0f);
        v.vibPh = v.rng.uni();
        v.vibRate = (v.type == 1 ? 3.0f : 5.0f) + v.rng.uni() * 1.5f; // mouru huojuu hitaammin
        for (int i = 0; i < 3; ++i) { v.wob[i] = v.rng.uni(); wobRateInit (v, i); }
    }
    // morph-painot muuttuivat: sekoitetaan liikeradat uudelleen (vain kun tarpeen)
    void updateBlend (Voice& v)
    {
        bool same = true;
        for (int k = 0; k < 3; ++k) same &= std::abs (p.mW[k] - v.blendW[k]) < 0.002f;
        if (same) return;
        int dom = 0, live = 0, only = 0;
        for (int k = 0; k < 3; ++k)
        {
            v.blendW[k] = p.mW[k];
            if (p.mW[k] > p.mW[dom]) dom = k;
            if (p.mW[k] > 1e-4f) { ++live; only = k; }
        }
        v.type = std::clamp (p.mType[dom], 0, numTypes - 1);
        v.variant = v.srcVar[dom];
        if (live <= 1) { v.vc = v.src[only]; return; }
        buildBlend (v.blend, v.src, p.mW);
        v.vc = &v.blend.voc;
    }
    void wobRateInit (Voice& v, int i) { v.wobRate[i] = 0.4f + 1.6f * v.rng.uni(); }

    // ---- trancegate: koko lohkon gate-arvot ja askelten alut ----
    void computeGate (int n)
    {
        const double stepQ = std::max (0.03125, (double) p.gateStepQ);
        const double qPerSample = bpm / 60.0 / sr;
        double ppq = usingHost ? hostPpq : freePpq;
        const float smoothSec = 0.0005f + p.gateSmooth * p.gateSmooth * 0.03f;
        const float c = 1.0f - std::exp (-1.0f / (smoothSec * sr));
        const int nSteps = std::max (1, p.gateSteps);
        for (int s = 0; s < n; ++s)
        {
            // swing: parittoman askeleen alku siirtyy myöhemmäksi
            const double pairPos = ppq / (2 * stepQ);
            const double pf = pairPos - std::floor (pairPos);
            const double split = 0.5 + p.gateSwing * 0.25;
            int idx;
            double phase;
            if (pf < split) { idx = 0; phase = pf / split; }
            else { idx = 1; phase = (pf - split) / (1 - split); }
            const long long pair = (long long) std::floor (pairPos);
            const int step = (int) (((pair * 2 + idx) % nSteps + nSteps) % nSteps);
            const bool on = p.steps[step] && phase < p.gateLen;
            trigBuf[(size_t) s] = (step != lastStep && p.steps[step]) ? 1 : 0;
            lastStep = step;
            const float target = on ? 1.0f : 0.0f;
            gateSm += c * (target - gateSm);
            gateBuf[(size_t) s] = p.gateOn ? gateSm : 1.0f;
            ppq += qPerSample;
        }
        if (! usingHost) freePpq = ppq;
        else hostPpq = ppq;
        tele.gateStep.store (p.gateOn ? lastStep : -1);
        tele.gate.store (gateBuf[(size_t) (n - 1)]);
    }

    void renderChunk (float* L, float* R, int n)
    {
        std::fill (mix.begin(), mix.begin() + n, 0.0f);
        std::fill_n (side.begin(), n, 0.0f);
        computeGate (n);
        const Voice* newest = nullptr;
        float jaw[2] {};
        for (auto& v : voices)
            if (v.active)
            {
                renderVoice (v, n);
                if (v.active && v.wait == 0)
                {
                    if (! newest || v.age > newest->age) newest = &v;
                    auto& open = jaw[v.second ? 1 : 0];
                    open = std::max (open, clampf (v.prevAmp * (1 - v.mouthSm.z) * 1.5f, 0, 1));
                }
            }
        for (int i = 0; i < 2; ++i) tele.jaw[i].store (jaw[i]);
        const float vol = std::pow (10.0f, p.volumeDb / 20.0f);
        for (size_t s = 0; s < (size_t) n; ++s)
        {
            L[s] += (mix[s] - side[s]) * vol;
            R[s] += (mix[s] + side[s]) * vol;
        }
        room.process (mix.data(), L, R, n, p.room * vol * 0.9f);
        if (newest) { tele.second.store (newest->second); tele.playhead.store (newest->ph); tele.type.store (newest->type); tele.variant.store (newest->variant); tele.weird.store (weirdNow (*newest)); }
        else tele.playhead.store (-1.0f);
    }

    float weirdNow (const Voice& v) const
    {
        float ramp = 1;
        if (p.weirdTime > 0.001f)
        {
            const float r = clampf ((float) v.tNote / p.weirdTime, 0, 1);
            ramp = r * r * (3 - 2 * r);
        }
        return clampf (p.weird * ramp + modWheel, 0, 1);
    }

    static float sstep (float a, float b, float x)
    {
        const float u = clampf ((x - a) / (b - a), 0, 1);
        return u * u * (3 - 2 * u);
    }

    void updateFrame (Voice& v, float gNow, bool trig, int mode, float ctlDt)
    {
        // gate-nousu: gaten vaikutus kasvaa nuotin alusta (mono-legato jatkaa samaa)
        float rise = 1;
        if (p.gateRise > 0.001f)
        {
            const float u = clampf ((float) v.tNote / p.gateRise, 0, 1);
            rise = u * u * (3 - 2 * u);
        }


        // --- toistopää ---
        if (mode == gateRetrig && trig && ! v.releasing && (rise >= 0.999f || v.rng.uni() < rise))
        {
            v.ph = 0; v.dir = 1;
            roll (v);
            v.mouthSm.z = std::max (v.mouthSm.z, 0.8f);
        }
        const Vocalization& vc = *v.vc;
        const float w = weirdNow (v);
        const Cat& cat = v.second ? p.partner : p.cat;
        const float mood = v.second ? -p.mood * .8f : p.mood;
        const float angry = std::max (0.0f, mood);
        const float trace = v.imprint.valid() ? p.trace : 0;
        const float duration = lerp (vc.dur, v.imprint.duration, trace);
        float speed = (1 + .32f * mood) / (duration * p.stretch * v.vDur * cat.duration);
        speed /= 1.0f + 8.0f * p.melt * w;
        if (mode == gateChop && ! v.releasing) speed *= lerp (1.0f, gNow, rise);

        const float hc = clampf (vc.holdPos + p.holdPos * 0.45f, 0.02f, 0.98f);
        const float hl = clampf (vc.holdLen * p.holdLen, 0.0f, 1.0f);
        const float h0 = clampf (hc - hl * 0.5f, 0.0f, 1.0f), h1 = clampf (hc + hl * 0.5f, 0.0f, 1.0f);
        const int hold = (v.held && mode != gateRetrig) ? p.holdMode : holdOnce;
        const float step = speed * ctlDt;
        if (hold == holdFreeze || (hold != holdOnce && h1 - h0 <= 0.005f))
            v.ph += clampf (hc - v.ph, -step, step);
        else if (hold == holdPingPong && v.ph >= h0)
        {
            // Myös kapea tai morphin siirtämä pitoalue: askel voi ylittää monta reunaa.
            const float length = h1 - h0;
            const float u = std::min (length, v.ph - h0);
            const float r = std::fmod ((v.dir > 0 ? u : 2 * length - u) + step, 2 * length);
            v.dir = r < length ? 1 : -1;
            v.ph = h0 + std::min (r, 2 * length - r);
        }
        else if (hold == holdLoop && v.ph >= h0 && h1 - h0 > 0.005f)
        {
            v.ph += step;
            if (v.ph >= h1) v.ph = h0 + std::fmod (v.ph - h1, h1 - h0);
        }
        else
        {
            if (hold != holdOnce && v.ph < h0) v.ph = std::min (v.ph + step, h0 + 1e-4f);
            else v.ph += step;
        }
        if ((mode == gateRetrig && v.held) || hold != holdOnce) v.ph = std::min (v.ph, 0.999f); // tavu pysähtyy loppuun

        // scrubbaus
        float phs = v.ph;
        if (p.scrubDepth > 0)
            phs = clampf (phs + p.scrubDepth * 0.25f * std::sin (2 * pi * (float) v.tNote * (0.1f + p.scrubRate * 8)), 0.0f, 1.0f);
        phs = clampf (phs, 0.0f, 1.0f);

        const bool ended = v.ph >= 1.0f;
        v.tail = ended ? v.tail + ctlDt : 0;
        if (ended && v.tail > 0.08f) { v.active = false; return; }

        // --- liikeradan arvot ---
        // Vokaali saa oman toistopään. Sävel, r-värinä ja tavujen tauot jatkavat matkaa.
        const float vowelPh = lerp (phs, p.vowel, p.freeze);
        const float endBend = clampf ((phs - .55f) / .4f, 0, 1);
        const float pitch = lerp (vc.pitch.eval (phs), Imprint::at (v.imprint.pitch, phs), trace);
        const float arc = pitch * cat.arc * (1 + .38f * mood)
                        + endBend * endBend * (cat.ending + vc.inflection);
        float contour = arc * p.contour * v.vContour * (1 + 1.2f * w);
        v.vibPh += v.vibRate * cat.trill * ctlDt;
        const float vib = (vc.vibrato + p.vibrato * 0.8f) * std::sin (2 * pi * v.vibPh);
        if (p.quant > 0) contour = lerp (contour, quantizeSt (contour, p.scale), p.quant);
        // glide (mono-legato)
        const float gc = p.glide > 0.0005f ? 1.0f - std::exp (-ctlDt / p.glide) : 1.0f;
        v.pitchNote += gc * (v.pitchNoteTarget - v.pitchNote);
        const float noteSt = v.pitchNote + p.transpose + bend;
        float f0;
        if (vc.kind == Kind::purr) f0 = noteHz (noteSt) / 8.0f * st2ratio (contour);
        else f0 = noteHz (noteSt + v.vDetune + contour + vib);
        // käheys: nopea satunnainen sävelhuojunta (oikeissa maukaisuissa harmoniset värisevät)
        // Puhtaus poistaa automaattisen roson. Karheus ja Kaaos jäävät soittajan käyttöön.
        const bool pitched = vc.kind == Kind::voiced && vc.noteTrackMin < .5f;
        const float clean = pitched ? clampf (p.purity, 0, 1) : 0;
        if (v.purity != clean)
            v.purity += (clean - v.purity) * (1 - std::exp (-ctlDt / .012f));
        const float purity = pitched ? v.purity : 0;
        v.drift += 0.35f * v.rng.gauss() * HOARSE_DRIFT * (1 + .45f * mood) - 0.25f * v.drift;
        if (vc.kind != Kind::purr) f0 *= st2ratio (v.drift * (1 - purity));
        f0 = clampf (f0, 8.0f, sr * 0.2f);

        // Säilytä myös käyttäjän teksti ja tahtiin sulkeutuva suu.
        const bool canTrace = v.imprint.valid() && v.imprint.hasTone && vc.kind == Kind::voiced && vc.noteTrackMin < .5f;
        const float target = canTrace ? clampf (p.tone, 0, 1) * (vc.written ? .35f : 1) : 0;
        if (target > 0 || v.tone.amount > .00001f)
            v.tone.follow (v.imprint, phs, target, f0, sr, ctlDt);
        else v.tone.amount = 0;
        const float colour = v.tone.amount;
        float amp = ended ? 0.0f : std::max (0.0f, vc.amp.eval (phs));
        // RÄÄKÄISY: maukaisun alku vaiheittain, kuten oikeissa kissoissa: nn (nasaali,
        // suu kiinni) → jj/i (suu puoliksi auki, korkea F2, kohinaa, karheutta) → a.
        // Vaiheet ovat osuuksia liikeradasta, joten ne venyvät Venytyksen mukana.
        float nasalW = 0, jW = 0;
        const float scr = clampf (p.screech * (1 + mood), 0, 1);
        if (! ended && vc.kind == Kind::voiced && vc.noteTrackMin < 0.5f && scr > 0 && vc.onsetMix > 0)
        {
            const float shape = (1 - p.freeze) * vc.onsetMix * std::min (1.0f, scr * 2.0f); // rakenne täysin mukana jo puolivälissä
            nasalW = shape * (1 - sstep (ONSET_NASAL_END - 0.06f, ONSET_NASAL_END + 0.02f, phs));
            jW = shape * sstep (ONSET_NASAL_END - 0.05f, ONSET_NASAL_END + 0.01f, phs)
                 * (1 - sstep (ONSET_J_END - 0.08f, ONSET_J_END + 0.04f, phs));
            amp = std::max (amp, std::max (0.4f * nasalW, 0.6f * jW)); // nn ja jj kuuluvat, vaikka voimakkuuskäyrä olisi vielä matala
        }
        if (trace > 0 && ! ended)
        {
            // Kirjoitetun sanan tauot ja painotukset säilyvät myös täydellä lainalla.
            const float energy = Imprint::at (v.imprint.energy, phs);
            amp = lerp (amp, vc.written ? energy * amp : energy, trace);
        }
        if (vc.flutterHz > 0)
            amp *= 1 - vc.flutterDepth * (0.5f + 0.5f * std::sin (2 * pi * vc.flutterHz * (float) v.tNote));
        if (vc.flutter.n > 0)
            amp *= 1 - 0.8f * clampf (vc.flutter.eval (phs), 0, 1) * (0.5f + 0.5f * std::sin (2 * pi * 27.0f * (float) v.tNote));
        const float nasalNNow = vc.nasalN.n > 0 ? clampf (vc.nasalN.eval (vowelPh), 0, 1) : 0.0f;
        float mouth = clampf (vc.mouth.eval (vowelPh), 0, 1);
        mouth = std::max (mouth, 0.92f * nasalW);
        mouth = lerp (mouth, 0.35f, jW);
        // Yläkaistan vaimeneminen seuraa tuonnissa jo osasäveliä.
        // Vältä saman sulun lisäämistä uudelleen vanhasta suukäyrästä.
        mouth *= 1 - .93f * colour;
        const float breathT = std::max (0.0f, vc.breath.eval (phs)) * p.breath * 2.0f * cat.air * (1 + .45f * std::abs (mood)) + 1.3f * jW * scr;
        float roughT = clampf (vc.rough.eval (phs) + cat.rasp + .36f * angry + p.rough + 0.4f * w + (0.5f * jW + 0.25f * nasalW) * scr, 0, 1);
        roughT = lerp (roughT, clampf (p.rough + .33f * v.tone.air + cat.rasp, 0, 1), colour);
        roughT = lerp (roughT, p.rough, purity);
        const float voicedT = clampf (vc.voiced.eval (phs), 0, 1);
        const float chaosT = clampf (p.chaos + 0.6f * w + 0.3f * roughT * roughT + 0.35f * jW * scr * (1 - purity), 0, 1);

        // Ikkunassa lintu. Leuka värisee hitaammin kuin r, epätasaisina purskeina.
        if (p.chatter > 0)
        {
            const float seconds = (float) v.tNote;
            const float phase = 2 * pi * 14 * seconds + 1.3f * std::sin (2 * pi * 2.3f * seconds);
            const float burst = .62f + .38f * std::sin (2 * pi * 3.7f * seconds);
            const float bite = p.chatter * burst * (.5f + .5f * std::sin (phase));
            mouth = lerp (mouth, 1, bite);
            amp *= 1 - .9f * bite;
        }
        if (p.gateOn && (mode == gateMouth || mode == gateChop || mode == gateRetrig))
        {
            const float closed = p.gateDepth * rise * (1 - gNow);
            mouth = lerp (mouth, 1.0f, closed);
            amp *= 1 - 0.75f * closed;
        }
        const float mc = 1 - std::exp (-ctlDt / 0.004f);
        const float ms = v.mouthSm.lp (mouth, mc);

        // --- formantit ---
        const float noteForF = (float) v.note + p.transpose - vc.refNote;
        const float track = std::max (p.formTrack, vc.noteTrackMin);
        float fscale = std::exp2 (noteForF * track / 12.0f + p.formShift / 12.0f) / (p.size * cat.size);
        const Track* fts[3] = { &vc.f1, &vc.f2, &vc.f3 };
        static const float mTarget[4] = { 330, 1400, 3300, 5000 };
        static const float bwBase[4] = { 130, 170, 260, 380 };
        const float fc = 1 - std::exp (-ctlDt / 0.006f);
        float logF[4];
        for (int i = 0; i < 4; ++i)
        {
            float hz = (i < 3 ? fts[i]->eval (vowelPh) : 5600.0f) * v.vF[i];
            // suu kiinni: m-formantit; alun nasaalivaiheessa n (korkea F2), jotta siirtymä
            // kulkee n → j eikä m → u ("muau", kuuntelupalaute)
            static const float nTarget[4] = { 300, 2100, 3000, 5000 };
            const float closedHz = std::exp (lerp (std::log (mTarget[i]), std::log (nTarget[i]), std::max (nasalW, nasalNNow)));
            hz = std::exp (lerp (std::log (hz), std::log (closedHz), ms * 0.8f));
            if (jW > 0 && i < 3) // j/i: matala F1, korkea F2 ja F3
            {
                static const float jTarget[3] = { 450, 2700, 3500 };
                const float tgt = i == 0 ? std::min (hz, jTarget[0]) : std::max (hz, jTarget[i]);
                hz = std::exp (lerp (std::log (hz), std::log (tgt), jW));
            }
            logF[i] = std::log (hz * fscale);
        }
        // outous: vokaaliavaruuden ekstrapolointi + huojunta
        if (w > 0)
        {
            const float c1 = std::log (750.0f * fscale), c2 = std::log (1700.0f * fscale);
            logF[0] = c1 + (logF[0] - c1) * (1 + 2.5f * w);
            logF[1] = c2 + (logF[1] - c2) * (1 + 2.5f * w);
            for (int i = 0; i < 3; ++i)
            {
                v.wob[i] += v.wobRate[i] * ctlDt;
                logF[i] += w * 0.45f * std::sin (2 * pi * v.wob[i]);
            }
        }
        const float nyq = sr * 0.45f;
        // F1–F3 kaskadina (alipäästöt), F4 ja F5 rinnakkain kaistanpäästöinä:
        // kaskadi antaa vokaaleille luonnolliset voimakkuussuhteet, rinnakkaiset
        // korkeat formantit tuovat kissan äänen ilmavan yläpään.
        for (int i = 0; i < 4; ++i)
        {
            const float hz = clampf (std::exp (v.fSm[i].lp (logF[i], fc)), 80.0f, nyq);
            // oikeissa maukaisuissa leveämmät formantit (kapeat "soivat", kuuntelupalaute)
            const float bw = bwBase[i] * lerp (1.0f, REAL_BW, realOf (vc)) * (1 - 0.8f * w) * (1 + 0.6f * ms) * (hz / 1000.0f * 0.3f + 0.7f);
            const float q = clampf (hz / std::max (20.0f, bw), 0.7f, 25.0f);
            if (i < 3) { v.f[i].set (std::tan (pi * hz / sr), 1.0f / q); v.fk[i] = 1.0f / q; }
            else
            {
                const float qh = (vc.air > 0.5f ? 1.4f : lerp (3.0f, 1.8f, realOf (vc))) * (1 + 3 * w);
                v.hi[0].set (std::tan (pi * hz / sr), 1.0f / qh);
                v.hi[1].set (std::tan (pi * std::min (nyq, hz * 1.38f) / sr), 1.0f / qh);
            }
        }
        const float hiGain = (1 - ms) * (1 - ms);
        {
            const Track* gt[3] = { &vc.g1, &vc.g2, &vc.g3 };
            static constexpr float gDef[3] = { FORMANT_G1, FORMANT_G2, FORMANT_G3 };
            for (int i = 0; i < 3; ++i) v.fg[i] = gt[i]->n > 0 ? clampf (gt[i]->eval (vowelPh), 0.02f, 1.5f) * FORMANT_REAL : gDef[i];
        }
        const float srcC = 1 - std::exp (-2 * pi * std::min (nyq, SRC_LP_HZ) / sr);
        v.f0Hp.setHp (std::tan (pi * std::min (nyq, f0 * F0HP_RATIO) / sr), 1.4142f);
        const float mouthCut = lerp (9000.0f, 700.0f, ms);
        const float mouthC = 1 - std::exp (-2 * pi * std::min (mouthCut, nyq) / sr);
        const float mouthGain = 1 - 0.55f * ms;

        // --- lähde ---
        const float intensity = amp * (0.5f + 0.5f * v.vel);
        if (p.strain > 0 || v.pressure > 0)
        {
            const bool voiced = vc.kind == Kind::voiced && vc.noteTrackMin < .5f;
            const float drive = voiced ? clampf (p.strain, 0, 1) * sstep (.17f, .82f, intensity)
                                       * sstep (.02f, .18f, (float) v.tNote) * voicedT : 0;
            const float tau = drive > v.pressure ? .062f : .035f;
            v.pressure += (drive - v.pressure) * (1 - std::exp (-ctlDt / tau));
            if (v.pressure < .00001f && drive == 0) v.pressure = 0;
        }
        v.g1.oq = clampf (0.85f - 0.45f * clampf (p.tension + cat.pressure + .28f * mood, 0, 1) - 0.15f * intensity - .085f * v.pressure, 0.25f, 0.95f);
        if (vc.kind == Kind::purr) v.g1.oq = 0.3f;
        v.g2.oq = v.g1.oq;
        const float inc1 = f0 / sr;
        const float biphon = clampf (p.biphon + 0.5f * w, 0, 1);
        const float inc2 = inc1 * (1.5f + 0.13f * std::sin (2 * pi * 0.23f * (float) v.tNote));
        const float combFb = clampf (p.comb + (p.comb >= 0 ? 0.55f : -0.55f) * w, -0.95f, 0.95f);
        const float combDelay = clampf (sr / (f0 * st2ratio (p.combTune)), 2.0f, 8000.0f);

        const float a0 = v.prevAmp;
        const float a1 = amp * v.vel * vc.gain;
        v.prevAmp = a1;
        const float breathC = 1 - std::exp (-2 * pi * 2500.0f / sr);

        v.frame = { rise, hiGain, srcC, mouthC, mouthGain, inc1, biphon, inc2, combFb, combDelay,
                    a0, a1, breathC, chaosT, roughT, voicedT, breathT,
                    v.furSm.lp (p.fur, 1 - std::exp (-ctlDt / .01f)) };
    }

    void renderVoice (Voice& v, int n)
    {
        if (v.vc == nullptr) { v.active = false; return; }
        bool update = v.morphing && p.typeMorph;
        const float ctlDt = (float) ctl / sr;
        float* out = mix.data();
        const int mode = p.gateOn && ! v.answering ? p.gateMode : -1;
        const int skip = std::min (n, v.wait);
        v.wait -= skip;
        const float pan = .7f * v.pan * p.width;
        const float panGain = 1.0f / std::sqrt (1 + pan * pan);
        for (int s0 = skip; s0 < n;)
        {
            if (v.framePos == 0)
            {
                if (update) { updateBlend (v); update = false; }
                updateFrame (v, gateBuf[(size_t) s0], v.pendingTrig || trigBuf[(size_t) s0] != 0, mode, ctlDt);
                v.pendingTrig = false;
                if (! v.active) return;
            }
            const int m = std::min (ctl - v.framePos, n - s0);
            if (mode == gateRetrig)
                for (int i = v.framePos == 0 ? 1 : 0; i < m; ++i)
                    v.pendingTrig |= trigBuf[(size_t) (s0 + i)] != 0;
            const auto& q = v.frame;
            const auto& vc = *v.vc;
            for (int s = s0; s < s0 + m; ++s)
            {
                const float t = (float) (v.framePos + s - s0 + 1) / (float) ctl;
                float a = lerp (q.a0, q.a1, t);
                // pehmeä alku (n. 15 ms): jyrkkä alku herätti kaikki suotimet kerralla
                if (v.tNote < ONSET_SEC && ! (mode == gateRetrig))
                {
                    const float u = clampf (((float) v.tNote + t * ctlDt) / ONSET_SEC, 0, 1);
                    a *= u * u * (3 - 2 * u);
                }
                if (mode == gateAmp) a *= 1 - p.gateDepth * q.rise * (1 - gateBuf[(size_t) s]);

                float src = v.g1.tick (q.inc1);
                src = v.srcLp2.lp (v.srcLp.lp (src, q.srcC), q.srcC) * SRC_LP_MIX + src * (1 - SRC_LP_MIX);
                if (v.g1.newPeriod)
                {
                    // jaksokohtainen vaihtelu: jitter, shimmer, alisävel, kaaos
                    v.chaosX = (3.6f + 0.39f * q.chaosT) * v.chaosX * (1 - v.chaosX);
                    if (v.chaosX < 0.01f || v.chaosX > 0.99f) v.chaosX = 0.3f + 0.4f * v.rng.uni();
                    const float cx = (v.chaosX - 0.5f) * q.chaosT;
                    v.subFlip = ! v.subFlip;
                    const float natural = vc.kind == Kind::voiced && vc.noteTrackMin < .5f ? v.purity : 0;
                    const float sub = q.roughT * 0.7f * (v.subFlip ? 1.0f : -1.0f);
                    v.g1.perMul = clampf (1 + JITTER * (1 - natural) * v.rng.gauss() + 0.05f * sub + 0.5f * cx, 0.4f, 2.0f);
                    v.g1.amp = clampf (1 + SHIMMER * (1 - natural) * v.rng.gauss() + sub + 1.2f * cx, 0.05f, 2.0f);
                    if (v.pressure > 0)
                    {
                        // Hitaasti vaeltava vire ja epäsäännölliset, lyhyet jaksonkahdennukset.
                        const float dt = 1 / (sr * q.inc1);
                        v.wobble += (1 - std::exp (-dt / .014f)) * (v.pressureRng.bip() - v.wobble);
                        const float load = v.pressure * v.pressure;
                        // Puhtaassa äänessä paine siirtää jaksoja ilman pakkovuorottelua.
                        // Voimakkaan huipun murtuma jää lyhyeksi eikä lukitu oktaaviin.
                        const float crack = natural * sstep (.65f, .94f, v.pressure)
                                            * sstep (.10f, .38f, v.wobble);
                        const float split = (1 - natural) * load * sstep (-.18f, .32f, v.wobble) * (v.subFlip ? 1.f : -1.f);
                        v.g1.perMul = clampf (v.g1.perMul + load * (.105f * v.wobble + .024f * v.pressureRng.bip())
                                              + .017f * split + .085f * crack, .4f, 2.f);
                        v.g1.amp = clampf (v.g1.amp + .32f * split + .13f * load * v.pressureRng.bip() - .36f * crack, .05f, 2.f);
                    }
                    v.purrEnv = 1;
                }
                if (q.biphon > 0) src += q.biphon * 0.6f * v.g2.tick (q.inc2);
                src *= q.voicedT;

                // henkäys: kohina, joka seuraa glottiksen virtausta
                float noise = v.rng.bip();
                noise = noise - v.noiseLp.lp (noise, q.breathC) * 0.7f;
                float nAmt = q.breathT * (0.25f + 0.75f * v.g1.flow * q.voicedT + (1 - q.voicedT));
                if (vc.kind == Kind::purr)
                {
                    v.purrEnv *= purrDecay;
                    nAmt = q.breathT * (0.2f + 1.5f * v.purrEnv * v.purrEnv);
                    src *= 2.5f;
                }
                const float nz = noise * nAmt * NOISE_GAIN;
                // F1–F3 rinnakkain kaistanpäästöinä (huippuvahvistus 1). Mitattu CatMeows-
                // aineistosta: kissan maukaisun yläpää on paljon kirkkaampi kuin ihmisen
                // vokaalimallin (alipäästökaskadin) antama, joten rinnakkainen pankki.
                const float xin = src + nz * (1 - vc.air);
                float x = 0.0f;
                for (int i = 0; i < 3; ++i) { v.f[i].lp (xin); x += v.fg[i] * v.fk[i] * v.f[i].bpOut; }
                x += FORMANT_DIRECT * src; // suora reitti vain äänilähteelle: valkoinen kohina ohi formanttien kuulosti napsahdukselta
                x = v.f0Hp.hp (x);
                const float hx = src * HI_SRC + nz * (HI_NOISE + 3.0f * vc.air);
                v.hi[0].lp (hx);
                v.hi[1].lp (hx);
                x += q.hiGain * (0.5f * v.hi[0].bpOut + 0.3f * v.hi[1].bpOut);

                if (v.tone.amount > 0)
                {
                    const float voiced = v.tone.signal (v.g1.phase, v.g1.amp, q.inc1 * v.g1.perMul);
                    const float hiss = (.0035f + .097f * v.tone.air) * p.breath * 2;
                    const float airy = (v.noiseLp.z - .3f * noise) * hiss;
                    x = lerp (x, voiced + airy, .96f * v.tone.amount);
                }
                if (std::abs (q.combFb) > 1e-4f)
                {
                    float rp = (float) v.combPos - q.combDelay;
                    while (rp < 0) rp += 8192.0f;
                    const int i0 = (int) rp;
                    const float fr = rp - (float) i0;
                    const float d = lerp (v.comb[(size_t) (i0 & 8191)], v.comb[(size_t) ((i0 + 1) & 8191)], fr);
                    const float y = x + q.combFb * d;
                    v.comb[(size_t) v.combPos] = std::tanh (y);
                    v.combPos = (v.combPos + 1) & 8191;
                    x = y * (1 - std::abs (q.combFb) * 0.5f);
                }
                // tasonhallinta: pitää äänen tason vakaana formanttien ja
                // outouden muuttuessa (osittainen, jotta vokaalien erot säilyvät)
                { const float pw = x * x; v.agcEnv += (pw > v.agcEnv ? agcAtt : agcC) * (pw - v.agcEnv); }
                const float want = clampf (std::pow (AGC_TARGET / (v.agcEnv + 1e-7f), 0.42f), 0.003f, 8.0f);
                v.agcGain += agcG * (want - v.agcGain);
                // Mitattu suun liike sisältää jo äänekkyyden muutokset.
                // Vähennä automaattisen tasonsäädön pumppausta täysellä lainalla.
                x *= lerp (v.agcGain, 1.0f, .78f * v.tone.amount);
                x = v.mouthLp.lp (x, q.mouthC) * q.mouthGain;
                if (q.fur > .0001f)
                {
                    v.coat[0].lp (x);
                    const float rich = x + .56f * v.coat[0].bpOut;
                    x = lerp (x, v.coat[2].lp (v.coat[1].lp (rich)), q.fur);
                }
                const float y = x * a * 1.2f * panGain;
                out[s] += y;
                side[(size_t) s] += pan * y;
            }
            s0 += m;
            v.framePos += m;
            if (v.framePos == ctl) { v.framePos = 0; v.tNote += ctlDt; }
        }
    }

    // tilamuuttujat
    EngineParams p;
    float sr = 48000;
    std::array<Voice, maxVoices> voices {};
    std::vector<int> monoStack;
    uint64_t ageCounter = 0;
    Room room;
    bool turn = false;
    std::vector<float> mix, side, gateBuf;
    std::vector<uint8_t> trigBuf;
    float gateSm = 1;
    int lastStep = -1;
    double bpm = 120, hostPpq = 0, freePpq = 0;
    bool usingHost = false;
    float bend = 0, modWheel = 0;
    float purrDecay = 0.998f, agcC = 0.0005f, agcAtt = 0.005f, agcG = 0.0007f;
};
} // namespace miau
