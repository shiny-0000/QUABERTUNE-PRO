#pragma once
#include <cmath>

// Keys, scales and nearest-note mapping. A note mask has bit n set when pitch class n is allowed.
namespace ScaleMapper
{
    inline constexpr const char* noteNames[12] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    inline constexpr const char* scaleNames[] { "Major", "Minor", "Chromatic", "Harmonic Minor", "Melodic Minor",
                                                "Major Pentatonic", "Minor Pentatonic", "Blues", "Dorian", "Mixolydian" };
    inline constexpr int scaleMasks[] { 0xAB5, 0x5AD, 0xFFF, 0x9AD, 0xAAD, 0x295, 0x4A9, 0x4E9, 0x6AD, 0x6B5 };

    inline int mask (int key, int scale)
    {
        const int m = scaleMasks[scale];
        return ((m << key) | (m >> (12 - key))) & 0xFFF;
    }

    // Nearest allowed MIDI note, or -1 if every note is switched off.
    inline int nearest (float midi, int noteMask)
    {
        int best = -1;
        float bestDistance = 100.0f;
        const int centre = (int) std::lround (midi);
        for (int n = centre - 12; n <= centre + 12; ++n)
        {
            const float distance = std::abs ((float) n - midi);
            if ((noteMask & (1 << ((n + 120) % 12))) != 0 && distance < bestDistance)
            {
                best = n;
                bestDistance = distance;
            }
        }
        return best;
    }
}
