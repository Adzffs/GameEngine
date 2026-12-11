#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string_view>

// The numeric IDs below are durable. New entries may be appended, never reordered.
// No inventory identifiers, body stats or mutable references cross this boundary.
struct CharacterAppearance
{
    enum Field { Skin, Hair, HairColour, Tunic, Trousers, Length, Count };
    static constexpr std::array<int, Count> Sizes{5, 3, 5, 6, 5, 2};
    std::array<int, Count> ids{};

    constexpr bool Valid() const
    {
        for (int i = 0; i < Count; ++i)
            if (ids[i] < 0 || ids[i] >= Sizes[i]) return false;
        return true;
    }
    bool operator==(const CharacterAppearance &) const = default;
};

// Independent, versioned cosmetics for a selected local player. A missing path
// deliberately disables all filesystem operations in temporary sessions.
class AppearanceProfile
{
public:
    explicit AppearanceProfile(std::optional<std::filesystem::path> playerSave = std::nullopt);
    const CharacterAppearance &Current() const { return current; }
    bool Persistent() const { return target.has_value(); }
    bool ReadOnly() const { return !readable; }
    bool Apply(const CharacterAppearance &value);

private:
    std::optional<std::filesystem::path> target;
    CharacterAppearance current;
    bool readable = true;
    bool existed = false;
};
