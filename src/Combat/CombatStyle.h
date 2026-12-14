#pragma once

#include "../Stats/CombatRatings.h"

#include <limits>

enum class CombatStyle
{
    ACCURATE,
    AGGRESSIVE,
    DEFENSIVE
};

inline bool IsValidCombatStyle(CombatStyle style)
{
    return style == CombatStyle::ACCURATE ||
        style == CombatStyle::AGGRESSIVE ||
        style == CombatStyle::DEFENSIVE;
}

// Style bonuses are positive and apply after the base/equipment/effect totals.
inline CombatRatings ApplyCombatStyleBonuses(CombatRatings ratings, CombatStyle style)
{
    const auto addBonus = [](int value, int bonus)
    {
        constexpr int maximum = std::numeric_limits<int>::max();
        return value > maximum - bonus ? maximum : value + bonus;
    };

    if (style == CombatStyle::ACCURATE)
        ratings.attackAccuracy = addBonus(ratings.attackAccuracy, 3);
    else if (style == CombatStyle::AGGRESSIVE)
        ratings.meleeStrength = addBonus(ratings.meleeStrength, 10);
    else if (style == CombatStyle::DEFENSIVE)
        ratings.defence = addBonus(ratings.defence, 3);
    return ratings;
}
