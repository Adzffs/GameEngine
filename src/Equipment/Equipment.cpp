#include "Equipment.h"

#include "../Item/ItemDatabase.h"

#include <algorithm>
#include <limits>

Equipment::Equipment()
{
    equippedItems.fill(ItemType::NONE);
}

bool Equipment::Equip(
    EquipmentSlotType slotType,
    ItemType itemType)
{
    if (itemType == ItemType::NONE)
    {
        return false;
    }

    std::size_t slotIndex =
        static_cast<std::size_t>(slotType);

    if (slotIndex >= equippedItems.size())
    {
        return false;
    }

    if (equippedItems[slotIndex] !=
        ItemType::NONE)
    {
        return false;
    }

    equippedItems[slotIndex] = itemType;
    return true;
}

ItemType Equipment::Unequip(
    EquipmentSlotType slotType)
{
    std::size_t slotIndex =
        static_cast<std::size_t>(slotType);

    if (slotIndex >= equippedItems.size())
    {
        return ItemType::NONE;
    }

    ItemType removedItem =
        equippedItems[slotIndex];

    equippedItems[slotIndex] =
        ItemType::NONE;

    return removedItem;
}

ItemType Equipment::GetEquippedItem(
    EquipmentSlotType slotType) const
{
    std::size_t slotIndex =
        static_cast<std::size_t>(slotType);

    if (slotIndex >= equippedItems.size())
    {
        return ItemType::NONE;
    }

    return equippedItems[slotIndex];
}

bool Equipment::IsSlotEmpty(
    EquipmentSlotType slotType) const
{
    return GetEquippedItem(slotType) ==
           ItemType::NONE;
}

bool Equipment::IsEquipped(
    ItemType itemType) const
{
    for (ItemType equippedItem :
         equippedItems)
    {
        if (equippedItem == itemType)
        {
            return true;
        }
    }

    return false;
}

std::array<long long, StatBlock::StatCount> Equipment::GetWideStatBonuses() const
{
    // Accumulate all slots before clamping; opposite bonuses must cancel.
    static_assert(SlotCount <= 8);
    static_assert(std::numeric_limits<long long>::digits >=
                  std::numeric_limits<int>::digits + 3);
    std::array<long long, StatBlock::StatCount> totals{};

    for (ItemType equippedItem :
         equippedItems)
    {
        if (equippedItem == ItemType::NONE)
        {
            continue;
        }

        const ItemDefinition &itemDefinition =
            ItemDatabase::Get(equippedItem);

        const StatBlock &bonuses = itemDefinition.GetEquipmentStatBonuses();
        for (std::size_t i = 0; i < totals.size(); ++i)
        {
            totals[i] += bonuses.Get(static_cast<StatType>(i));
        }
    }

    return totals;
}

StatBlock Equipment::GetTotalStatBonuses() const
{
    const auto totals = GetWideStatBonuses();
    StatBlock totalBonuses;
    for (std::size_t i = 0; i < totals.size(); ++i)
    {
        totalBonuses.Set(static_cast<StatType>(i), static_cast<int>(std::clamp(
            totals[i], static_cast<long long>(std::numeric_limits<int>::min()),
            static_cast<long long>(std::numeric_limits<int>::max()))));
    }
    return totalBonuses;
}