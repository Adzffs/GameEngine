#include "Stats/StatBlock.h"
#include "StatusEffect/StatusEffectManager.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace
{
    constexpr int hi = std::numeric_limits<int>::max();
    constexpr int lo = std::numeric_limits<int>::min();
    int checks = 0;

    void Check(bool condition, std::string_view message)
    {
        ++checks;
        if (!condition)
        {
            std::cerr << message << '\n';
            std::exit(EXIT_FAILURE);
        }
    }

    int Expected(long long value)
    {
        return static_cast<int>(std::clamp(value, static_cast<long long>(lo),
                                          static_cast<long long>(hi)));
    }

    void CheckStats()
    {
        constexpr std::array<int, 7> inputs{lo, lo + 1, -1, 0, 1, hi - 1, hi};
        for (int a : inputs)
        {
            for (int b : inputs)
            {
                StatBlock left, right;
                left.Set(StatType::ATTACK_ACCURACY, a);
                right.Set(StatType::ATTACK_ACCURACY, b);
                left.Set(StatType::DEFENCE, 17);
                const int expected = Expected(static_cast<long long>(a) + b);
                const auto sum = left + right;
                Check(sum.Get(StatType::ATTACK_ACCURACY) == expected, "Block addition");
                Check(left.Get(StatType::ATTACK_ACCURACY) == a &&
                      right.Get(StatType::ATTACK_ACCURACY) == b, "Operands unchanged");
                left.Add(StatType::ATTACK_ACCURACY, b);
                Check(left.Get(StatType::ATTACK_ACCURACY) == expected &&
                      left.Get(StatType::DEFENCE) == 17, "Single stat addition");
            }
        }
        StatBlock self;
        self.Set(StatType::MAX_HEALTH, hi);
        self.Set(StatType::MELEE_STRENGTH, lo);
        self += self;
        Check(self.Get(StatType::MAX_HEALTH) == hi &&
              self.Get(StatType::MELEE_STRENGTH) == lo, "Self addition");
        self.Add(StatType::COUNT, hi);
        self.Add(static_cast<StatType>(-1), lo);
        Check(self.Get(StatType::COUNT) == 0 && self.Get(StatType::MAX_HEALTH) == hi,
              "Invalid stat ignored");
    }

    void CheckEffects()
    {
        constexpr std::array<StatusEffectType, 3> types{
            StatusEffectType::COMBAT_BOOST, StatusEffectType::COMBAT_REDUCTION,
            StatusEffectType::MAX_HEALTH_BOOST};
        constexpr std::array<int, 5> inputs{lo, -1, 0, 1, hi};
        for (int a : inputs)
        for (int b : inputs)
        for (int c : inputs)
        {
            // Nonzero defence keeps definitions valid even when other modifiers are zero.
            const std::array<StatusEffectModifiers, 3> modifiers{{
                {a, c, 1, b}, {b, a, 1, c}, {c, b, 1, a}}};
            const int expected = Expected(static_cast<long long>(a) + b + c);
            std::array<int, 3> order{0, 1, 2};
            do
            {
                StatusEffectManager manager;
                for (int i : order)
                    Check(manager.Apply({types[i], 2, modifiers[i]}, 0), "Apply effect");
                const auto wide = manager.GetWideCombinedModifiers();
                const long long raw = static_cast<long long>(a) + b + c;
                Check(wide.meleeAccuracy == raw && wide.meleeStrength == raw &&
                      wide.maximumHealth == raw && wide.meleeDefence == 3,
                      "Wide effect sum retains cancellation inputs");
                const auto combined = manager.GetCombinedModifiers();
                Check(combined.meleeAccuracy == expected && combined.meleeStrength == expected &&
                      combined.maximumHealth == expected && combined.meleeDefence == 3,
                      "Combined effect sum independent of order");
                Check(manager.Apply({types[0], 1, modifiers[0]}, 0) &&
                      manager.GetActiveEffects().size() == 3, "Refresh does not duplicate");
                Check(manager.Tick(1), "Refreshed effect expires");
                const auto remaining = manager.GetCombinedModifiers();
                Check(remaining.meleeAccuracy == Expected(static_cast<long long>(b) + c) &&
                      remaining.meleeDefence == 2, "Remaining effects recomputed");
                Check(manager.Tick(2) && manager.GetCombinedModifiers().meleeAccuracy == 0,
                      "All effects expire");
            } while (std::next_permutation(order.begin(), order.end()));
        }
    }
}

int main(int argc, char **argv)
{
    if (argc == 1 || std::string_view(argv[1]) == "stats") CheckStats();
    if (argc == 1 || std::string_view(argv[1]) == "effects") CheckEffects();
    std::cout << checks << " checks passed\n";
    return checks == 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
