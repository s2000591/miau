#pragma once
// Kirjoitettu maukaisu: kirjaimista liikerata.
//   vokaalit  a e i o u y ä ö  (kissan mittakaavassa)
//   m n       nasaalit (suu kiinni; n:ssä korkea F2, joten n → j → i luonnistuu)
//   j         korkea F2, kohinaa ja karheutta (maukaisun "nj"-alku)
//   w l       puolivokaalit
//   r         r-värinä (noin 27 Hz) ja karheus
//   h         henkäys, puoliksi soinniton
//   välilyönti tai -  tauko
// Toistettu kirjain = pidempi (jokainen merkki on yksi aikayksikkö). ISO
// KIRJAIN = korostus: voimakkaampi ja karheampi. Sävelkaari tulee valitusta
// Ääntelystä, joten "Miau"-tyypillä kirjoitettukin maukaisu laulaa kuin kissa.
#include "Engine.h"
#include <memory>
#include <string>
#include <vector>

namespace miau
{
struct WrittenMeow
{
    std::vector<Key> f1, f2, f3, amp, mouth, breath, rough, flutter, nasal, voiced;
    Vocalization voc {};
};

namespace written
{
    struct Seg
    {
        float f1 = -1, f2 = -1, f3 = -1; // -1 = jatkaa viereisen vokaalin formanteilla
        float amp = 1, mouth = 0, breath = 0.05f, rough = 0.05f, flutter = 0, nasal = 0, voiced = 1;
        bool vowel = false, emph = false;
        int units = 1;
        uint32_t ch = 0;
    };

    inline bool segFor (uint32_t c, Seg& s)
    {
        bool upper = false;
        if (c >= 'A' && c <= 'Z') { c = c - 'A' + 'a'; upper = true; }
        if (c == 0xC4) { c = 0xE4; upper = true; } // Ä
        if (c == 0xD6) { c = 0xF6; upper = true; } // Ö
        s = Seg {};
        s.ch = c;
        s.emph = upper;
        auto vowel = [&s] (float a, float b, float d) { s.f1 = a; s.f2 = b; s.f3 = d; s.vowel = true; };
        switch (c)
        {
            case 'i': vowel (450, 2900, 3700); break;
            case 'e': vowel (620, 2400, 3500); break;
            case 0xE4: vowel (850, 2000, 3400); break; // ä
            case 'a': vowel (1050, 1650, 3300); break;
            case 'o': vowel (650, 1150, 3200); break;
            case 'u': vowel (450, 1000, 3100); break;
            case 'y': vowel (450, 2200, 2900); break;
            case 0xF6: vowel (600, 1700, 3000); break; // ö
            case 'm': s.mouth = 0.95f; s.amp = 0.45f; s.nasal = 0; break;
            case 'n': s.mouth = 0.9f; s.amp = 0.45f; s.nasal = 1; s.f1 = 300; s.f2 = 2100; s.f3 = 3000; break;
            case 'j': s.f1 = 400; s.f2 = 2800; s.f3 = 3600; s.mouth = 0.35f; s.amp = 0.6f; s.breath = 0.9f; s.rough = 0.35f; break;
            case 'w': s.f1 = 450; s.f2 = 900; s.f3 = 3000; s.mouth = 0.5f; s.amp = 0.6f; break;
            case 'l': s.f1 = 500; s.f2 = 1500; s.f3 = 3000; s.mouth = 0.3f; s.amp = 0.7f; break;
            case 'r': s.flutter = 1; s.rough = 0.5f; s.amp = 0.8f; s.mouth = 0.2f; break;
            case 'h': s.breath = 1.6f; s.voiced = 0.25f; s.amp = 0.5f; s.mouth = 0.1f; break;
            case ' ': case '-': s.amp = 0; s.mouth = 0.8f; s.breath = 0; break;
            default: return false;
        }
        if (upper) { s.amp *= 1.25f; s.rough += 0.3f; s.breath += 0.2f; }
        return true;
    }

