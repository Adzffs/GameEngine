#pragma once

#include "../Item/ToolType.h"
#include "../Inventory/ItemType.h"
#include <cstdint>

namespace EmergencyToolRecovery
{
    // This is an ownership/capacity preflight, not a grant authorization.
    // NPC/session identity, funding policy, and the actual loaner transaction
    // must still be validated when an explicit request is committed.
    enum class Preflight
    {
        INVALID_FAMILY,
        ACTOR_UNAVAILABLE,
        OWNED_USABLE_TOOL,
        RECOVERABLE_USABLE_TOOL,
        INVENTORY_FULL,
        MISSING_USABLE_TOOL
    };

    constexpr bool IsLoaner(ItemType item)
    {
        return item == ItemType::LOANED_AXE || item == ItemType::LOANED_PICKAXE;
    }

    // Presentation only: never substitute Bronze identity in inventory or saves.
    constexpr ItemType VisualEquivalent(ItemType item)
    {
        if (item == ItemType::LOANED_AXE) return ItemType::BRONZE_AXE;
        if (item == ItemType::LOANED_PICKAXE) return ItemType::BRONZE_PICKAXE;
        return item;
    }

    constexpr bool IsMissing(Preflight result)
    {
        return result == Preflight::MISSING_USABLE_TOOL ||
               result == Preflight::INVENTORY_FULL;
    }

    // Cap the deduction without multiplying unbounded owned quantities.
    constexpr int RemainingCost(int remaining, std::int64_t quantity, int unitPrice)
    {
        if (remaining <= 0) return 0;
        if (quantity <= 0 || unitPrice <= 0) return remaining;
        const auto needed = (static_cast<std::int64_t>(remaining) + unitPrice - 1) / unitPrice;
        if (quantity >= needed) return 0;
        return remaining - static_cast<int>(quantity * unitPrice);
    }

    constexpr bool IsGatheringFamily(ToolType family)
    {
        return family == ToolType::AXE || family == ToolType::PICKAXE;
    }

    constexpr Preflight Classify(ToolType family, bool actorAlive,
        bool ownedUsable, bool recoverableUsable, bool hasFreeSlot)
    {
        if (!IsGatheringFamily(family)) return Preflight::INVALID_FAMILY;
        if (!actorAlive) return Preflight::ACTOR_UNAVAILABLE;
        if (ownedUsable) return Preflight::OWNED_USABLE_TOOL;
        if (recoverableUsable) return Preflight::RECOVERABLE_USABLE_TOOL;
        if (!hasFreeSlot) return Preflight::INVENTORY_FULL;
        return Preflight::MISSING_USABLE_TOOL;
    }
}
