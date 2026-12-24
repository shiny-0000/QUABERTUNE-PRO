#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Pitch-synchronous overlap-add shifter with a fixed latency. Grain spacing sets the pitch;
// grain read speed sets the formants. No allocation after prepare().
class PitchShifter
{
public:
    void prepare (double sampleRate)
    {
        size_t size = 1;
        while (size < (size_t) (sampleRate * 0.25)) size <<= 1;
        ring.assign (size, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        for (auto& g : grains) g.active = false;
        now = 0;
        nextMark = analysisMark = 0.0;
    }

    void setLatency (int samples) { latency = samples; }

    // period is in samples. formant: 1 keeps the voice's formants, 0 lets them follow the pitch.
    float process (float input, double period, bool voiced, double ratio, double formant)
    {
        ring[(size_t) now & (ring.size() - 1)] = input;

        if ((double) now >= nextMark - period)
        {
            const double wanted = nextMark - latency;
            if (voiced)
                analysisMark += period * std::round ((wanted - analysisMark) / period);
            else
                analysisMark = wanted;

            for (auto& g : grains)
                if (! g.active)
                {
                    g = { true, nextMark, analysisMark, period, ratio + (1.0 - ratio) * formant };
                    break;
                }
            nextMark += period / ratio;
        }

        float sum = 0.0f, weight = 0.0f;
        for (auto& g : grains)
        {
            if (! g.active) continue;
            const double n = (double) now - g.centre;
            if (n >= g.half) { g.active = false; continue; }
            if (n <= -g.half) continue;
            const float w = 0.5f + 0.5f * (float) std::cos (3.14159265358979 * n / g.half);
            sum += w * read (std::min (g.source + n * g.rate, (double) now));
            weight += w;
        }
        ++now;
        return sum / std::max (weight, 0.5f);
    }

private:
    float read (double position) const
    {
        if (position < 0.0) return 0.0f;
        const auto i = (size_t) position;
        const float frac = (float) (position - (double) i);
        const float a = ring[i & (ring.size() - 1)], b = ring[(i + 1) & (ring.size() - 1)];
        return frac > 0.0f ? a + (b - a) * frac : a;
    }

    struct Grain { bool active; double centre, source, half, rate; };
    std::array<Grain, 8> grains {};
    std::vector<float> ring;
    long long now = 0;
    double nextMark = 0.0, analysisMark = 0.0;
    int latency = 1024;
};
