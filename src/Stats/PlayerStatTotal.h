#pragma once

#include "StatType.h"

#include <algorithm>
#include <limits>

// Inputs are bounded by one int base, at most eight equipment slots and
// at most three active effect types. Do not pass arbitrary wide integers.
inline int CalculatePlayerStatTotal(StatType stat, int base,
                                    long long equipment, long long effects)
{
    static_assert(std::numeric_limits<long long>::digits >=
                  std::numeric_limits<int>::digits + 4);
    if (stat != StatType::ATTACK_ACCURACY && stat != StatType::MELEE_STRENGTH &&
        stat != StatType::DEFENCE && stat != StatType::MAX_HEALTH)
        return 0;
    const long long minimum = stat == StatType::MAX_HEALTH ? 1 : 0;
    return static_cast<int>(std::clamp(static_cast<long long>(base) + equipment + effects,
        minimum, static_cast<long long>(std::numeric_limits<int>::max())));
}
