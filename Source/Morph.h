#pragma once
// Morph: 2 tai 3 lokeron (A–B tai A–B–C) välillä liukuminen yhdellä säätimellä.
// "Järkevästi":
//  - jatkuvat säätimet liukuvat lineaarisesti; kestot ja kertoimet (Venytys, Koko,
//    Pitoalue) geometrisesti, jolloin 0.3× → 3× kulkee tasaisesti korvan mukaan
//  - Transponointi liukuu, mutta pysyy aina puolisävelaskelissa (pysyy vireessä)
//  - valinnat (Pito, Gate-tila, Tahti, Asteikko, 1 KISSA, Askelia) vaihtuvat puolivälissä
//  - gate-askeleet vaihtuvat yksi kerrallaan eri kohdissa, joten kuvio muuttuu vähitellen
//  - jos gate on päällä vain toisessa lokerossa, gate häivytetään syvyyden kautta
//  - ääntelytyyppien liikeradat sekoitetaan (Engine.h, buildBlend): miau voi muuttua mouruksi
#include "Engine.h"

namespace miau
{
inline EngineParams morphParams (const EngineParams* slots, int count, float m)
{
    count = std::clamp (count, 2, 3);
    const float seg = clampf (m, 0, 1) * (float) (count - 1);
    const int lo = std::min ((int) std::floor (seg), count - 2);
    const float t = clampf (seg - (float) lo, 0, 1);
    const EngineParams& a = slots[lo];
    const EngineParams& b = slots[lo + 1];

    EngineParams o = t < 0.5f ? a : b; // valinnat: lähempi lokero
    auto L = [t] (float x, float y) { return x + (y - x) * t; };
    auto G = [t, &L] (float x, float y)
    { return (x > 1e-4f && y > 1e-4f) ? std::exp (std::log (x) + (std::log (y) - std::log (x)) * t) : L (x, y); };

    o.transpose = std::round (L (a.transpose, b.transpose));
    o.size = G (a.size, b.size);
    o.variation = L (a.variation, b.variation);
    o.contour = L (a.contour, b.contour);
    o.formTrack = L (a.formTrack, b.formTrack);
    o.tension = L (a.tension, b.tension);
    o.breath = L (a.breath, b.breath);
    o.vibrato = L (a.vibrato, b.vibrato);
    o.screech = L (a.screech, b.screech);

    auto cat = [&] (Cat x, Cat y)
    {
        return Cat { G (x.size, y.size), G (x.duration, y.duration), L (x.arc, y.arc),
                     L (x.pressure, y.pressure), L (x.rasp, y.rasp), L (x.air, y.air),
                     L (x.trill, y.trill), L (x.ending, y.ending) };
    };
    o.cat = cat (a.cat, b.cat);
    o.partner = cat (a.partner, b.partner);
    o.mood = L (a.mood, b.mood);
    o.purity = L (a.purity, b.purity);
    o.strain = L (a.strain, b.strain);
    o.freeze = L (a.freeze, b.freeze);
    o.vowel = L (a.vowel, b.vowel);
    o.fur = L (a.fur, b.fur);
    o.chatter = L (a.chatter, b.chatter);
    o.replyTime = L (a.replyTime, b.replyTime);
    o.width = L (a.width, b.width);

    o.stretch = G (a.stretch, b.stretch);
    o.holdPos = L (a.holdPos, b.holdPos);
    o.holdLen = G (a.holdLen, b.holdLen);
    o.melt = L (a.melt, b.melt);
    o.scrubRate = L (a.scrubRate, b.scrubRate);
    o.scrubDepth = L (a.scrubDepth, b.scrubDepth);

    o.weird = L (a.weird, b.weird);
    o.weirdTime = L (a.weirdTime, b.weirdTime);
    o.chaos = L (a.chaos, b.chaos);
    o.rough = L (a.rough, b.rough);
    o.biphon = L (a.biphon, b.biphon);
    o.formShift = L (a.formShift, b.formShift);
    o.quant = L (a.quant, b.quant);
    o.comb = L (a.comb, b.comb);
    o.combTune = L (a.combTune, b.combTune);

    // trancegate
    o.gateOn = a.gateOn || b.gateOn;
    o.gateDepth = L (a.gateOn ? a.gateDepth : 0.0f, b.gateOn ? b.gateDepth : 0.0f);
    if (a.gateOn != b.gateOn)
    {
        // vain toisessa päällä: sen kuvio ja asetukset sellaisenaan, syvyys häivyttää
        const EngineParams& g = a.gateOn ? a : b;
        o.gateMode = g.gateMode; o.gateStepQ = g.gateStepQ; o.gateSteps = g.gateSteps;
        o.gateLen = g.gateLen; o.gateSmooth = g.gateSmooth; o.gateSwing = g.gateSwing; o.gateRise = g.gateRise;
        for (int i = 0; i < 16; ++i) o.steps[i] = g.steps[i];
    }
    else
    {
        o.gateLen = L (a.gateLen, b.gateLen);
        o.gateSmooth = L (a.gateSmooth, b.gateSmooth);
        o.gateSwing = L (a.gateSwing, b.gateSwing);
        o.gateRise = L (a.gateRise, b.gateRise);
        // askeleet vaihtuvat hajautetuissa kohdissa (1/32 … 31/32), ei kaikki kerralla
        for (int i = 0; i < 16; ++i)
        {
            const float thr = ((float) ((i * 5) % 16) + 0.5f) / 16.0f;
            o.steps[i] = t < thr ? a.steps[i] : b.steps[i];
        }
    }

    o.room = L (a.room, b.room);
    o.volumeDb = L (a.volumeDb, b.volumeDb);
    o.glide = L (a.glide, b.glide);

    // ääntelyt: lokeroiden liikeradat sekoittuvat
    o.typeMorph = true;
    o.written = o.answer = nullptr;
    for (int k = 0; k < 3; ++k)
    {
        const auto& slot = slots[std::min (k, count - 1)];
        o.mType[k] = slot.type;
        o.mWritten[k] = slot.written;
        o.mAnswer[k] = slot.answer;
        o.mW[k] = 0;
    }
    o.mW[lo] = 1 - t;
    o.mW[lo + 1] = t;
    o.type = t < 0.5f ? a.type : b.type;
    return o;
}
} // namespace miau
