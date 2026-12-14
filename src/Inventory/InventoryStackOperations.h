#pragma once

#include "InventorySlot.h"

#include <span>

class InventoryStackOperations
{
public:
    static bool IsCanonicalStack(const InventorySlot &stack);

    // The cursor must not alias a slot. Aliased operations reject without mutation.
    static bool TryLeftClick(
        std::span<InventorySlot> slots,
        int slotIndex,
        InventorySlot &cursor);

    static bool TryRightClick(
        std::span<InventorySlot> slots,
        int slotIndex,
        InventorySlot &cursor);

    static bool TryDistributeEvenly(
        std::span<InventorySlot> slots,
        std::span<const int> visitedSlotIndices,
        InventorySlot &cursor);

    static bool TryDistributeOneEach(
        std::span<InventorySlot> slots,
        std::span<const int> visitedSlotIndices,
        InventorySlot &cursor);

    static bool TryCollectMatching(
        std::span<InventorySlot> slots,
        InventorySlot &cursor);

    // Source and destination must be disjoint; adjacent subspans are valid.
    static bool TryTransfer(
        std::span<InventorySlot> sourceSlots,
        int sourceIndex,
        std::span<InventorySlot> destinationSlots);
};
