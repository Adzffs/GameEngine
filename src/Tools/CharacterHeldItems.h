#pragma once

#include "CharacterEquipmentBindings.h"
#include "CharacterFitBindings.h"
#include "Player/CharacterAppearance.h"
#include <SDL3/SDL.h>
#include <filesystem>
#include <memory>
#include <optional>

enum class CharacterAction { Carry, Chop, Mine, Melee };

struct CharacterPose
{
    int facing;
    ItemType mainHand, offHand;
    CharacterAction action = CharacterAction::Carry;
    int phase = 0;
    int transition = 0;
    bool operator==(const CharacterPose &) const = default;
};

using CharacterCell = std::array<Uint32, CharacterFit::CellWidth * CharacterFit::CellHeight>;

class CharacterHeldItems
{
public:
    CharacterHeldItems(SDL_Renderer *renderer, const std::filesystem::path &root);
    void Draw(const CharacterPose &pose, int column, const SDL_FRect &cell,
        SDL_Texture *outfit, const CharacterCell &standing, const CharacterAppearance &look);

private:
    struct DestroyTexture { void operator()(SDL_Texture *texture) const { SDL_DestroyTexture(texture); } };
    SDL_Renderer *renderer;
    std::array<std::unique_ptr<SDL_Texture, DestroyTexture>, 4> inks;
    std::array<unsigned, CharacterEquipment::Rows * CharacterEquipment::Columns> metalStops{};
    std::unique_ptr<SDL_Texture, DestroyTexture> actionBody;
    std::optional<CharacterPose> lastPose;
    CharacterAppearance lastLook;
};
