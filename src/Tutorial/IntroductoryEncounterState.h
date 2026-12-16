#pragma once

#include "TutorialState.h"

#include <optional>

// Per-character state for a future private practice Mossling. World must own
// creation, removal, attack authorization and the atomic XP/checkpoint commit.
// Entity IDs are session-local and must never be written to the player save.
class IntroductoryEncounterState
{
public:
    static constexpr int MaximumHealth = 10;

    enum class DamageCommit { REJECTED, NO_DAMAGE, DAMAGED, DEFEATED };

    static std::optional<IntroductoryEncounterState> FromSave(
        TutorialStep step, int savedRemainingHealth)
    {
        if (!IsKnownStep(step) || savedRemainingHealth < 1 ||
            savedRemainingHealth > MaximumHealth ||
            (step != TutorialStep::SAFE_COMBAT && savedRemainingHealth != MaximumHealth))
            return std::nullopt;
        IntroductoryEncounterState state;
        state.remainingHealth = savedRemainingHealth;
        return state;
    }

    int GetRemainingHealth() const { return remainingHealth; }

    // Caller creates a private, non-respawning target with the exact saved HP.
    bool TryBind(TutorialStep step, int ownerID, int targetID,
                 int currentHealth, int maximumHealth)
    {
        if (binding || step != TutorialStep::SAFE_COMBAT || remainingHealth <= 0 ||
            ownerID <= 0 || targetID <= 0 || ownerID == targetID ||
            currentHealth != remainingHealth || maximumHealth != MaximumHealth)
            return false;
        binding = Binding{ownerID, targetID};
        return true;
    }

    // Recheck at both attack admission and completion, not just on spawn.
    bool CanAttack(TutorialStep step, int attackerID, int targetID,
                   int currentHealth, int maximumHealth) const
    {
        return step == TutorialStep::SAFE_COMBAT && remainingHealth > 0 &&
            Matches(attackerID, targetID) && currentHealth == remainingHealth &&
            maximumHealth == MaximumHealth;
    }

    // Use only server-observed health and damage, in the same tick transaction
    // as damage/XP. A repeated positive commit has stale pre-attack health.
    DamageCommit RecordCommittedDamage(TutorialStep step, int attackerID, int targetID,
                                        int healthBefore, int healthAfter,
                                        int maximumHealth, int actualDamage)
    {
        if (!CanAttack(step, attackerID, targetID, healthBefore, maximumHealth) ||
            healthAfter < 0 || healthAfter > healthBefore ||
            actualDamage != healthBefore - healthAfter)
            return DamageCommit::REJECTED;
        if (actualDamage == 0) return DamageCommit::NO_DAMAGE;
        remainingHealth = healthAfter;
        return remainingHealth == 0 ? DamageCommit::DEFEATED : DamageCommit::DAMAGED;
    }

    // A private death may generate kill credit only for the exact zero-health
    // transition already committed by its owner. No client or unrelated death
    // event can substitute for the bound encounter.
    bool HasCommittedDefeat(TutorialStep step, int ownerID, int targetID,
                             int currentHealth, int maximumHealth) const
    {
        return step == TutorialStep::SAFE_COMBAT && remainingHealth == 0 &&
            Matches(ownerID, targetID) && currentHealth == 0 &&
            maximumHealth == MaximumHealth;
    }

    // Only after World has retired the matching target and its queued actions.
    // Abandonment, death and logout must not refill the saved health budget.
    bool TryUnbind(int ownerID, int targetID)
    {
        if (!Matches(ownerID, targetID)) return false;
        binding.reset();
        return true;
    }

    // Zero HP is transient: World must advance the tutorial and retire the
    // target before saving a defeat. No half-completed defeat is canonical.
    std::optional<int> SaveHealth(TutorialStep step) const
    {
        if (!IsKnownStep(step)) return std::nullopt;
        if (step == TutorialStep::SAFE_COMBAT)
            return remainingHealth > 0 ? std::optional<int>{remainingHealth} : std::nullopt;
        if (binding || (step < TutorialStep::SAFE_COMBAT && remainingHealth != MaximumHealth))
            return std::nullopt;
        return MaximumHealth;
    }

private:
    struct Binding { int ownerID; int targetID; };

    static bool IsKnownStep(TutorialStep step)
    {
        return step >= TutorialStep::MEET_GUIDE && step <= TutorialStep::COMPLETE;
    }

    bool Matches(int ownerID, int targetID) const
    {
        return binding && binding->ownerID == ownerID && binding->targetID == targetID;
    }

    int remainingHealth = MaximumHealth;
    std::optional<Binding> binding;
};
