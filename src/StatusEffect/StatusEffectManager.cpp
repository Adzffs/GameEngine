#include "StatusEffectManager.h"

#include "StatusEffectValidation.h"

#include <cstddef>
#include <limits>

namespace
{
    int ClampToIntRange(long long value)
    {
        if (value > static_cast<long long>(
                        std::numeric_limits<int>::max()))
        {
            return std::numeric_limits<int>::max();
        }

        if (value < static_cast<long long>(
                        std::numeric_limits<int>::min()))
        {
            return std::numeric_limits<int>::min();
        }

        return static_cast<int>(value);
    }
}

bool StatusEffectManager::Apply(
    const StatusEffectDefinition &definition,
    int currentTick)
{
    if (!IsValidStatusEffectDefinition(
            definition))
    {
        return false;
    }

    if (currentTick < 0)
    {
        return false;
    }

    for (ActiveStatusEffect &activeEffect :
         activeEffects)
    {
        if (activeEffect.type !=
            definition.type)
        {
            continue;
        }

        activeEffect.remainingTicks =
            definition.durationTicks;

        activeEffect.lastAppliedTick =
            currentTick;

        activeEffect.modifiers =
            definition.modifiers;

        return true;
    }

    activeEffects.push_back(
        ActiveStatusEffect{
            definition.type,
            definition.durationTicks,
            currentTick,
            definition.modifiers});

    return true;
}

bool StatusEffectManager::Remove(
    StatusEffectType type)
{
    if (!IsKnownStatusEffectType(type))
    {
        return false;
    }

    for (std::size_t index = 0;
         index < activeEffects.size();
         ++index)
    {
        if (activeEffects[index].type != type)
        {
            continue;
        }

        activeEffects.erase(
            activeEffects.begin() +
            static_cast<std::ptrdiff_t>(index));

        return true;
    }

    return false;
}

bool StatusEffectManager::HasEffect(
    StatusEffectType type) const
{
    return FindEffect(type) != nullptr;
}

const ActiveStatusEffect *StatusEffectManager::FindEffect(
    StatusEffectType type) const
{
    for (const ActiveStatusEffect &activeEffect :
         activeEffects)
    {
        if (activeEffect.type == type)
        {
            return &activeEffect;
        }
    }

    return nullptr;
}

bool StatusEffectManager::Tick(
    int currentTick)
{
    if (currentTick < 0)
    {
        return false;
    }

    for (ActiveStatusEffect &activeEffect :
         activeEffects)
    {
        if (activeEffect.remainingTicks > 0 &&
            activeEffect.lastAppliedTick < currentTick)
        {
            activeEffect.remainingTicks--;
        }
    }

    bool expiredAny = false;
    std::size_t writeIndex = 0;

    for (std::size_t readIndex = 0;
         readIndex < activeEffects.size();
         ++readIndex)
    {
        if (activeEffects[readIndex].remainingTicks <= 0)
        {
            expiredAny = true;
            continue;
        }

        if (writeIndex != readIndex)
        {
            activeEffects[writeIndex] =
                activeEffects[readIndex];
        }

        writeIndex++;
    }

    if (expiredAny)
    {
        activeEffects.resize(writeIndex);
    }

    return expiredAny;
}

StatusEffectManager::WideModifiers
StatusEffectManager::GetWideCombinedModifiers() const
{
    // Apply permits at most one of each of the three known effect types.
    // Sum in a wider domain before clamping, so cancellation is order-independent.
    static_assert(std::numeric_limits<long long>::digits >=
                  std::numeric_limits<int>::digits + 2);
    long long accuracy = 0;
    long long strength = 0;
    long long defence = 0;
    long long health = 0;

    for (const ActiveStatusEffect &activeEffect : activeEffects)
    {
        accuracy += activeEffect.modifiers.meleeAccuracy;
        strength += activeEffect.modifiers.meleeStrength;
        defence += activeEffect.modifiers.meleeDefence;
        health += activeEffect.modifiers.maximumHealth;
    }

    return WideModifiers{accuracy, strength, defence, health};
}

StatusEffectModifiers StatusEffectManager::GetCombinedModifiers() const
{
    const auto totals = GetWideCombinedModifiers();
    return StatusEffectModifiers{
        ClampToIntRange(totals.meleeAccuracy),
        ClampToIntRange(totals.meleeStrength),
        ClampToIntRange(totals.meleeDefence),
        ClampToIntRange(totals.maximumHealth)};
}

const std::vector<ActiveStatusEffect> &
StatusEffectManager::GetActiveEffects() const
{
    return activeEffects;
}
