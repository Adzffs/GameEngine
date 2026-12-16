#pragma once

#include "ActiveStatusEffect.h"
#include "StatusEffectDefinition.h"

#include <vector>

class StatusEffectManager
{
public:
    bool Apply(
        const StatusEffectDefinition &definition,
        int currentTick);

    bool Remove(
        StatusEffectType type);

    bool HasEffect(
        StatusEffectType type) const;

    const ActiveStatusEffect *FindEffect(
        StatusEffectType type) const;

    bool Tick(
        int currentTick);

    struct WideModifiers
    {
        long long meleeAccuracy = 0;
        long long meleeStrength = 0;
        long long meleeDefence = 0;
        long long maximumHealth = 0;
    };

    StatusEffectModifiers
    GetCombinedModifiers() const;
    WideModifiers GetWideCombinedModifiers() const;

    const std::vector<ActiveStatusEffect> &
    GetActiveEffects() const;

private:
    std::vector<ActiveStatusEffect>
        activeEffects;
};
