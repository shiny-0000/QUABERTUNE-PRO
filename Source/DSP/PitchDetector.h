#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// YIN pitch detector running on a decimated copy of the input. No allocation after prepare().
class PitchDetector
{
public:
    void prepare (double sampleRate)
    {
        decim = std::max (1, (int) std::lround (sampleRate / 24000.0));
        rate = sampleRate / decim;
        ring.assign ((size_t) (rate * 0.06) + 8, 0.0f);
        frame = ring;
        diff = ring;
        write = count = accumCount = 0;
        accum = hz = 0.0f;
    }

    // Returns true each time a new estimate is ready. frequency() is 0 when unvoiced.
    bool push (float x, float minHz)
    {
        accum += x;
        if (++accumCount < decim) return false;
        ring[(size_t) write] = accum / (float) decim;
        write = (write + 1) % (int) ring.size();
        accum = 0.0f;
        accumCount = 0;
        if (++count < (int) (rate * 0.005)) return false;
        count = 0;
        analyse (minHz);
        return true;
    }

    float frequency() const { return hz; }

private:
    void analyse (float minHz)
    {
        const int maxLag = (int) (rate / minHz);
        const int window = maxLag + maxLag / 4;
        const int total = window + maxLag;
        const int size = (int) ring.size();
        if (total > size) return;

        float energy = 0.0f;
        for (int i = 0; i < total; ++i)
        {
            frame[(size_t) i] = ring[(size_t) ((write - total + i + size) % size)];
            energy += frame[(size_t) i] * frame[(size_t) i];
        }
        hz = 0.0f;
        if (energy / (float) total < 1.0e-6f) return; // below about -60 dBFS

        const int minLag = std::max (2, (int) (rate / 1100.0));
        float running = 0.0f;
        diff[0] = 1.0f;
        for (int lag = 1; lag <= maxLag; ++lag)
        {
            float sum = 0.0f;
            for (int i = 0; i < window; ++i)
            {
                const float d = frame[(size_t) i] - frame[(size_t) (i + lag)];
                sum += d * d;
            }
            running += sum;
            diff[(size_t) lag] = running > 0.0f ? sum * (float) lag / running : 1.0f;
        }

        for (int lag = minLag; lag < maxLag; ++lag)
        {
            if (diff[(size_t) lag] >= 0.15f) continue;
            while (lag + 1 < maxLag && diff[(size_t) lag + 1] < diff[(size_t) lag]) ++lag;
            const float a = diff[(size_t) lag - 1], b = diff[(size_t) lag], c = diff[(size_t) lag + 1];
            const float den = a - 2.0f * b + c;
            const float offset = std::abs (den) > 1.0e-9f ? 0.5f * (a - c) / den : 0.0f;
            hz = (float) (rate / ((float) lag + offset));
            return;
        }
    }

    std::vector<float> ring, frame, diff;
    double rate = 24000.0;
    int decim = 2, write = 0, count = 0, accumCount = 0;
    float accum = 0.0f, hz = 0.0f;
};
