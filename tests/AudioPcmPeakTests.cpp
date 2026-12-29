#include "../src/Audio/AudioPcmPeak.h"
#include "../src/Audio/AudioCue.h"
#include <array>
#include <iostream>

static_assert(HasValidAudioCueBounds({"test", 1, 1}));
static_assert(HasValidAudioCueBounds({"test", MaximumAudioCueVariants, 250}));
static_assert(!HasValidAudioCueBounds({"test", 0, 250}));
static_assert(!HasValidAudioCueBounds({"test", -1, 250}));
static_assert(!HasValidAudioCueBounds({"test", MaximumAudioCueVariants + 1, 250}));
static_assert(!HasValidAudioCueBounds({"test", 1, 0}));
static_assert(!HasValidAudioCueBounds({"test", 1, -1}));

int main()
{
    // Exhaust every possible signed 16-bit encoding, including -32768.
    for (int sample = -32768; sample <= 32767; ++sample)
    {
        const auto encoded = static_cast<std::uint16_t>(sample);
        const std::array<std::uint8_t, 2> bytes{
            static_cast<std::uint8_t>(encoded), static_cast<std::uint8_t>(encoded >> 8)};
        const bool expected = sample >= -9207 && sample <= 9207;
        if (HasBoundedEffectPcmPeak(bytes.data(), bytes.size()) != expected)
        {
            std::cerr << "Incorrect peak decision for " << sample << '\n';
            return 1;
        }
    }
    const std::array<std::uint8_t, 5> mixed{0, 0, 0xff, 0x7f, 0};
    if (HasBoundedEffectPcmPeak(nullptr, 2) ||
        HasBoundedEffectPcmPeak(mixed.data(), 0) ||
        HasBoundedEffectPcmPeak(mixed.data(), 1) ||
        HasBoundedEffectPcmPeak(mixed.data(), 4) ||
        HasBoundedEffectPcmPeak(mixed.data(), 5) ||
        !HasBoundedEffectPcmPeak(mixed.data(), 2))
        return 1;
    std::cout << "65536 sample encodings and 6 buffer checks passed\n";
}
