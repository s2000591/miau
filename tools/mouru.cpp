// g++ -std=c++17 -O3 tools/mouru.cpp -o mouru
// ./mouru 2 > pehmea.f32  (48 kHz, lomitettu stereo, float32)
#include "../Source/Engine.h"
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main (int argc, char** argv)
{
    if (argc != 2 || argv[1][0] < '0' || argv[1][0] > '3' || argv[1][1]) return 1;
#ifdef _WIN32
    _setmode (_fileno (stdout), _O_BINARY);
#endif
    const int mode = std::atoi (argv[1]);
    miau::EngineParams p;
    p.type = 1; p.holdMode = miau::holdOnce; p.room = .07f; p.screech = .07f;
    p.fur = .73f; p.breath = .34f; p.variation = p.formTrack = 0;
    p.stretch = 1.02f; p.size = 1.24f; p.tension = .33f; p.vibrato = .15f;
    p.purity = mode == 0 ? 0.f : 1.f;
    p.strain = mode == 3 ? 1.f : mode == 2 ? .55f : 0.f;
    for (int note : {68, 73, 63})
    {
        miau::Engine e;
        e.prepare (48000);
        e.setParams (p);
        e.noteOn (note, .96f);
        for (int j = 0; j < 1200; ++j)
        {
            float l[128] {}, r[128] {}, stereo[256];
            e.render (l, r, 128);
            for (int i = 0; i < 128; ++i)
            {
                stereo[2*i] = l[i];
                stereo[2*i+1] = r[i];
            }
            if (std::fwrite (stereo, sizeof (float), 256, stdout) != 256) return 2;
        }
    }
}
