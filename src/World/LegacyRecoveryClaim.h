#pragma once

#include "../Inventory/Inventory.h"
#include "../Item/ItemDatabase.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <vector>

// Only old piles that cannot fit even in an empty bag are eligible for
// incremental recovery. Ordinary piles retain the all-or-nothing contract.
inline bool TryClaimOversizedRecoveryPile(Inventory &bag,
                                           std::vector<ItemAmount> &items)
{
    std::map<ItemType, int> totals;
    constexpr int maximum = std::numeric_limits<int>::max();
    std::int64_t requiredSlots = 0;
    for (const auto &entry : items)
    {
        const auto &definition = ItemDatabase::Get(entry.itemType);
        if (entry.itemType == ItemType::NONE || entry.quantity <= 0 ||
            definition.GetItemType() != entry.itemType)
            return false;
        int &total = totals[entry.itemType];
        if (entry.quantity > maximum - total) return false;
        requiredSlots += definition.IsStackable() ? (total == 0 ? 1 : 0) : entry.quantity;
        total += entry.quantity;
    }
    if (requiredSlots <= Inventory::SlotCount) return false;

    Inventory staged = bag;
    std::vector<ItemAmount> remaining;
    remaining.reserve(items.size());
    bool changed = false;
    for (const auto &entry : items)
    {
        int amount = entry.quantity;
        if (!ItemDatabase::Get(entry.itemType).IsStackable())
        {
            const auto &slots = staged.GetSlots();
            const int freeSlots = static_cast<int>(std::count_if(slots.begin(), slots.end(),
                [](const InventorySlot &slot) { return slot.IsEmpty(); }));
            amount = std::min(amount, freeSlots);
        }
        // Keep a blocked stack intact rather than overflow or discard it.
        if (amount > 0 && staged.CanAddItem(entry.itemType, amount) &&
            staged.AddItem(entry.itemType, amount))
            changed = true;
        else
            amount = 0;
        if (entry.quantity > amount)
            remaining.push_back({entry.itemType, entry.quantity - amount});
    }
    if (!changed) return false;
    // All allocations and validation precede the two value commits.
    bag = staged;
    items.swap(remaining);
    return true;
}
