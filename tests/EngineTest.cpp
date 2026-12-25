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
    slots[1].strain = 1;
    slots[1].purity = 1;
    check (morphParams (slots, 3, .25f).purity == .5f && morphParams (slots, 3, .75f).purity == .5f, "puhtauden liuku");
    check (morphParams (slots, 3, .25f).strain == .5f
           && morphParams (slots, 3, .75f).strain == .5f, "paineen liuku molemmissa väleissä");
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
    auto speech = buildDialogue ("njii? | mrrRAU!", 0);
    check (speech.get() && speech.get (true) && speech.get()->inflection > 0
           && speech.get (true)->inflection < 0, "kysymys ja vastaus");
    p = {};
    p.holdMode = holdOnce;
    p.room = p.variation = 0;
    p.written = speech.get();
    p.answer = speech.get (true);
    p.conversation = reply;
    p.replyTime = .5f;
    p.width = 1;
    auto stereo = [&] (int mode, bool mono, int block)
    {
        p.mono = mono;
        p.conversation = mode;
        e.prepare (48000);
        e.setParams (p);
        e.noteOn (72, 1);
        e.noteOff (72);
        return render (e, 72000, block);
    };
    const auto pair = stereo (reply, false, 97);
    check (pair == stereo (reply, false, 256), "vastauksen ajoitus");
    auto energy = [] (const std::vector<float>& audio, int offset)
    {
        double power = 0;
        for (int i = 0; i < 24000; ++i) power += std::pow (audio[(size_t) (i + offset)], 2);
        return power;
    };
    check (energy (pair, 0) > 5 * energy (pair, 72000), "kysymys vasemmalla");
    check (energy (pair, 96000) > 5 * energy (pair, 24000), "vastaus oikealla");
    const auto single = stereo (reply, true, 127);
    check (energy (single, 24000) < 1e-8, "mono estää vastauksen");
    stereo (alternate, false, 79);
    e.noteOn (72, 1);
    const auto other = render (e, 72000, 127);
    check (energy (other, 72000) > 5 * energy (other, 0), "vuoro vaihtuu");
    p.conversation = reply;
    e.setParams (p);
    e.noteOn (72, 1);
    e.allNotesOff (true);
    const auto silence = render (e, 72000, 127);
    check (energy (silence, 24000) < 1e-8, "paniikki peruu odottavan vastauksen");
    check (! analysis::analyse (silence.data(), 24000, 48000).valid(), "hiljainen WAV");
    check (! analysis::analyse (silence.data(), 24000, 0).valid(), "virheellinen näytetaajuus");
    check (! analysis::analyse (silence.data(), 24000, 800).valid(), "liian pieni näytetaajuus");
    const auto fresh = analysis::analyse (ref.data(), 96000, 48000);
    check (fresh.valid() && fresh.hasTone, "oman synteesin analyysi");
    for (size_t j = 0; j < fresh.air.size(); ++j)
    {
        check (fresh.air[j] >= 0 && fresh.air[j] <= 1, "epäsäännöllisyys");
        float power = 0;
        for (const auto& partial : fresh.partial)
        {
            check (partial[j] >= 0 && partial[j] <= 1.001f, "osasävelen rajat");
            power += partial[j] * partial[j];
        }
        check (std::abs (power - 1) < .001f, "osasävelten normalisointi");
    }
    {
        EngineParams t;
        t.imprint = fresh;
        t.trace = 1;
        t.variation = t.room = 0;
        t.holdMode = holdOnce;
        auto sample = [&] (int block)
        {
            e.prepare (48000);
            e.setParams (t);
            e.noteOn (72, .8f);
            return render (e, 48000, block);
        };
        const auto old = sample (256);
        t.tone = 1;
        const auto coloured = sample (256);
        check (old != coloured, "soinnin vaikutus puuttuu");
        check (coloured == sample (7), "sointi riippuu lohkorajasta");
        t.strain = 1;
        const auto pressed = sample (256);
        check (pressed != coloured && pressed == sample (7), "paine tai lohkoraja");
        check (std::equal (pressed.begin(), pressed.begin() + 720, coloured.begin()), "alku horjuu heti");
        t.strain = 0;
        t.imprint.hasTone = false;
        check (old == sample (127), "vanhan kaaren sointi muuttui");
        ToneModel bank;
        bank.level.back() = 1;
        check (bank.signal (.121f, 1, .05f) == 0, "laskostuva osasävel");
    }
    for (int type : { 0, 1, 3, 4 })
    {
        auto call = [&] (float strain, int block)
        {
            EngineParams t;
            t.type = type; t.strain = strain; t.variation = t.room = 0;
            e.prepare (44100);
            e.setParams (t);
            e.noteOn (70, 1);
            return render (e, 44100, block);
        };
        const auto a = call (0, 128), b = call (1, 128);
        check ((a == b) == (type == 3 || type == 4), "paineen rajaus");
        check (b == call (1, 11), "paine riippuu puskurista");
    }
    {
        auto call = [&] (int type, float clean, float force, int block)
        {
            EngineParams t;
            t.type = type; t.purity = clean; t.strain = force;
            t.holdMode = holdOnce; t.variation = t.room = 0;
            e.prepare (48000); e.setParams (t); e.noteOn (68, .96f);
            return render (e, 128000, block);
        };
        const auto pure = call (1, 1, 0, 128);
        const auto soft = call (1, 1, .55f, 128);
        const auto loud = call (1, 1, 1, 128);
        check (pure != call (1, 0, 0, 128) && pure != soft && soft != loud, "puhtaus ja paine");
        check (loud == call (1, 1, 1, 11), "puhtaan mourun lohkoraja");
        for (int type : {3, 4})
            check (call (type, 0, 0, 128) == call (type, 1, 1, 128), "kehräys tai sähinä muuttui");
    }
    // Alkuperäistä 32-bittistä pituuslaskua suurempi tulo.
    std::vector<float> longSilence (384000);
    check (! analysis::analyse (longSilence.data(), 384000, 48000).valid(), "8 s hiljaisuus");
    for (double rate : { 22050., 44100., 48000., 96000., 192000. })
    {
        e.prepare (rate);
        p.imprint = fresh;
        p.tone = p.strain = p.purity = 1;
        p.chatter = p.fur = p.freeze = p.weird = 1;
        p.stretch = .1f; p.holdLen = .01f; p.holdMode = holdPingPong;
        p.partner = cats[5]; p.cat = cats[4]; p.mood = 1;
        p.replyTime = .002f;
        e.setParams (p);
        for (int i = 0; i < 13; ++i)
        {
            e.noteOn (40 + 7 * i, 1);
            render (e, 301, 11);
        }
        e.allNotesOff (false);
        render (e, (int) rate, 257);
        check (e.tele.playhead.load() < 0, "vapautus eri näytetaajuuksilla");
    }
    std::puts ("EngineTest OK");
}
