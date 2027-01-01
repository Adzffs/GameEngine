#pragma once

#include "AudioPcmPeak.h"
#include <array>
#include <cstring>
#include <istream>
#include <vector>

// Only the canonical, uncompressed WAV layout emitted by the pilot generator
// is supported here. This is not a general-purpose WAV importer.
inline std::vector<std::uint8_t> ReadAudioPilotWav(std::istream &input)
{
    std::array<std::uint8_t, 44> header{};
    if (!input.read(reinterpret_cast<char *>(header.data()), header.size())) return {};
    const auto le32 = [&](std::size_t offset)
    {
        return std::uint32_t(header[offset]) | (std::uint32_t(header[offset + 1]) << 8) |
            (std::uint32_t(header[offset + 2]) << 16) | (std::uint32_t(header[offset + 3]) << 24);
    };
    // PCM, mono, 48000 Hz, 96000 bytes/s, 2-byte alignment, signed 16-bit LE.
    constexpr std::array<std::uint8_t, 16> format{
        1, 0, 1, 0, 0x80, 0xbb, 0, 0, 0, 0x77, 1, 0, 2, 0, 16, 0};
    if (std::memcmp(header.data(), "RIFF", 4) != 0 ||
        std::memcmp(header.data() + 8, "WAVEfmt ", 8) != 0 || le32(16) != 16 ||
        std::memcmp(header.data() + 20, format.data(), format.size()) != 0 ||
        std::memcmp(header.data() + 36, "data", 4) != 0) return {};
    const auto bytes = le32(40);
    // Validate before allocation, including before adding the RIFF overhead.
    if (bytes < 2 || bytes > 96000 || bytes % 2 != 0 || le32(4) != bytes + 36) return {};
    std::vector<std::uint8_t> samples(bytes);
    if (!input.read(reinterpret_cast<char *>(samples.data()), bytes)) return {};
    if (input.peek() != std::char_traits<char>::eof() || !input.eof() || input.bad()) return {};
    if (!HasBoundedEffectPcmPeak(samples.data(), samples.size())) return {};
    return samples;
}
