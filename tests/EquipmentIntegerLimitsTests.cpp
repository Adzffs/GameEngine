#include "Equipment/Equipment.h"
#include "Item/ItemDatabase.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
    constexpr int hi = std::numeric_limits<int>::max();
    constexpr int lo = std::numeric_limits<int>::min();
    constexpr std::array<int, 5> values{lo, -1, 0, 1, hi};
    constexpr std::array<ItemType, 5> items{
        ItemType::BRONZE_AXE, ItemType::IRON_AXE, ItemType::STEEL_AXE,
        ItemType::BRONZE_SWORD, ItemType::WOODEN_SHIELD};

    ItemDefinition MakeItem(std::size_t i)
    {
        StatBlock stats;
        for (std::size_t stat = 0; stat < StatBlock::StatCount; ++stat)
            stats.Set(static_cast<StatType>(stat), values[(i + stat) % values.size()]);
        return ItemDefinition(items[i], "Synthetic", false, EquipmentSlotType::HEAD,
                              ToolType::NONE, SkillType::NONE, 0, 0, stats);
    }

    void Check(bool condition)
    {
        if (!condition)
        {
            std::cerr << "Equipment aggregation mismatch\n";
            std::exit(EXIT_FAILURE);
        }
    }
}

// Only the catalogue is substituted: production Equipment, ItemDefinition and
// StatBlock are linked directly, without changing authored game items.
const ItemDefinition &ItemDatabase::Get(ItemType item)
{
    static const std::array<ItemDefinition, 5> definitions{
        MakeItem(0), MakeItem(1), MakeItem(2), MakeItem(3), MakeItem(4)};
    for (std::size_t i = 0; i < items.size(); ++i)
        if (item == items[i]) return definitions[i];
    std::abort();
}

int main()
{
    static_assert(Equipment::SlotCount == 5);
    // Each of the five slots can be empty or contain any synthetic item.
    constexpr std::size_t cases = 6 * 6 * 6 * 6 * 6;
    for (std::size_t combination = 0; combination < cases; ++combination)
    {
        Equipment equipment;
        std::array<long long, StatBlock::StatCount> expected{};
        std::size_t digits = combination;
        for (std::size_t slot = 0; slot < Equipment::SlotCount; ++slot)
        {
            const std::size_t choice = digits % 6;
            digits /= 6;
            if (choice == 0) continue;
            const ItemType item = items[choice - 1];
            Check(equipment.Equip(static_cast<EquipmentSlotType>(slot), item));
            for (std::size_t stat = 0; stat < expected.size(); ++stat)
                expected[stat] += values[(choice - 1 + stat) % values.size()];
        }
        Check(equipment.GetWideStatBonuses() == expected);
        const auto actual = equipment.GetTotalStatBonuses();
        for (std::size_t stat = 0; stat < expected.size(); ++stat)
            Check(actual.Get(static_cast<StatType>(stat)) == std::clamp(
                expected[stat], static_cast<long long>(lo), static_cast<long long>(hi)));
    }
    std::cout << cases << " equipment configurations passed\n";
}
