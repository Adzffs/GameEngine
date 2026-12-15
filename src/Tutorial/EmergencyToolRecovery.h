#pragma once

#include "../Item/ToolType.h"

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
