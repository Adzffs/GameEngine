#pragma once

#include <cstddef>
#include <cstdint>

// The original effect generator limits peak to 0.281 of signed PCM full scale.
// Six voices at 0.45 gain therefore retain nominal source-sample headroom.
inline constexpr int MaximumEffectPcmMagnitude = 9207;

inline bool HasBoundedEffectPcmPeak(const std::uint8_t *data, std::size_t bytes)
{
    if (!data || bytes < 2 || bytes % 2 != 0) return false;
    for (std::size_t i = 0; i < bytes; i += 2)
    {
        // Decode S16LE explicitly, without alignment or host-endian assumptions.
        const int encoded = int(data[i]) | (int(data[i + 1]) << 8);
        const int sample = encoded >= 32768 ? encoded - 65536 : encoded;
        if (sample < -MaximumEffectPcmMagnitude || sample > MaximumEffectPcmMagnitude)
            return false;
    }
    return true;
}
