#include "MeleeAttackResolver.h"

#include "CombatFormulas.h"

MeleeAttackResult MeleeAttackResolver::Evaluate(
    const CombatRatings &attacker,
    const CombatRatings &defender,
    RandomSource &randomSource,
    MeleeDamageRule damageRule) const
{
    MeleeAttackResult result;

    result.attackerMaximumRoll =
        CombatFormulas::CalculateAttackRoll(attacker);

    result.defenderMaximumRoll =
        CombatFormulas::CalculateDefenceRoll(defender);

    result.maximumHit =
        CombatFormulas::CalculateMaximumHit(attacker);

    result.attackerRolledResult = randomSource.NextIntInclusive(
        0,
        result.attackerMaximumRoll);

    result.defenderRolledResult = randomSource.NextIntInclusive(
        0,
        result.defenderMaximumRoll);

    result.didHit = CombatFormulas::ResolveHit(
        result.attackerRolledResult,
        result.defenderRolledResult);

    if (!result.didHit)
    {
        return result;
    }

    int rawDamageRoll = randomSource.NextIntInclusive(
        0,
        result.maximumHit);

    result.rolledDamage = CombatFormulas::ClampDamageRoll(
        rawDamageRoll,
        result.maximumHit);

    // Keep the original random draws and all positive damage rolls.
    if (damageRule == MeleeDamageRule::INTRODUCTORY_MINIMUM_ONE &&
        result.didHit && result.maximumHit > 0 && result.rolledDamage == 0)
    {
        result.rolledDamage = 1;
    }

    return result;
}

int MeleeAttackResolver::ApplyRolledDamage(
    int rolledDamage,
    Combatant &defenderCombatant) const
{
    return defenderCombatant.ApplyDamage(
        rolledDamage);
}
