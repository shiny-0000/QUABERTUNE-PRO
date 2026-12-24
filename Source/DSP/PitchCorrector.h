#pragma once
#include "ScaleMapper.h"
#include <algorithm>

// Turns detected pitch into a smoothed correction, in semitones.
class PitchCorrector
{
public:
    void reset() { correction = held = 0.0f; target = -1; }

    // dt is the time since the previous call, in seconds. amount and humanize are 0..1.
    float process (float hz, int noteMask, float retuneMs, float amount, float humanize, float dt)
    {
        float wanted = 0.0f, timeMs = 30.0f;
        if (hz > 0.0f)
        {
            const float midi = 69.0f + 12.0f * std::log2 (hz / 440.0f);
            const int next = ScaleMapper::nearest (midi, noteMask);
            held = next == target ? held + dt : 0.0f;
            target = next;
            if (target >= 0)
                wanted = ((float) target - midi) * amount;
            // Humanize slows the retune only once a note has been sustained.
            timeMs = retuneMs + humanize * 300.0f * std::min (1.0f, std::max (0.0f, held - 0.1f) * 4.0f);
        }
        else
        {
            target = -1;
            held = 0.0f;
        }
        const float coeff = timeMs <= 0.1f ? 1.0f : 1.0f - std::exp (-dt * 1000.0f / timeMs);
        correction += (wanted - correction) * coeff;
        return correction;
    }

    int targetNote() const { return target; }

private:
    float correction = 0.0f, held = 0.0f;
    int target = -1;
};
