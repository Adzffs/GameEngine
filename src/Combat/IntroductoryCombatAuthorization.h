#pragma once

#include "../Entity/Monster/Monster.h"
#include "../Player/Player.h"

// Additional authorization for private practice targets. Ordinary combat
// retains its existing validation. Call with authoritative entity objects,
// never client-supplied ownership, health or tutorial data.
inline bool AllowsIntroductoryCombat(const Entity *attacker, const Entity *defender)
{
    if (!attacker || !defender) return false;

    const auto *attackingMonster = dynamic_cast<const Monster *>(attacker);
    const auto *defendingMonster = dynamic_cast<const Monster *>(defender);
    const bool privateAttacker =
        attackingMonster && attackingMonster->GetIntroductoryOwnerID().has_value();
    const bool privateDefender =
        defendingMonster && defendingMonster->GetIntroductoryOwnerID().has_value();

    if (!privateAttacker && !privateDefender) return true;
    if (privateAttacker && privateDefender) return false;

    const auto *monster = privateAttacker ? attackingMonster : defendingMonster;
    const auto *owner = dynamic_cast<const Player *>(privateAttacker ? defender : attacker);
    if (!owner || !owner->IsAlive() || !monster->IsAlive() ||
        !monster->AllowsCombatWith(owner->GetID()))
        return false;

    // Check the same owner-to-target binding for outgoing attacks and
    // retaliation. A stale checkpoint, target ID or HP fails closed.
    return owner->GetIntroductoryEncounter().CanAttack(
        owner->GetTutorialState().GetStep(), owner->GetID(), monster->GetID(),
        monster->GetCurrentHealth(), monster->GetMaximumHealth());
}
