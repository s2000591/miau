#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace miau
{
// Äänitteestä jäävät normalisoidut ohjauskäyrät ja kesto. Ei polkua eikä PCM:ää.
struct Imprint
{
    static constexpr int count = 48;
    using Curve = std::array<float, count>;
    Curve pitch {}, energy {};
    float duration = 0;
    static constexpr int harmonics = 10;
    std::array<Curve, harmonics> partial {};
    Curve air {};
    bool hasTone = false;
    bool valid() const { return duration > 0; }

    static float at (const Curve& c, float phase)
    {
        const float u = std::clamp (phase, 0.0f, 1.0f) * (count - 1);
        const size_t i = std::min ((size_t) u, (size_t) count - 2);
        return c[i] + (u - (float) i) * (c[i + 1] - c[i]);
    }
};

namespace analysis
{
// YIN: normalisoitu erotusfunktio ja ensimmäinen riittävän syvä minimi.
// 12 kHz / 10..100 näytettä = 120..1200 Hz. Nolla merkitsee soinnitonta.
inline float fundamental (const float* x)
{
    float diff[102] {};
    float sum = 0;
    for (int lag = 1; lag <= 101; ++lag)
    {
        float s = 0;
        for (int i = 0; i < 300; ++i)
        {
            const float d = x[i] - x[i + lag];
            s += d * d;
        }
        sum += s;
        diff[lag] = sum > 1e-12f ? s * (float) lag / sum : 1;
    }
    for (int i = 10; i <= 100; ++i)
        if (diff[i] < .22f && diff[i] < diff[i - 1] && diff[i] <= diff[i + 1])
        {
            const float denom = 2 * (diff[i - 1] + diff[i + 1] - 2 * diff[i]);
            const float dx = (diff[i - 1] - diff[i + 1]) / std::max (denom, 1e-8f);
            return 12000.0f / ((float) i + dx);
        }
    return 0;
}

// Mittaa paikalliset osasävelet alkuperäisellä näytetaajuudella.
// Kapea kolmen taajuuden mittaus sietää pientä perussävelen huojuntaa.
// Vain suhteelliset voimakkuudet jäävät talteen. Vaihe on synteesin oma.
inline void measureTone (Imprint& out, size_t i, const float* data, int length,
                         double rate, double time, double f0)
{
    const int n = (int) (.026 * rate);
    const int offset = std::clamp ((int) (time * rate) - n / 2, 0, length - n);
    constexpr double turn = 6.283185307179586;
    const auto* x = data + offset;
    std::vector<double> window ((size_t) n);
    const int lag = std::max (1, (int) std::round (rate / f0));
    double diff = 0, power = 0;
    for (int j = 0; j < n; ++j)
    {
        const double w = .5 - .5 * std::cos (turn * j / (n - 1));
        window[(size_t) j] = x[j] * w;
        if (j >= lag)
        {
            const double a = x[j], b = x[j - lag];
            diff += w * (a - b) * (a - b);
            power += w * (a * a + b * b);
        }
    }
    out.air[i] = (float) std::clamp (diff / (power + 1.e-12), 0., 1.);
    double total = 0;
    for (int k = 0; k < Imprint::harmonics; ++k)
    {
        const double center = f0 * (k + 1);
        if (center > std::min (rate * .48, 7600.)) break;
        double band = 0;
        for (int side : { -1, 0, 1 })
        {
            const double theta = turn * (center + side * std::min (.23 * f0, 40.)) / rate;
            const double c = std::cos (theta), s = std::sin (theta);
            double u = 1, v = 0, re = 0, im = 0;
            for (double y : window)
            {
                re += y * u;
                im += y * v;
                const double t = u * c - v * s;
                v = u * s + v * c;
                u = t;
            }
            band += re * re + im * im;
        }
        total += band;
        out.partial[(size_t) k][i] = (float) std::sqrt (band);
    }
    const float norm = (float) (1. / std::sqrt (total + 1.e-16));
    for (auto& level : out.partial) level[i] *= norm;
}

// Ainoastaan tiedoston tuonnissa. Lyhyt monoääni, vähintään 80 ms, enintään 8 s.
inline Imprint analyse (const float* data, int length, double rate)
{
    if (! data || ! (rate >= 8000 && rate <= 192000) || length < .08 * rate || length > 8 * rate) return {};
    // Osasävelanalyysi lukee myös alinäytteistyksessä keskiarvoistettavat
    // arvot sellaisinaan. Hylkää viallinen liukulukudata ennen molempia.
    for (int j = 0; j < length; ++j)
        if (! std::isfinite (data[j]) || std::abs (data[j]) > 32) return {};
    const int n = (int) (12000.0 * length / rate);
    std::vector<float> x ((size_t) n);
    float dc = 0, peak = 0;
    for (int i = 0; i < n; ++i)
    {
        // Keskiarvoistetaan alinäytteistyksessä ja poistetaan hidas ajautuma.
        const int from = (int) (i * rate / 12000);
        const int to = std::min (length, std::max (from + 1, (int) ((i + 1) * rate / 12000)));
        float sample = 0;
        for (int j = from; j < to; ++j) sample += data[j];
        sample /= (float) (to - from);
        dc += .034f * (sample - dc);
        x[(size_t) i] = sample - dc;
        peak = std::max (peak, std::abs (sample - dc));
    }
    if (peak < 1e-6f) return {};
    std::vector<float> power, hz, voiced;
    float loudest = 0;
    for (int start = 0; start + 401 <= n; start += 120)
    {
        const auto* frame = x.data() + start;
        float energy = 0;
        for (int j = 0; j < 400; ++j) energy += frame[j] * frame[j];
        loudest = std::max (loudest, energy);
        power.push_back (energy);
    }
    size_t first = power.size(), last = 0;
    for (size_t i = 0; i < power.size(); ++i)
    {
        const float f = power[i] > .006f * loudest ? fundamental (x.data() + i * 120) : 0;
        hz.push_back (f);
        if (f > 0)
        {
            first = std::min (first, i);
            last = i;
            voiced.push_back (f);
        }
    }
    if (voiced.size() < 5 || 5 * voiced.size() < last - first + 1) return {};
    std::sort (voiced.begin(), voiced.end());
    const float ref = voiced[voiced.size() / 2];
    // Alisävel voi viedä estimaatin oktaavin sivuun. Suosi kissan
    // keskirekisteriä, jos havainto on yli 9 puolisävelaskelen päässä.
    for (float& f : hz)
        if (f > 0)
        {
            while (f < ref * .5946f) f *= 2;
            while (f > ref * 1.6818f) f *= .5f;
        }
    // Täytetään soinnittomat välit viereisillä arvoilla. Ne säilyvät hiljaisina.
    for (size_t i = first + 1; i <= last; ++i)
        if (hz[i] > 0)
        {
            size_t j = i - 1;
            while (j > first && hz[j] <= 0) --j;
            for (size_t k = j + 1; k < i; ++k)
                hz[k] = hz[j] + (hz[i] - hz[j]) * (float) (k - j) / (float) (i - j);
        }
    Imprint out;
    out.duration = .034f + .01f * (float) (last - first);
    for (size_t i = 0; i < Imprint::count; ++i)
    {
        const size_t j = first + (i * (last - first) + 23) / (Imprint::count - 1);
        const size_t lo = j == first ? j : j - 1, hi = j == last ? j : j + 1;
        const float median = std::clamp (hz[j], std::min (hz[lo], hz[hi]), std::max (hz[lo], hz[hi]));
        measureTone (out, i, data, length, rate, .01 * (double) j + .01667, hz[j]);
        out.pitch[i] = std::clamp (12 * std::log2 (median / ref), -12.0f, 12.0f);
        out.energy[i] = std::sqrt ((power[lo] + 2 * power[j] + power[hi]) / (4 * loudest));
    }
    out.hasTone = true;
    out.energy.front() = out.energy.back() = 0;
    return out;
}
} // namespace analysis
} // namespace miau
