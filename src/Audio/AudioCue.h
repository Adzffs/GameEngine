#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

enum class AudioCue : std::size_t
{
    WOOD_IMPACT, STONE_IMPACT, SWING, HEAVY_SWING, HIT, BLOCK, MISS,
    GATHER, CRAFT, EQUIP, INVENTORY, EAT, COUNT
};

inline constexpr int MaximumAudioCueVariants = 2;

struct AudioCueDefinition
{
    const char *file;
    int variants;
    int minimumIntervalMs;
};

inline constexpr std::array<AudioCueDefinition, static_cast<std::size_t>(AudioCue::COUNT)> AudioCues{{
    {"wood", 2, 250}, {"stone", 2, 250}, {"swing", 1, 100},
    {"heavy-swing", 1, 100}, {"hit", 2, 100}, {"block", 1, 100},
    {"miss", 1, 100}, {"gather", 1, 180}, {"craft", 1, 120},
    {"equip", 1, 100}, {"inventory", 1, 90}, {"eat", 1, 150}
}};

constexpr bool HasValidAudioCueBounds(const AudioCueDefinition &cue)
{
    return cue.variants >= 1 && cue.variants <= MaximumAudioCueVariants &&
        cue.minimumIntervalMs > 0;
}

static_assert(std::all_of(AudioCues.begin(), AudioCues.end(), HasValidAudioCueBounds),
    "Audio cue variants must fit playback storage and cooldowns must be positive");

class AudioSettings
{
public:
    int GetEffectsVolume() const { return effectsVolume; }
    void SetEffectsVolume(int percent) { effectsVolume = std::clamp(percent, 0, 100); }
    bool IsMuted() const { return muted; }
    void ToggleMute() { muted = !muted; }
    float GetGain() const { return muted ? 0.0f : effectsVolume / 100.0f; }

private:
    int effectsVolume = 65;
    bool muted = false;
};
