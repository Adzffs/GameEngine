#include "Skills/Skill.h"
#include "Skills/SkillSet.h"
#include "Stats/HealthPool.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <initializer_list>

namespace
{
    int checks = 0;

    void Check(bool condition, const char *message)
    {
        ++checks;
        if (!condition)
        {
            std::cerr << message << '\n';
            std::exit(EXIT_FAILURE);
        }
    }
}

int main()
{
    constexpr int limit = std::numeric_limits<int>::max();
    constexpr int minimum = std::numeric_limits<int>::min();

    SkillSet skillSet;
    for (const SkillType type : {SkillType::NONE, static_cast<SkillType>(-1),
                                 static_cast<SkillType>(limit)})
    {
        for (const int amount : {0, minimum, 83, limit})
        {
            skillSet.AddXP(type, amount);
            bool absent = false;
            try { (void)skillSet.GetSkill(type); }
            catch (const std::out_of_range &) { absent = true; }
            Check(absent, "Invalid skill award must not create a skill");
        }
    }
    for (const SkillType type : {SkillType::ATTACK, SkillType::DEFENCE,
                                 SkillType::WOODCUTTING, SkillType::MINING,
                                 SkillType::SMITHING})
    {
        Check(skillSet.GetSkill(type).GetXP() == 0, "Invalid awards preserve known skills");
        skillSet.AddXP(type, 83);
        Check(skillSet.GetSkill(type).GetXP() == 83 && skillSet.GetSkill(type).GetLevel() == 2,
              "Valid skill award still applies");
        skillSet.AddXP(type, limit);
        Check(skillSet.GetSkill(type).GetXP() == limit && skillSet.GetSkill(type).GetLevel() == 99,
              "Valid skill XP still saturates");
    }

    Skill ordinary;
    Check(ordinary.GetXP() == 0 && ordinary.GetLevel() == 1, "Initial skill");
    ordinary.AddXP(82);
    Check(ordinary.GetLevel() == 1, "Below level two");
    ordinary.AddXP(1);
    Check(ordinary.GetXP() == 83 && ordinary.GetLevel() == 2, "Level two threshold");
    ordinary.AddXP(0);
    ordinary.AddXP(minimum);
    Check(ordinary.GetXP() == 83 && ordinary.GetLevel() == 2, "Ignore nonpositive XP");

    Skill nearLimit;
    nearLimit.AddXP(limit - 1);
    Check(nearLimit.GetXP() == limit - 1 && nearLimit.GetLevel() == 99, "Retain large XP");
    nearLimit.AddXP(1);
    Check(nearLimit.GetXP() == limit, "Exact XP limit");
    nearLimit.AddXP(1);
    Check(nearLimit.GetXP() == limit && nearLimit.GetLevel() == 99, "Saturate XP");
    nearLimit.AddXP(limit);
    Check(nearLimit.GetXP() == limit && nearLimit.GetXPForNextLevel() == limit, "Repeat award at cap");

    Skill restored;
    restored.AddXP(limit); // Same reconstruction operation as PlayerSaveState.
    Check(restored.GetXP() == limit && restored.GetLevel() == 99, "Restore maximum XP");
    restored.AddXP(10);
    Check(restored.GetXP() == limit, "Ordinary award after reconstruction");

    HealthPool health(20);
    Check(health.ApplyDamage(7) == 7 && health.GetCurrentHealth() == 13, "Ordinary damage");
    health.Heal(3);
    Check(health.GetCurrentHealth() == 16, "Ordinary healing");
    health.Heal(limit);
    Check(health.GetCurrentHealth() == 20 && health.IsAlive(), "Huge heal with ordinary maximum");
    health.Heal(0);
    health.Heal(minimum);
    Check(health.GetCurrentHealth() == 20, "Ignore nonpositive heals");

    HealthPool large(limit);
    large.ApplyDamage(2);
    large.Heal(1);
    Check(large.GetCurrentHealth() == limit - 1, "Below health cap");
    large.Heal(1);
    Check(large.GetCurrentHealth() == limit, "Exact health cap");
    large.Heal(limit);
    Check(large.GetCurrentHealth() == limit, "Repeat huge heal at cap");
    Check(large.ApplyDamage(limit) == limit && !large.IsAlive(), "Maximum damage");
    large.Heal(limit);
    Check(large.GetCurrentHealth() == limit && large.IsAlive(), "Preserve existing zero-health heal semantics");
    large.SetMaximumHealth(0);
    Check(large.GetMaximumHealth() == 1 && large.GetCurrentHealth() == 1, "Clamp reduced maximum");
    std::cout << checks << " checks passed\n";
}
