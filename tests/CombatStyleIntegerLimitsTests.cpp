#include "Combat/CombatStyle.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>

int main()
{
    constexpr int hi = std::numeric_limits<int>::max();
    constexpr int lo = std::numeric_limits<int>::min();
    constexpr std::array<int, 13> values{
        lo, -1, 0, 1, 100, hi - 11, hi - 10, hi - 9,
        hi - 4, hi - 3, hi - 2, hi - 1, hi};
    constexpr std::array<CombatStyle, 4> styles{
        CombatStyle::ACCURATE, CombatStyle::AGGRESSIVE,
        CombatStyle::DEFENSIVE, static_cast<CombatStyle>(99)};
    const auto expected = [=](int value, int bonus)
    {
        return static_cast<int>(std::min(static_cast<long long>(hi),
                                         static_cast<long long>(value) + bonus));
    };
    int scenarios = 0;
    for (int accuracy : values)
    for (int strength : values)
    for (int defence : values)
    for (CombatStyle style : styles)
    {
        const CombatRatings input{accuracy, strength, defence, hi};
        const auto result = ApplyCombatStyleBonuses(input, style);
        if (result.attackAccuracy != expected(accuracy, style == CombatStyle::ACCURATE ? 3 : 0) ||
            result.meleeStrength != expected(strength, style == CombatStyle::AGGRESSIVE ? 10 : 0) ||
            result.defence != expected(defence, style == CombatStyle::DEFENSIVE ? 3 : 0) ||
            result.maximumHealth != input.maximumHealth)
        {
            std::cerr << "Incorrect style rating at scenario " << scenarios << '\n';
            return EXIT_FAILURE;
        }
        ++scenarios;
    }
    std::cout << scenarios << " style scenarios passed\n";
    return EXIT_SUCCESS;
}
