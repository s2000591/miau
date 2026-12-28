// Demorenderöijä: soittaa moottorilla valmiita kohtauksia WAV-tiedostoiksi.
// Ei tarvitse JUCEa:  g++ -O2 -std=c++17 tools/render.cpp -o render && ./render demos
#include "../Source/Engine.h"
#include "../lib/kirjasto/include/SafetyChain.h"
#include "../Source/TextMeow.h"
#include "../Source/Morph.h"
#include <cstdio>
#include <algorithm>
#include <functional>
#include <string>
#include <tuple>

using miau::EngineParams;

struct Ev { double t; int note; float vel; bool on; };

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) { std::printf ("ei voi kirjoittaa %s\n", path.c_str()); return; }
    const uint32_t n = (uint32_t) L.size(), dataBytes = n * 4;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
    {
        int16_t a = (int16_t) std::lround (miau::clampf (L[i], -1, 1) * 32767.0f);
        int16_t b = (int16_t) std::lround (miau::clampf (R[i], -1, 1) * 32767.0f);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

// automate: kutsutaan 64 näytteen välein (aika sekunteina), voi muuttaa parametreja
static void scene (const std::string& dir, const std::string& name, EngineParams p, std::vector<Ev> ev, double len,
                   double bpm = 140, std::function<void (double, EngineParams&)> automate = nullptr)
{
    const int sr = 48000;
    miau::Engine e;
    kh::SafetyChain safety;
    e.prepare (sr);
    safety.prepare (sr);
    e.setParams (p);
    const int total = (int) (len * sr);
    std::vector<float> L ((size_t) total, 0.0f), R ((size_t) total, 0.0f);
    size_t ei = 0;
    double ppq = 0;
    for (int pos = 0; pos < total; pos += 64)
    {
        const int blk = std::min (64, total - pos);
        const double t = pos / (double) sr;
        if (automate) { automate (t, p); e.setParams (p); }
        e.setTransport (bpm, ppq, true);
        while (ei < ev.size() && ev[ei].t <= t)
        {
            if (ev[ei].on) e.noteOn (ev[ei].note, ev[ei].vel);
            else e.noteOff (ev[ei].note);
            ++ei;
        }
        e.render (&L[(size_t) pos], &R[(size_t) pos], blk);
        ppq += blk / (double) sr * bpm / 60.0;
    }
    safety.process (L.data(), R.data(), total);
    float peak = 0;
    double rms = 0;
    for (int i = 0; i < total; ++i) { peak = std::max (peak, std::abs (L[(size_t) i])); rms += (double) L[(size_t) i] * L[(size_t) i]; }
    std::printf ("%-34s huippu %.3f  rms %.4f\n", name.c_str(), peak, std::sqrt (rms / total));
    writeWav (dir + "/" + name + ".wav", L, R, sr);
}

static std::vector<Ev> notes (std::initializer_list<std::tuple<double, double, int, float>> l)
{
    std::vector<Ev> v;
    for (auto& [t, d, n, vel] : l) { v.push_back ({ t, n, vel, true }); v.push_back ({ t + d, n, 0, false }); }
    std::sort (v.begin(), v.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    return v;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    using namespace miau;

    { // 1. realistinen maukaisu, kolme erilaista
        EngineParams p;
        p.type = 0; p.holdMode = holdOnce; p.variation = 0.6f; p.room = 0.12f;
        scene (dir, "01_miau_realistinen", p, notes ({ { 0.2, 0.5, 74, 0.8f }, { 1.4, 0.5, 72, 0.6f }, { 2.5, 0.5, 76, 1.0f } }), 3.8);
    }
    { // 2. pidetty maukaisu venyy ja muuttuu oudoksi
        EngineParams p;
        p.type = 0; p.holdMode = holdPingPong; p.holdLen = 1.5f; p.variation = 0.3f;
        p.weird = 1.0f; p.weirdTime = 5.0f; p.melt = 0.6f; p.room = 0.2f;
        scene (dir, "02_miau_venyy_ja_oudostuu", p, notes ({ { 0.1, 6.5, 74, 0.9f } }), 8.0);
    }
    { // 3. trancegate suu-tilassa: kissa "laulaa" 16-osia, 140 BPM
        EngineParams p;
        p.type = 0; p.holdMode = holdPingPong; p.stretch = 2.0f; p.holdLen = 2.0f;
        p.gateOn = true; p.gateMode = gateMouth; p.gateLen = 0.55f; p.gateSmooth = 0.25f;
        p.weird = 0.35f; p.weirdTime = 6; p.room = 0.15f; p.quant = 0.6f; p.scale = 4;
        const double bar = 60.0 / 140 * 4;
        scene (dir, "03_miau_trancegate", p,
               notes ({ { 0.0, bar * 2 - 0.05, 74, 0.9f }, { bar * 2, bar - 0.05, 77, 0.9f }, { bar * 3, bar - 0.05, 72, 0.9f } }),
               bar * 4 + 0.6);
    }
    { // 4. toisto-gate: jokainen askel on oma pieni miau
        EngineParams p;
        p.type = 0; p.stretch = 0.28f; p.variation = 0.8f;
        p.gateOn = true; p.gateMode = gateRetrig; p.gateLen = 0.9f; p.gateSmooth = 0.15f;
        bool pat[16] = { 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 1 };
        for (int i = 0; i < 16; ++i) p.steps[i] = pat[i];
        p.room = 0.12f;
        const double bar = 60.0 / 140 * 4;
        scene (dir, "04_miau_tavuina", p, notes ({ { 0.0, bar * 2, 74, 0.8f }, { bar * 2, bar * 2, 79, 0.8f } }), bar * 4 + 0.4);
    }
    { // 5. mouruaminen, joka vähitellen sekoaa
        EngineParams p;
        p.type = 1; p.holdMode = holdOnce; p.variation = 0.4f; p.room = 0.2f; p.stretch = 1.3f;
        scene (dir, "05_mouru", p, notes ({ { 0.1, 3.0, 70, 0.9f } }), 4.2);
    }
    { // 6. kehräys
        EngineParams p;
        p.type = 3; p.holdMode = holdLoop; p.room = 0.08f; p.variation = 0.3f;
        scene (dir, "06_kehrays", p, notes ({ { 0.05, 6.0, 57, 0.8f } }), 7.0);
    }
    { // 7. sähinä + murina
        EngineParams p;
        p.type = 4; p.holdMode = holdOnce; p.room = 0.1f;
        scene (dir, "07_sahina", p, notes ({ { 0.1, 1.0, 72, 1.0f } }), 1.8);
        p.type = 5; p.holdMode = holdPingPong;
        scene (dir, "08_murina", p, notes ({ { 0.1, 3.0, 50, 0.9f } }), 4.0);
    }
    { // 9. trilli + kissakuoro
        EngineParams p;
        p.type = 2; p.variation = 0.7f; p.room = 0.12f;
        scene (dir, "09_trilli", p, notes ({ { 0.1, 0.3, 72, 0.8f }, { 0.7, 0.3, 74, 0.8f }, { 1.2, 0.3, 76, 0.9f } }), 2.0);
    }
    { // 10. oikeat kissat: kolme tilannetta, kolme maukaisua kustakin
        EngineParams p;
        p.holdMode = holdOnce; p.variation = 0.6f; p.room = 0.12f;
        std::vector<Ev> ev;
        double t = 0.2;
        for (int ty : { 6, 7, 8 })
        {
            p.type = ty;
            scene (dir, std::string ("10_oikea_") + (ty == 6 ? "ruoka" : ty == 7 ? "harjaus" : "yksin"), p,
                   notes ({ { 0.2, 0.6, 74, 0.8f }, { 1.8, 0.6, 72, 0.7f }, { 3.4, 0.6, 76, 0.9f } }), 5.0);
        }
        (void) t;
    }
    { // 11. vertailu: tyypillisin maukaisu omalla sävelkorkeudellaan (Vaihtelu 0)
        EngineParams p;
        p.holdMode = holdOnce; p.variation = 0.0f; p.room = 0.0f; p.transpose = 0;
        for (int ty : { 6, 7, 8 })
        {
            p.type = ty;
            const auto& vc = vocFor (ty, 0);
            const int nn = (int) std::lround (vc.refNote);
            scene (dir, std::string ("11_synteesi_") + (ty == 6 ? "ruoka" : ty == 7 ? "harjaus" : "yksin"), p,
                   notes ({ { 0.1, 0.3, nn, 0.9f } }), vc.dur + 0.4);
        }
    }
    { // 13. kirjoitetut maukaisut (sävelkaari Miau-tyypin tyypillisimmästä)
        const char* texts[] = { "nnjjiaau", "njjnnauu", "nnjjiAAu", "mrrrau", "njiiiaaaauu", "muau" };
        std::vector<std::unique_ptr<WrittenMeow>> ws;
        for (auto* t : texts) ws.push_back (buildWrittenMeow (t, vocFor (0, 0)));
        EngineParams p;
        p.holdMode = holdOnce; p.variation = 0.3f; p.room = 0.1f; p.transpose = 0;
        std::vector<Ev> ev;
        for (int i = 0; i < 6; ++i) { ev.push_back ({ 0.2 + i * 1.1, 74, 0.85f, true }); ev.push_back ({ 0.5 + i * 1.1, 74, 0, false }); }
        scene (dir, "13_kirjoitetut", p, ev, 7.0, 140, [&ws] (double t, EngineParams& q)
               { q.written = &ws[(size_t) std::clamp ((int) ((t - 0.15) / 1.1), 0, 5)]->voc; });
    }
    { // 14. "nau" toisto-gatella
        auto w = buildWrittenMeow ("nau", vocFor (0, 0));
        EngineParams p;
        p.gateOn = true; p.gateMode = gateRetrig; p.gateLen = 0.9f; p.variation = 0.6f; p.room = 0.12f; p.transpose = 0;
        p.written = &w->voc;
        const double bar = 60.0 / 140 * 4;
        scene (dir, "14_nau_gate", p, notes ({ { 0.0, bar * 2, 74, 0.8f }, { bar * 2, bar * 2, 77, 0.8f } }), bar * 4 + 0.4);
    }
    { // 15. morph A (kissa) -> B (trancekissa) -> C (avaruuskissa mouru), Morph nousee 0 -> 1
        EngineParams s[3];
        s[0].type = 0; s[0].holdMode = holdOnce; s[0].variation = 0.6f;
        s[1].type = 0; s[1].stretch = 2.0f; s[1].holdLen = 2.0f; s[1].gateOn = true; s[1].gateMode = gateMouth;
        s[1].gateLen = 0.55f; s[1].gateSmooth = 0.25f; s[1].weird = 0.35f; s[1].quant = 0.6f; s[1].scale = 4;
        s[2].type = 1; s[2].transpose = 8; s[2].weird = 0.8f; s[2].weirdTime = 2; s[2].biphon = 0.5f; s[2].scrubDepth = 0.4f;
        s[2].scrubRate = 0.15f; s[2].holdMode = holdPingPong; s[2].holdLen = 2; s[2].room = 0.5f;
        for (auto& x : s) x.transpose += 12;
        s[2].transpose = 8;
        const double bar = 60.0 / 140 * 4;
        std::vector<std::tuple<double, double, int, float>> nl;
        std::vector<Ev> ev;
        for (int i = 0; i < 8; ++i) { ev.push_back ({ i * bar, 62, 0.85f, true }); ev.push_back ({ i * bar + bar - 0.05, 62, 0, false }); }
        scene (dir, "15_morph_ABC", morphParams (s, 3, 0), ev, bar * 8 + 0.5, 140, [&s, bar] (double t, EngineParams& q)
               { q = morphParams (s, 3, (float) std::min (1.0, t / (bar * 8))); });
    }
    { // 16. gate-nousu: 4 s pitkä nousu suu-gatella ja toisto-gatella
        EngineParams p;
        p.type = 0; p.holdMode = holdPingPong; p.stretch = 2.0f; p.holdLen = 2.0f;
        p.gateOn = true; p.gateMode = gateMouth; p.gateLen = 0.55f; p.gateRise = 4.0f; p.room = 0.15f;
        scene (dir, "16_gate_nousu_suu", p, notes ({ { 0.0, 6.0, 74, 0.9f } }), 6.5);
        p.gateMode = gateRetrig; p.stretch = 0.3f; p.gateLen = 0.9f;
        scene (dir, "17_gate_nousu_toisto", p, notes ({ { 0.0, 6.0, 74, 0.9f } }), 6.5);
    }
    return 0;
}
