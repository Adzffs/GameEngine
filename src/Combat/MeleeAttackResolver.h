#pragma once

#include "MeleeAttackResult.h"

#include "Combatant.h"
#include "../Core/RandomSource.h"
#include "../Stats/CombatRatings.h"

// Only authoritative encounter code may opt in; normal combat remains unchanged.
enum class MeleeDamageRule
{
    STANDARD,
    INTRODUCTORY_MINIMUM_ONE
};

class MeleeAttackResolver
{
public:
    MeleeAttackResult Evaluate(
        const CombatRatings &attacker,
        const CombatRatings &defenderRatings,
        RandomSource &randomSource,
        MeleeDamageRule damageRule = MeleeDamageRule::STANDARD) const;

    int ApplyRolledDamage(
        int rolledDamage,
        Combatant &defenderCombatant) const;
};
