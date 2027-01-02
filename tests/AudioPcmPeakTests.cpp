#include "../src/Audio/AudioPcmPeak.h"
#include "../src/Audio/AudioCue.h"
#include "../src/Audio/AudioPilotWav.h"
#include <sstream>
#include <array>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>

static_assert(HasValidAudioCueBounds({"test", 1, 1}));
static_assert(HasValidAudioCueBounds({"test", MaximumAudioCueVariants, 250}));
static_assert(!HasValidAudioCueBounds({"test", 0, 250}));
static_assert(!HasValidAudioCueBounds({"test", -1, 250}));
static_assert(!HasValidAudioCueBounds({"test", MaximumAudioCueVariants + 1, 250}));
static_assert(!HasValidAudioCueBounds({"test", 1, 0}));
static_assert(!HasValidAudioCueBounds({"test", 1, -1}));

// Exercise the exact bounded reader used by runtime playback without SDL.
static int TestPilotWav()
{
    auto makeWav = [](std::uint32_t bytes)
    {
        std::string wav(44 + bytes, '\0');
        wav.replace(0, 4, "RIFF");
        wav.replace(8, 8, "WAVEfmt ");
        wav.replace(36, 4, "data");
        auto put32 = [&](std::size_t offset, std::uint32_t value)
        {
            for (unsigned i = 0; i < 4; ++i)
                wav[offset + i] = static_cast<char>((value >> (8 * i)) & 255);
        };
        put32(4, bytes + 36);
        put32(16, 16);
        wav[20] = 1; wav[22] = 1;
        put32(24, 48000); put32(28, 96000);
        wav[32] = 2; wav[34] = 16;
        put32(40, bytes);
        return wav;
    };
    int checks = 0;
    auto expect = [&](const std::string &wav, std::size_t expected)
    {
        ++checks;
        std::istringstream stream(wav, std::ios::binary);
        if (ReadAudioPilotWav(stream).size() == expected) return true;
        std::cerr << "Incorrect WAV decision at check " << checks << '\n';
        return false;
    };
    const auto valid = makeWav(4);
    if (!expect(valid, 4) || !expect(makeWav(2), 2) || !expect(makeWav(96000), 96000) ||
        !expect(makeWav(0), 0) || !expect(makeWav(3), 0) || !expect(makeWav(96002), 0) ||
        !expect(valid + 'x', 0)) return 1;
    for (std::size_t i = 0; i < valid.size(); ++i)
        if (!expect(valid.substr(0, i), 0)) return 1;
    for (std::size_t i = 0; i < 44; ++i)
    {
        auto malformed = valid;
        malformed[i] ^= 1;
        if (!expect(malformed, 0)) return 1;
    }
    auto giant = valid;
    for (std::size_t i = 40; i < 44; ++i) giant[i] = static_cast<char>(0xff);
    if (!expect(giant, 0)) return 1;
    auto loud = valid;
    loud[44] = static_cast<char>(0xff); loud[45] = 0x7f;
    if (!expect(loud, 0)) return 1;
    auto encoded = valid;
    encoded[44] = 0x34; encoded[45] = 0x12;
    encoded[46] = static_cast<char>(0xcc); encoded[47] = static_cast<char>(0xed);
    std::istringstream stream(encoded, std::ios::binary);
    if (ReadAudioPilotWav(stream) != std::vector<std::uint8_t>{0x34, 0x12, 0xcc, 0xed}) return 1;
    std::cout << checks + 1 << " canonical WAV checks passed\n";
    return 0;
}

// Use the runtime reader on every authored cue variant, even in SDL-free builds.
static int TestShippedPilotWavs(const std::filesystem::path &directory)
{
    std::size_t checked = 0;
    for (const auto &cue : AudioCues)
    {
        for (int variant = 1; variant <= cue.variants; ++variant)
        {
            const auto file = directory /
                (std::string(cue.file) + "-" + std::to_string(variant) + ".wav");
            std::error_code error;
            if (!std::filesystem::is_regular_file(file, error) || error)
            {
                std::cerr << "Missing or nonregular audio pilot file: " << file << '\n';
                return 1;
            }
            std::ifstream stream(file, std::ios::binary);
            if (ReadAudioPilotWav(stream).empty())
            {
                std::cerr << "Invalid audio pilot file: " << file << '\n';
                return 1;
            }
            ++checked;
        }
    }
    std::cout << checked << " shipped audio pilot files passed runtime PCM validation\n";
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 2)
    {
        std::cerr << "Usage: AudioPcmPeakTests [audio-pilot-directory]\n";
        return 1;
    }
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
    if (TestPilotWav() != 0) return 1;
    return argc == 2 ? TestShippedPilotWavs(argv[1]) : 0;
}
