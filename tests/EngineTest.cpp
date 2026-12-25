// g++ -std=c++17 -O2 tests/EngineTest.cpp -o EngineTest && ./EngineTest
#include "../Source/Morph.h"
#include "../Source/TextMeow.h"
#include <cstdio>
#include <cstdlib>

using namespace miau;
static void check (bool ok, const char* message)
{
    if (! ok) { std::fprintf (stderr, "VIRHE: %s\n", message); std::exit (1); }
}

static std::vector<float> render (Engine& e, int count, int block)
{
    std::vector<float> l ((size_t) count), r (l);
    for (int i = 0; i < count; i += block)
        e.render (l.data() + i, r.data() + i, std::min (block, count - i));
    for (auto* ch : { &l, &r })
        for (auto x : *ch) check (std::isfinite (x), "NaN tai Inf");
    l.insert (l.end(), r.begin(), r.end());
    return l;
}

int main()
{
    Engine e;
    EngineParams p;
    p.room = 0; p.variation = 0;
    p.holdMode = holdOnce; p.comb = 0.6f; p.chaos = 0.27f;
    e.prepare (48000);
    e.setParams (p);
    e.noteOn (72, 0.9f);
    const auto ref = render (e, 96000, 256);
    check (*std::max_element (ref.begin(), ref.end()) > 0.01f, "hiljainen testi");
    for (int block : { 1, 7, 127, 4097 })
    {
        e.noteOn (72, 0.9f);
        check (ref == render (e, 96000, block), "Vaihtelu 0 tai lohkoraja");
    }
    for (int mode = 0; mode < 4; ++mode)
    {
        p.gateOn = true; p.gateMode = mode;
        auto play = [&] (int block)
        {
            e.prepare (44100);
            e.setParams (p);
            e.noteOn (68, 0.7f);
            return render (e, 65000, block);
        };
        check (play (256) == play (61), "gate riippuu lohkorajasta");
    }

    // Alkuperäiset vektorit tuhotaan ennen renderöintiä. Pidetty nuotti
    // saa silti liukua kaikkien kolmen sanan läpi. Aja myös ASanilla.
    EngineParams slots[3];
    for (auto& slot : slots) { slot.variation = slot.room = 0; slot.holdMode = holdFreeze; }
    for (int k = 0; k < 3; ++k)
    {
        auto word = buildWrittenMeow ("njiiAAuu", vocFor (0, 0));
        slots[k].written = &word->voc;
        e.setParams (slots[k]);
        e.noteOn (70, 1);
        word.reset();
        slots[k].written = nullptr;
        e.setParams (slots[k]);
        render (e, 1000, 19);
        e.allNotesOff (true);
    }
    {
        auto a = buildWrittenMeow ("nnjjiaaau", vocFor (0, 0));
        auto b = buildWrittenMeow ("mrrröö", vocFor (1, 0));
        auto c = buildWrittenMeow ("ihihihihihihihihihihihihihihihihihihihih", vocFor (2, 0));
        slots[0].written = &a->voc;
        slots[1].written = &b->voc; slots[1].type = 1;
        slots[2].written = &c->voc; slots[2].type = 2;
        e.setParams (morphParams (slots, 3, 0));
        e.noteOn (72, 1);
    }
    for (auto& slot : slots) slot.written = nullptr;
    for (int i = 0; i <= 160; ++i)
    {
        e.setParams (morphParams (slots, 3, (float) i / 160));
        render (e, 513, 47);
    }
    check (e.tele.playhead.load() >= 0, "pito päättyi kesken");
    e.noteOff (72);
    render (e, 192000, 512);
    check (e.tele.playhead.load() < 0, "nuotti jäi soimaan");
    std::puts ("EngineTest OK");
}
