#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace miau
{
// Äänitteestä jää kaksi normalisoitua käyrää ja kesto. Ei polkua eikä PCM:ää.
struct Imprint
{
    static constexpr int count = 48;
    using Curve = std::array<float, count>;
    Curve pitch {}, energy {};
    float duration = 0;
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

// Ainoastaan tiedoston tuonnissa. Lyhyt monoääni, vähintään 80 ms, enintään 8 s.
inline Imprint analyse (const float* data, int length, double rate)
{
    if (! data || ! (rate >= 8000 && rate <= 192000) || length < .08 * rate || length > 8 * rate) return {};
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
        if (! std::isfinite (sample) || std::abs (sample) > 32) return {};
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
        out.pitch[i] = std::clamp (12 * std::log2 (median / ref), -12.0f, 12.0f);
        out.energy[i] = std::sqrt ((power[lo] + 2 * power[j] + power[hi]) / (4 * loudest));
    }
    out.energy.front() = out.energy.back() = 0;
    return out;
}
} // namespace analysis
} // namespace miau