    inline std::vector<uint32_t> decodeUtf8 (const std::string& t)
    {
        std::vector<uint32_t> out;
        for (size_t i = 0; i < t.size();)
        {
            const auto b = (unsigned char) t[i];
            if (b < 0x80) { out.push_back (b); ++i; }
            else if ((b & 0xE0) == 0xC0 && i + 1 < t.size()) { out.push_back (((b & 0x1Fu) << 6) | ((unsigned char) t[i + 1] & 0x3Fu)); i += 2; }
            else if ((b & 0xF0) == 0xE0 && i + 2 < t.size()) { i += 3; }
            else ++i;
        }
        return out;
    }
} // namespace written

// Palauttaa nullptr, jos tekstissä ei ole yhtään tunnettua kirjainta.
// base antaa sävelkaaren ja vertailusävelen. Kutsutaan viestisäikeestä (varaa muistia).
inline std::unique_ptr<WrittenMeow> buildWrittenMeow (const std::string& utf8, const Vocalization& base)
{
    using namespace written;
    std::vector<Seg> segs;
    int letters = 0;
    const auto first = utf8.find_first_not_of (" \t\n\r");
    if (first == std::string::npos) return nullptr;
    for (uint32_t c : decodeUtf8 (utf8.substr (first, 4 * maxLetters)))
    {
        if (++letters > maxLetters) break;
        Seg s;
        if (! segFor (c, s)) continue;
        if (! segs.empty() && segs.back().ch == s.ch && segs.back().emph == s.emph) ++segs.back().units;
        else segs.push_back (s);
    }
    // turhat tauot alusta ja lopusta pois
    while (! segs.empty() && segs.front().amp <= 0) segs.erase (segs.begin());
    while (! segs.empty() && segs.back().amp <= 0) segs.pop_back();
    if (segs.empty()) return nullptr;

    // formantittomat kirjaimet (m, r, h, tauko) jatkavat lähimmän vokaalin formanteilla
    for (size_t i = 0; i < segs.size(); ++i)
        if (segs[i].f1 < 0)
        {
            const Seg* src = nullptr;
            for (size_t d = 1; d < segs.size() && ! src; ++d)
            {
                if (i >= d && segs[i - d].vowel) src = &segs[i - d];
                else if (i + d < segs.size() && segs[i + d].vowel) src = &segs[i + d];
            }
            const float a[3] = { 1050, 1650, 3300 };
            segs[i].f1 = src ? src->f1 : a[0];
            segs[i].f2 = src ? src->f2 : a[1];
            segs[i].f3 = src ? src->f3 : a[2];
        }

    int units = 0;
    for (auto& s : segs) units += s.units;
    auto w = std::make_unique<WrittenMeow>();
    auto put = [] (std::vector<Key>& k, float t, float v) { k.push_back ({ t, v }); };
    // alku: hiljaisuudesta ensimmäiseen kirjaimeen
    put (w->amp, 0, 0);
    int u0 = 0;
    float bestLen = -1, holdC = 0.5f, holdL = 0.2f;
    for (auto& s : segs)
    {
        const float t0 = (float) u0 / units, t1 = (float) (u0 + s.units) / units;
        const float len = t1 - t0;
        // kirjaimen tasainen osa keskellä, siirtymät rajoilla (koartikulaatio)
        const float a = t0 + len * 0.25f, b = t1 - len * 0.25f;
        for (float t : { a, b })
        {
            put (w->f1, t, s.f1); put (w->f2, t, s.f2); put (w->f3, t, s.f3);
            put (w->amp, t, s.amp); put (w->mouth, t, s.mouth); put (w->breath, t, s.breath);
            put (w->rough, t, s.rough); put (w->flutter, t, s.flutter); put (w->nasal, t, s.nasal);
            put (w->voiced, t, s.voiced);
        }
        if (s.vowel && len > bestLen) { bestLen = len; holdC = 0.5f * (t0 + t1); holdL = len * 0.8f; }
        u0 += s.units;
    }
    put (w->amp, 1, 0);

    auto tr = [] (const std::vector<Key>& k) { return Track { k.data(), (int) k.size() }; };
    Vocalization& v = w->voc;
    v.name = "Kirjoitettu";
    v.kind = Kind::voiced;
    v.dur = 0.075f * (float) units;
    v.refNote = base.refNote;
    v.noteTrackMin = 0;
    v.pitch = base.pitch;
    v.f1 = tr (w->f1); v.f2 = tr (w->f2); v.f3 = tr (w->f3);
    v.amp = tr (w->amp); v.mouth = tr (w->mouth); v.breath = tr (w->breath);
    v.rough = tr (w->rough); v.voiced = tr (w->voiced);
    v.flutter = tr (w->flutter); v.nasalN = tr (w->nasal);
    v.holdPos = holdC; v.holdLen = holdL;
    v.vibrato = base.vibrato;
    v.flutterHz = 0; v.flutterDepth = 0;
    v.air = 0.08f;
    v.gain = 1.0f;
    const auto end = utf8.find_last_not_of (" \t\n\r");
    if (end != std::string::npos)
    {
        if (utf8[end] == '?') v.inflection = 5.5f;
        if (utf8[end] == '!') v.inflection = -4.5f;
    }
    v.written = true;
    v.onsetMix = 0;
    return w;
}

constexpr int maxDialogue = 2 * maxLetters + 3; // kaksi repliikkiä ja " | "
struct Dialogue
{
    std::unique_ptr<WrittenMeow> call, answer;
    const Vocalization* get (bool second = false) const
    {
        auto* word = second && answer ? answer.get() : call.get();
        return word ? &word->voc : nullptr;
    }
};

inline Dialogue buildDialogue (const std::string& text, int type)
{
    const auto& base = vocFor (type, 0);
    const auto split = text.find ('|');
    Dialogue words;
    words.call = buildWrittenMeow (text.substr (0, split), base);
    if (split != std::string::npos) words.answer = buildWrittenMeow (text.substr (split + 1), base);
    return words;
}
} // namespace miau
