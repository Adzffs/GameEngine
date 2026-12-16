#pragma once

#include "CharacterHeldItems.h"
#include <SDL3/SDL.h>
#include <array>
#include <filesystem>
#include <memory>
#include <optional>

// Source layers stay immutable. The preview and live actor share them, but
// have independent motion clocks and caches of their current appearance.
class CharacterFitPreview
{
public:
    CharacterFitPreview(SDL_Renderer *renderer, const std::filesystem::path &pilotRoot,
        bool kneePants, bool nativeSize, bool switchable = false);
    CharacterFitPreview(const CharacterFitPreview &source, float displayScale);
    CharacterFitPreview(CharacterFitPreview &&) noexcept = default;
    CharacterFitPreview &operator=(CharacterFitPreview &&) noexcept = default;
    bool ToggleTrousers();
    bool WearsKneePants() const { return look.ids[CharacterAppearance::Length] != 0; }
    const CharacterAppearance &Appearance() const { return look; }
    void Dress(const CharacterAppearance &appearance);
    // South-facing town residents share the player's layers, never the player's motion or profile.
    bool DrawResident(float footX, float footY, const CharacterAppearance &look, Uint64 tick);
    void Adopt(CharacterFitPreview &preview) noexcept;
    static bool SupportsFacing(int facing);
    void Draw(float groundX, float groundY, const CharacterPose &pose, float travelled, Uint64 tick);
    void ResetMotion();
    SDL_FRect OcclusionBounds(float groundX, float groundY, int facing) const;

private:
    struct Source;
    struct Painted
    {
        std::shared_ptr<SDL_Texture> texture;
        CharacterCell standing;
    };
    std::shared_ptr<Source> source;
    std::shared_ptr<const Painted> PaintDirection(int facing, const CharacterAppearance &appearance);
    std::array<std::shared_ptr<const Painted>, CharacterFit::ByFacing.size()> layers{};
    CharacterAppearance look;
    float scale;
    bool canSwitchTrousers;
    float walkDistance = 0.0f;
    Uint64 idleStart = 0;
    bool wasWalking = false;
    bool started = false;
};
