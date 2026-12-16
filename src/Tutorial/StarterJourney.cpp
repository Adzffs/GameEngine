#include "StarterJourney.h"

#include "../Player/Player.h"
#include "../Item/ItemDatabase.h"
#include "../Quest/QuestDefinitionDatabase.h"
#include "../Quest/QuestPresentationState.h"
#include "../Recipe/RecipeDatabase.h"
#include "../Requirement/RequirementEvaluator.h"
#include "../Reward/DevelopmentRewardTables.h"
#include "../Shop/ShopDefinitionDatabase.h"
#include "../World/GroundItem.h"
#include "../World/PlayerRecoveryPile.h"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <utility>

namespace
{
    int Amount(const RecipeDefinition &recipe, ItemType item)
    {
        for (const auto &ingredient : recipe.GetIngredients())
            if (ingredient.itemType == item && ingredient.amount > 0)
                return ingredient.amount;
        throw std::runtime_error("starter material plan needs its recipe bindings reviewed");
    }

    std::int64_t Carried(const Player &player, ItemType item,
        const CraftingSessionSnapshot *crafting)
    {
        std::int64_t count = player.GetInventory().GetItemAmount(item);
        if (player.GetEquipment().IsEquipped(item)) ++count;
        if (crafting != nullptr && crafting->actorEntityID == player.GetID())
        {
            if (crafting->cursor.GetItemType() == item)
                count += crafting->cursor.GetAmount();
            for (const auto &slot : crafting->inputSlots)
                if (slot.GetItemType() == item) count += slot.GetAmount();
        }
        return count;
    }

    std::string Progress(std::int64_t held, int needed)
    {
        return std::to_string(std::min<std::int64_t>(held, needed)) + "/" + std::to_string(needed);
    }

    std::int64_t OreNeeded(std::int64_t barsOwned, int barsRequired, ItemType ore)
    {
        const auto &recipe = RecipeDatabase::Get(RecipeType::BRONZE_BAR);
        const auto remaining = std::max<std::int64_t>(0, barsRequired - barsOwned);
        return (remaining + recipe.GetOutputAmount() - 1) / recipe.GetOutputAmount() * Amount(recipe, ore);
    }

    bool Usable(const Player &player, ItemType item, ToolType family)
    {
        const auto &definition = ItemDatabase::Get(item);
        return family != ToolType::NONE && definition.GetToolType() == family &&
            RequirementSystem::RequirementEvaluator::EvaluateAll(player, definition.GetRequirements()).satisfied;
    }

    std::string BasicProgress(const Player &player, QuestId id)
    {
        const auto *record = player.GetQuestJournal().TryGet(id);
        const auto *definition = QuestDefinitionDatabase::TryGet(id);
        if (!record || !definition) return "-";
        switch (record->state)
        {
        case QuestState::AVAILABLE: return "Accept";
        case QuestState::ACTIVE: return Progress(record->progress, definition->requiredAmount);
        case QuestState::READY_TO_COMPLETE: return "Claim";
        case QuestState::COMPLETED: return "Paid";
        default: return "-";
        }
    }

    std::string At(const Position &position)
    {
        return "(" + std::to_string(position.GetX()) + ", " + std::to_string(position.GetY()) + ")";
    }

    StarterJourney::Guidance ToolHint(const Player &player, StarterJourney::Guidance guide,
        StarterJourney::RecoverySources sources, const CraftingSessionSnapshot *crafting)
    {
        using Destination = StarterJourney::Destination;
        const bool wood = guide.destination == Destination::NORMAL_TREE;
        const bool mine = guide.destination == Destination::COPPER || guide.destination == Destination::TIN;
        if (!wood && !mine) return guide;
        const ToolType family = wood ? ToolType::AXE : ToolType::PICKAXE;
        const auto usable = [&](ItemType type) { return Usable(player, type, family); };
        const auto &bag = player.GetInventory();
        const auto hint = [&](std::string title, std::string action, Destination target)
        {
            guide.objective = std::move(title);
            guide.instruction = std::move(action);
            guide.destination = target;
            if (target != Destination::QUEST_NPC) guide.npcTarget = NpcType::NONE;
            guide.alternateNpcTarget = NpcType::NONE;
            return guide;
        };
        const auto freeSpace = [&]() {
            return hint("Make room in your bag", "Bank spare items first. Keep your gathering tools.", Destination::BANK);
        };
        if (usable(player.GetEquipment().GetEquippedItem(EquipmentSlotType::WEAPON)))
            return bag.CanAddItem(wood ? ItemType::LOG : ItemType::COPPER_ORE, 1) ? guide : freeSpace();

        ItemType stored = ItemType::NONE;
        for (auto type : ItemDatabase::GetAllItemTypes())
        {
            if (!usable(type)) continue;
            if (bag.HasItem(type))
                return hint(wood ? "Equip an axe before gathering" : "Equip a pickaxe before mining",
                    "Left-click the " + ItemDatabase::Get(type).GetName() + " in your bag.", Destination::NONE);
            if (player.GetBank().GetItemAmount(type) > 0) stored = type;
        }
        if (stored != ItemType::NONE)
        {
            if (!bag.CanAddItem(stored, 1)) return freeSpace();
            return hint("Withdraw your " + ItemDatabase::Get(stored).GetName(),
                "Take it out of the bank, then left-click it in your bag.", Destination::BANK);
        }
        for (auto type : ItemDatabase::GetAllItemTypes())
            if (usable(type) && Carried(player, type, crafting) > 0)
                return hint("Recover your crafting tool",
                    "Return crafting items to your bag, then equip your tool.", Destination::NONE);
        // Use the same capacity and ownership checks for the requested tool
        // and for a different gathering tool that can fund its replacement.
        const auto recoverTool = [&](const auto &matches, bool forFunding)
            -> std::optional<StarterJourney::Guidance>
        {
            const std::string suffix = forFunding
                ? " Use the recovered tool to gather items to sell." : "";
            if (sources.pile && sources.pile->ownerPlayerEntityID == player.GetID())
                for (const auto &item : sources.pile->items)
                    if (item.quantity > 0 && matches(item.itemType))
                    {
                        // An oversized legacy pile is recovered in trips by the
                        // #60 authority candidate; ordinary piles stay atomic.
                        Inventory empty;
                        if (!empty.TryAddItemsAtomically(sources.pile->items))
                        {
                            const bool canTakeSome = std::any_of(sources.pile->items.begin(),
                                sources.pile->items.end(), [&](const ItemAmount &entry)
                                {
                                    return bag.CanAddItem(entry.itemType,
                                        ItemDatabase::Get(entry.itemType).IsStackable() ? entry.quantity : 1);
                                });
                            if (!canTakeSome)
                                return hint("Make room for a recovery trip",
                                    "Bank spare items, then return to " + At(sources.pile->position) + ".", Destination::BANK);
                            return hint("Recover your oversized pile",
                                "Collect what fits at " + At(sources.pile->position) +
                                "; bank items and return for the rest before expiry." + suffix, Destination::NONE);
                        }
                        Inventory trial = bag;
                        if (!trial.TryAddItemsAtomically(sources.pile->items))
                            return hint("Make room for your whole recovery pile",
                                "Bank spare items, then return to " + At(sources.pile->position) + ".", Destination::BANK);
                        return hint("Recover your " + ItemDatabase::Get(item.itemType).GetName(),
                            "Walk beside your pile at " + At(sources.pile->position) + " before it expires." + suffix, Destination::NONE);
                    }
            if (sources.ground)
                for (const auto &drop : *sources.ground)
                    if (drop.amount > 0 && matches(drop.itemType))
                    {
                        if (!bag.CanAddItem(drop.itemType, drop.amount)) return freeSpace();
                        return hint("Pick up the " + ItemDatabase::Get(drop.itemType).GetName(),
                            "Look on the ground at " + At(drop.position) + "." + suffix, Destination::NONE);
                    }
            return std::nullopt;
        };
        if (auto recovery = recoverTool(usable, false)) return *recovery;

        const auto basic = wood ? ItemType::BRONZE_AXE : ItemType::BRONZE_PICKAXE;
        const auto *entry = ShopDefinitionDatabase::TryGetEntry(ShopId::DEVELOPMENT_GUIDE_SUPPLIES, basic);
        if (!entry || !entry->buyPrice)
            return hint("Find a replacement tool", "Check what Mara has in stock.", Destination::GUIDE);
        const int price = *entry->buyPrice;
        const std::string title = ItemDatabase::Get(basic).GetName() + " at Mara's shop: " +
            std::to_string(price) + " coins";
        const int coins = bag.GetItemAmount(ItemType::COINS);
        if (coins >= price)
        {
            Inventory trial = bag;
            if (!trial.TryApplyTransactionAtomically({{ItemType::COINS, price}}, {{basic, 1}})) return freeSpace();
            return hint(title, "Right-click Mara and trade for a replacement.", Destination::GUIDE);
        }
        if (StarterJourney::CountOwned(player, ItemType::COINS) >= price)
        {
            if (!bag.CanAddItem(ItemType::COINS, price - coins)) return freeSpace();
            return hint(title, "Withdraw " + std::to_string(price - coins) + " coins from your bank.", Destination::BANK);
        }
        // An already earned basic reward is a shorter recovery route than a
        // new side quest. Never treat active or paid objectives as cash.
        for (const auto id : {QuestId::GATHERING_BASICS, QuestId::MINING_BASICS})
        {
            const auto *record = player.GetQuestJournal().TryGet(id);
            const auto *task = QuestDefinitionDatabase::TryGet(id);
            if (!record || record->state != QuestState::READY_TO_COMPLETE ||
                !task || task->rewardItem != ItemType::COINS || task->rewardAmount <= 0)
                continue;
            if (!bag.CanAddItem(ItemType::COINS, task->rewardAmount)) return freeSpace();
            return hint(title, std::string("Claim ") + task->name + " at Mara for " +
                std::to_string(task->rewardAmount) + " coins toward your replacement.", Destination::GUIDE);
        }
        const auto *tracks = player.GetQuestJournal().TryGet(QuestId::TRACKS_IN_THE_ASH);
        if (tracks && tracks->state == QuestState::ACTIVE)
        {
            guide.npcTarget = NpcType::SERA_FLINT;
            return hint(title, "Tracks in the Ash: speak to Sera Flint, then return to Mara.", Destination::QUEST_NPC);
        }
        if (tracks && (tracks->state == QuestState::AVAILABLE || tracks->state == QuestState::READY_TO_COMPLETE))
        {
            const auto *task = QuestDefinitionDatabase::TryGet(QuestId::TRACKS_IN_THE_ASH);
            if (task && task->rewardItem == ItemType::COINS)
            {
                if (!bag.CanAddItem(ItemType::COINS, task->rewardAmount)) return freeSpace();
                return hint(title, std::string(tracks->state == QuestState::AVAILABLE ? "Accept" : "Claim") +
                    " Tracks in the Ash at Mara for " + std::to_string(task->rewardAmount) + " coins.", Destination::GUIDE);
            }
        }
        // Only suggest goods the shop actually buys and the player actually
        // holds. Keep tools, weapons, armour and food out of this fallback.
        for (const auto type : {ItemType::LOG, ItemType::COPPER_ORE, ItemType::TIN_ORE, ItemType::COAL})
        {
            const auto *sale = ShopDefinitionDatabase::TryGetEntry(ShopId::DEVELOPMENT_GUIDE_SUPPLIES, type);
            if (!sale || !sale->sellPrice || *sale->sellPrice <= 0 || !bag.HasItem(type)) continue;
            Inventory trial = bag;
            if (trial.TryApplyTransactionAtomically({{type, 1}}, {{ItemType::COINS, *sale->sellPrice}}))
                return hint(title, "Sell spare " + ItemDatabase::Get(type).GetName() +
                    " to Mara toward your replacement. Keep tools.", Destination::GUIDE);
        }
        const ToolType other = wood ? ToolType::PICKAXE : ToolType::AXE;
        // Direct the player to the next feasible action, not the shop before
        // they have gathered anything. Prefer equipped/carried tools to storage.
        const auto otherUsable = [&](ItemType type) { return Usable(player, type, other); };
        if (otherUsable(player.GetEquipment().GetEquippedItem(EquipmentSlotType::WEAPON)))
        {
            if (!bag.CanAddItem(wood ? ItemType::COPPER_ORE : ItemType::LOG, 1))
                return freeSpace();
            return hint(title, wood ? "Mine Copper and sell the ore to Mara. Keep your pickaxe." :
                "Gather normal Logs and sell them to Mara. Keep your axe.",
                wood ? Destination::COPPER : Destination::NORMAL_TREE);
        }
        ItemType otherStored = ItemType::NONE;
        for (auto type : ItemDatabase::GetAllItemTypes())
        {
            if (!otherUsable(type)) continue;
            if (bag.HasItem(type))
                return hint(title, "Equip your " + ItemDatabase::Get(type).GetName() +
                    " to gather items to sell.", Destination::NONE);
            if (player.GetBank().GetItemAmount(type) > 0) otherStored = type;
        }
        if (otherStored != ItemType::NONE)
        {
            if (!bag.CanAddItem(otherStored, 1)) return freeSpace();
            return hint(title, "Withdraw your " + ItemDatabase::Get(otherStored).GetName() +
                " to gather items to sell.", Destination::BANK);
        }
        for (auto type : ItemDatabase::GetAllItemTypes())
            if (otherUsable(type) && Carried(player, type, crafting) > 0)
                return hint(title, "Return your crafting tool to your bag, then gather items to sell.", Destination::NONE);
        for (const auto type : {ItemType::LOG, ItemType::COPPER_ORE, ItemType::TIN_ORE, ItemType::COAL})
        {
            const auto *sale = ShopDefinitionDatabase::TryGetEntry(ShopId::DEVELOPMENT_GUIDE_SUPPLIES, type);
            if (!sale || !sale->sellPrice || *sale->sellPrice <= 0 ||
                player.GetBank().GetItemAmount(type) <= 0) continue;
            if (!bag.CanAddItem(type, 1)) return freeSpace();
            return hint(title, "Withdraw spare " + ItemDatabase::Get(type).GetName() +
                " to sell to Mara toward your replacement.", Destination::BANK);
        }
        if (auto recovery = recoverTool(otherUsable, true)) return *recovery;
        // Mara's emergency-loan candidate values all shop-saleable holdings,
        // not just raw gathering outputs. Surface those routes before suggesting
        // a loan request; never sell or grant anything from a guidance query.
        const auto saleable = [](ItemType type)
        {
            const auto *sale = ShopDefinitionDatabase::TryGetEntry(ShopId::DEVELOPMENT_GUIDE_SUPPLIES, type);
            return sale && sale->sellPrice && *sale->sellPrice > 0;
        };
        if (auto recovery = recoverTool([&](ItemType type)
            { return type == ItemType::COINS || saleable(type); }, false))
            return *recovery;
        for (auto type : ItemDatabase::GetAllItemTypes())
        {
            if (type != ItemType::COINS && !saleable(type)) continue;
            if (Carried(player, type, crafting) > bag.GetItemAmount(type) &&
                !player.GetEquipment().IsEquipped(type))
                return hint(title, "Return crafting supplies to your bag to use or sell them.", Destination::NONE);
        }
        for (auto type : ItemDatabase::GetAllItemTypes())
        {
            if (!saleable(type)) continue;
            const auto *sale = ShopDefinitionDatabase::TryGetEntry(ShopId::DEVELOPMENT_GUIDE_SUPPLIES, type);
            if (bag.HasItem(type))
            {
                Inventory trial = bag;
                if (trial.TryApplyTransactionAtomically({{type, 1}}, {{ItemType::COINS, *sale->sellPrice}}))
                    return hint(title, "If you have spare " + ItemDatabase::Get(type).GetName() +
                        ", sell it to Mara. Keep equipment you need.", Destination::GUIDE);
            }
            if (player.GetBank().GetItemAmount(type) > 0)
            {
                if (!bag.CanAddItem(type, 1)) return freeSpace();
                return hint(title, "Withdraw spare " + ItemDatabase::Get(type).GetName() +
                    " if you want to sell it to Mara.", Destination::BANK);
            }
            if (player.GetEquipment().IsEquipped(type))
                return hint(title, "If you can spare equipped gear, unequip and sell it to Mara. Keep gear you need.", Destination::GUIDE);
        }
        if (!bag.CanAddItem(basic, 1)) return freeSpace();
        return hint("Ask Mara about lost tools",
            "No known tool or funding source. Talk to Mara; if offered, choose 'I have lost both gathering tools.'",
            Destination::GUIDE);
    }
}

bool StarterJourney::ProtectsLastTool(const Player &player, ItemType item, int removing)
{
    if (player.GetTutorialState().IsCompleted() || removing <= 0) return false;
    const auto family = ItemDatabase::Get(item).GetToolType();
    if (!Usable(player, item, family)) return false;
    for (const auto type : ItemDatabase::GetAllItemTypes())
        if (Usable(player, type, family) && CountOwned(player, type) > (type == item ? removing : 0))
            return false;
    return true;
}

bool StarterJourney::CanCarryRewards(const Player &player, const RewardTable &table)
{
    // Rollers grant all guaranteed entries and at most one weighted entry.
    // Try each possible maximum bundle on a copy, without consuming a roll.
    std::vector<ItemAmount> bundle;
    for (const auto &entry : table.GetGuaranteedEntries())
        bundle.push_back({entry.itemType, entry.maximumQuantity});
    Inventory guaranteed = player.GetInventory();
    if (!bundle.empty() && !guaranteed.TryAddItemsAtomically(bundle)) return false;
    for (const auto &entry : table.GetWeightedEntries())
        if (!guaranteed.CanAddItem(entry.itemType, entry.maximumQuantity)) return false;
    return true;
}

StarterJourney::MaterialPlan StarterJourney::GetMaterialPlan(bool includeShield)
{
    const auto &sword = RecipeDatabase::Get(RecipeType::BRONZE_SWORD);
    const auto &shield = RecipeDatabase::Get(RecipeType::WOODEN_SHIELD);
    const auto &planks = RecipeDatabase::Get(RecipeType::WOODEN_PLANKS);
    const auto &bar = RecipeDatabase::Get(RecipeType::BRONZE_BAR);
    if (sword.GetOutputItem() != ItemType::BRONZE_SWORD || sword.GetOutputAmount() != 1 ||
        sword.GetIngredients().size() != 2 ||
        shield.GetOutputItem() != ItemType::WOODEN_SHIELD || shield.GetOutputAmount() != 1 ||
        shield.GetIngredients().size() != 1 ||
        planks.GetOutputItem() != ItemType::WOODEN_PLANKS || planks.GetOutputAmount() <= 0 ||
        planks.GetIngredients().size() != 1 ||
        bar.GetOutputItem() != ItemType::BRONZE_BAR || bar.GetOutputAmount() <= 0 ||
        bar.GetIngredients().size() != 2)
        throw std::runtime_error("starter material plan needs its recipe outputs reviewed");
    MaterialPlan plan;
    plan.woodenPlanks = Amount(sword, ItemType::WOODEN_PLANKS) +
        (includeShield ? Amount(shield, ItemType::WOODEN_PLANKS) : 0);
    plan.bronzeBars = Amount(sword, ItemType::BRONZE_BAR);
    const int plankBatches = (plan.woodenPlanks + planks.GetOutputAmount() - 1) / planks.GetOutputAmount();
    const int barBatches = (plan.bronzeBars + bar.GetOutputAmount() - 1) / bar.GetOutputAmount();
    plan.normalLogs = plankBatches * Amount(planks, ItemType::LOG);
    plan.copperOre = barBatches * Amount(bar, ItemType::COPPER_ORE);
    plan.tinOre = barBatches * Amount(bar, ItemType::TIN_ORE);
    plan.leftoverPlanks = plankBatches * planks.GetOutputAmount() - plan.woodenPlanks;
    plan.leftoverBars = barBatches * bar.GetOutputAmount() - plan.bronzeBars;
    return plan;
}

std::int64_t StarterJourney::CountOwned(const Player &player, ItemType item,
    const CraftingSessionSnapshot *crafting)
{
    return Carried(player, item, crafting) + player.GetBank().GetItemAmount(item);
}

bool StarterJourney::MaterialsReady(const Player &player, TutorialStep step,
    const CraftingSessionSnapshot *crafting)
{
    const auto plan = GetMaterialPlan(false);
    const auto count = [&](ItemType item) { return CountOwned(player, item, crafting); };
    if (step == TutorialStep::EQUIP_WEAPON)
        return player.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD);
    const bool sword = count(ItemType::BRONZE_SWORD) > 0;
    switch (step)
    {
    case TutorialStep::GATHER_LOG:
        return sword || count(ItemType::WOODEN_PLANKS) >= plan.woodenPlanks ||
            count(ItemType::LOG) >= plan.normalLogs;
    case TutorialStep::MAKE_PLANKS:
        return sword || count(ItemType::WOODEN_PLANKS) >= plan.woodenPlanks;
    case TutorialStep::MINE_ORES:
    {
        const auto bars = count(ItemType::BRONZE_BAR);
        return sword || (count(ItemType::COPPER_ORE) >= OreNeeded(bars, plan.bronzeBars, ItemType::COPPER_ORE) &&
            count(ItemType::TIN_ORE) >= OreNeeded(bars, plan.bronzeBars, ItemType::TIN_ORE));
    }
    case TutorialStep::SMELT_BRONZE:
        return sword || count(ItemType::BRONZE_BAR) >= plan.bronzeBars;
    case TutorialStep::CRAFT_WEAPON:
        return sword;
    default:
        return false;
    }
}

namespace StarterJourney
{
static Guidance Lesson(const Player &player, const CraftingSessionSnapshot *crafting, RecoverySources sources)
{
    const auto plan = GetMaterialPlan(false);
    const auto withShield = GetMaterialPlan(true);
    const auto count = [&](ItemType item) { return CountOwned(player, item, crafting); };
    const auto banked = [&](ItemType item, std::int64_t needed = 1)
    { return Carried(player, item, crafting) < needed && player.GetBank().GetItemAmount(item) > 0; };
    Guidance guide;
    switch (player.GetTutorialState().GetStep())
    {
    case TutorialStep::MEET_GUIDE:
        return {"Talk to Mara, the village warden",
            "Accept basic quests before gathering for their rewards.",
            "Right-click Mara, then choose Talk. H opens your plan.", Destination::GUIDE};
    case TutorialStep::GATHER_LOG:
        if (const auto *quest = player.GetQuestJournal().TryGet(QuestId::GATHERING_BASICS);
            quest && quest->state == QuestState::AVAILABLE)
            return {"Talk to Mara to start Gathering Basics",
                "You can craft now. Only logs gathered after acceptance count.",
                "Accept Mining Basics too if you want Copper quest credit.", Destination::GUIDE};
        guide = {"Gather a normal Log for your first equipment",
            "Logs for sword " + Progress(count(ItemType::LOG), plan.normalLogs) +
                " | With shield " + Progress(count(ItemType::LOG), withShield.normalLogs),
            "Keep " + std::to_string(withShield.normalLogs) + " Logs if you also want a shield.", Destination::NORMAL_TREE};
        if (banked(ItemType::LOG))
            guide = {"Withdraw a Log for the workshop", guide.progress,
                "Your bank already holds timber; withdraw it first.", Destination::BANK};
        break;
    case TutorialStep::MAKE_PLANKS:
        guide = {"Make planks for your sword or keep gathering",
            count(ItemType::LOG) < withShield.normalLogs ?
                "Sword wood ready. One more normal Log covers a shield." :
                "Enough wood for a sword and a shield. Keep a sword plank.",
            "Mara counts normal Logs gathered after accepting her quest.", Destination::TABLE};
        if (count(ItemType::LOG) == 0)
            guide = {"Collect another normal Log", guide.progress,
                "Planks for the sword are still needed.", Destination::NORMAL_TREE};
        else if (banked(ItemType::LOG))
            guide = {"Withdraw timber before crafting", guide.progress,
                "Banked materials must be in your bag to use them.", Destination::BANK};
        break;
    case TutorialStep::MINE_ORES:
    {
        const auto bars = count(ItemType::BRONZE_BAR);
        const auto *mining = player.GetQuestJournal().TryGet(QuestId::MINING_BASICS);
        const auto copper = count(ItemType::COPPER_ORE) + plan.copperOre - OreNeeded(bars, plan.bronzeBars, ItemType::COPPER_ORE);
        const auto tin = count(ItemType::TIN_ORE) + plan.tinOre - OreNeeded(bars, plan.bronzeBars, ItemType::TIN_ORE);
        guide = {"Mine Copper and Tin for your Bronze sword",
            "Copper " + Progress(copper, plan.copperOre) + " | Tin " + Progress(tin, plan.tinOre),
            mining && mining->state == QuestState::AVAILABLE ?
                "Accept Mining Basics at Mara before mining for quest credit." :
                "Smelted bars count for crafting. Mining Basics is separate.",
            copper < plan.copperOre ? Destination::COPPER : Destination::TIN};
        break;
    }
    case TutorialStep::SMELT_BRONZE:
        guide = {"Smelt Bronze bars or keep mining for Mara",
            "Bronze bars " + Progress(count(ItemType::BRONZE_BAR), plan.bronzeBars),
            "Use Copper + Tin at the furnace. Save your plank.", Destination::FURNACE};
        if (banked(ItemType::COPPER_ORE, OreNeeded(count(ItemType::BRONZE_BAR), plan.bronzeBars, ItemType::COPPER_ORE)) ||
            banked(ItemType::TIN_ORE, OreNeeded(count(ItemType::BRONZE_BAR), plan.bronzeBars, ItemType::TIN_ORE)))
            guide = {"Withdraw your ore before smelting", guide.progress,
                "Banked materials must be in your bag to use them.", Destination::BANK};
        else if (!MaterialsReady(player, TutorialStep::MINE_ORES, crafting))
            guide = {"Replace the missing sword materials", guide.progress,
                "Each Bronze bar needs Copper and Tin.",
                count(ItemType::COPPER_ORE) < OreNeeded(count(ItemType::BRONZE_BAR), plan.bronzeBars, ItemType::COPPER_ORE) ?
                    Destination::COPPER : Destination::TIN};
        break;
    case TutorialStep::CRAFT_WEAPON:
        guide = {"Forge a Bronze sword at the furnace",
            std::to_string(plan.bronzeBars) + " Bronze bars + " + std::to_string(plan.woodenPlanks) + " Wooden plank",
            "Buying a sword from Mara is another way to prepare.", Destination::FURNACE};
        if (banked(ItemType::BRONZE_BAR, plan.bronzeBars) || banked(ItemType::WOODEN_PLANKS, plan.woodenPlanks))
            guide = {"Withdraw the sword materials", guide.progress,
                "Keep the bars and plank together in your bag.", Destination::BANK};
        else if (!MaterialsReady(player, TutorialStep::SMELT_BRONZE, crafting))
        {
            const bool oreReady = MaterialsReady(player, TutorialStep::MINE_ORES, crafting);
            guide = {oreReady ? "Smelt the remaining Bronze bars" : "Gather the missing sword ore", guide.progress,
                "The sword needs all its bars before forging.", oreReady ? Destination::FURNACE :
                count(ItemType::COPPER_ORE) < OreNeeded(count(ItemType::BRONZE_BAR), plan.bronzeBars, ItemType::COPPER_ORE) ?
                    Destination::COPPER : Destination::TIN};
        }
        else if (count(ItemType::WOODEN_PLANKS) < plan.woodenPlanks)
            guide = {banked(ItemType::LOG) ? "Withdraw timber for the sword plank" : "Make the remaining Wooden planks", guide.progress,
                "The sword also needs a Wooden plank.", banked(ItemType::LOG) ? Destination::BANK :
                    count(ItemType::LOG) > 0 ? Destination::TABLE : Destination::NORMAL_TREE};
        break;
    case TutorialStep::EQUIP_WEAPON:
        guide = {"Equip your Bronze sword",
            "Prepare your Bronze sword for combat.",
            "Left-click the sword in your bag to equip it.", Destination::NONE};
        if (banked(ItemType::BRONZE_SWORD))
            guide = {"Withdraw your Bronze sword", guide.progress,
                "Take it out of the bank, then left-click it in your bag.", Destination::BANK};
        else if (count(ItemType::BRONZE_SWORD) == 0)
            guide = {"Replace your Bronze sword", guide.progress,
                "Forge another at the furnace, or buy one from Mara.", Destination::FURNACE};
        break;
    case TutorialStep::SAFE_COMBAT:
        if (!CanCarryRewards(player, DevelopmentRewardTables::GetDevelopmentMonsterRewardTable()))
            return {"Make room for the first fight", "The Mossling's loot needs two free bag slots.",
                "Bank spare items before starting the fight.", Destination::BANK};
        return {"Defeat a creature and return safely",
            "Try a passive Mossling. Any kill counts.",
            "Keep two bag slots free for loot. Left-click food to heal.", Destination::MOSSLING};
    case TutorialStep::LOOT_AND_BANK:
        return {"Deposit an item in the bank",
            player.GetTutorialState().GetLessonLoot() == LessonLoot::DELIVERED ? "Loot delivered to your bag." :
            player.GetTutorialState().GetLessonLoot() == LessonLoot::NO_SPACE ? "Bag full. No loot delivered. Deposit a spare item." :
                "Bank a spare item now. Old deposits do not count.",
            "Keep your gathering tools when storing spare materials.", Destination::BANK};
    case TutorialStep::RETURN_AND_CHOOSE:
    {
        const auto *quest = player.GetQuestJournal().TryGet(QuestId::GATHERING_BASICS);
        const auto *definition = QuestDefinitionDatabase::TryGet(QuestId::GATHERING_BASICS);
        if (quest == nullptr || definition == nullptr)
            throw std::runtime_error("starter journey requires Gathering Basics");
        if (quest->state == QuestState::COMPLETED)
            return {"Return to Mara", "Your Gathering Basics reward is already claimed.",
                "Talk to Mara to finish the tutorial and choose your next activity.", Destination::GUIDE};
        if (quest->state == QuestState::ACTIVE)
            return ToolHint(player, {"Finish Gathering Basics, then return to Mara",
                "Normal Logs gathered " + Progress(quest->progress, definition->requiredAmount),
                "Only successful gathering after accepting counts.", Destination::NORMAL_TREE}, sources, crafting);
        if (quest->state == QuestState::READY_TO_COMPLETE &&
            !player.GetInventory().CanAddItem(definition->rewardItem, definition->rewardAmount))
            return {"Make room for your quest reward", "Gathering Basics is ready to claim.",
                "Bank spare items or part of a full stack, then return to Mara.", Destination::BANK};
        return {"Return to Mara and claim Gathering Basics",
            quest->state == QuestState::AVAILABLE ? "Accept the quest before gathering its normal Logs." : "Collect your reward and choose your next activity.",
            "Mining Basics offers a separate Copper-gathering reward.", Destination::GUIDE};
    }
    case TutorialStep::COMPLETE:
        return DescribeNextQuest(player, crafting, sources);
    }
    return ToolHint(player, std::move(guide), sources, crafting);
}

Guidance Describe(const Player &player, const CraftingSessionSnapshot *crafting, RecoverySources sources)
{
    auto guide = Lesson(player, crafting, sources);
    guide.basicQuests = "Logs " + BasicProgress(player, QuestId::GATHERING_BASICS) +
        " | Copper " + BasicProgress(player, QuestId::MINING_BASICS);
    if (const auto *quest = player.GetQuestJournal().TryGet(QuestId::SHIELD_OR_SHELTER))
    {
        if (quest->state == QuestState::ACTIVE)
            guide.shieldAdvice = "Shield or Shelter: craft a new shield, then choose Torren or Nessa.";
        else if (quest->state == QuestState::AVAILABLE || quest->state == QuestState::UNAVAILABLE)
            guide.shieldAdvice = quest->state == QuestState::UNAVAILABLE ?
                "Finish Tracks in the Ash. Accept Shield or Shelter before crafting." :
                "Accept Shield or Shelter at Torren first. Earlier shields don't count.";
    }
    return guide;
}
}

StarterJourney::Guidance StarterJourney::DescribeNextQuest(const Player &player,
    const CraftingSessionSnapshot *crafting, RecoverySources sources)
{
    QuestPresentationState presentation;
    presentation.Synchronize(player.GetQuestJournal());
    const auto *quest = presentation.GetSuggestedQuest();
    if (!quest && !std::all_of(presentation.GetQuests().begin(), presentation.GetQuests().end(),
            [](const auto &entry) { return entry.state == QuestState::COMPLETED; }))
        return {"Check your quest journal", "No quest is currently available.",
            "H keeps the starter material plan available.", Destination::NONE};
    if (quest == nullptr)
        return {"River Crossing complete", "The Cinder Warden has fallen. All local quests complete.",
            "Bank your rewards or return to the workshop.", Destination::NONE};
    const auto &definition = *QuestDefinitionDatabase::TryGet(quest->id);
    Guidance guide{quest->title, quest->guidance, quest->objective,
        Destination::QUEST_NPC, definition.giver.npcType, quest->id};
    guide.questDetails = QuestPresentationState::GetDetailLines(*quest);
    if (quest->state == QuestState::AVAILABLE)
    {
        guide.objective = "Start " + quest->title;
        return guide;
    }
    if (quest->state == QuestState::READY_TO_COMPLETE)
    {
        guide.objective = "Claim " + quest->title;
        const auto &alternate = definition.alternateCompletion;
        guide.alternateNpcTarget = alternate.npcType;
        const auto &bag = player.GetInventory();
        const bool hasAlternate = alternate.npcType != NpcType::NONE;
        const bool primaryFits = bag.CanAddItem(definition.rewardItem, definition.rewardAmount);
        const bool alternateFits = hasAlternate &&
            bag.CanAddItem(alternate.rewardItem, alternate.rewardAmount);
        if (!primaryFits && !alternateFits)
        {
            guide.objective = "Make room for " + quest->title;
            guide.instruction = "Bank spare items or part of a full stack, then claim.";
            guide.destination = Destination::BANK;
            guide.npcTarget = NpcType::NONE;
            guide.alternateNpcTarget = NpcType::NONE;
        }
        else if (hasAlternate && primaryFits != alternateFits)
        {
            // Capacity is advisory: keep both recipients and never choose a reward.
            const auto fits = primaryFits ?
                QuestPresentationState::RewardText(definition.rewardItem, definition.rewardAmount) :
                QuestPresentationState::RewardText(alternate.rewardItem, alternate.rewardAmount);
            guide.instruction = "Fits now: " + fits + ". Bank first for the other.";
        }
        else
            guide.instruction = hasAlternate ?
                "H or the Quest tab shows both reward choices." :
                "Reward: " + QuestPresentationState::RewardText(definition.rewardItem, definition.rewardAmount);
        return guide;
    }
    guide.instruction = QuestPresentationState::ProgressRule(definition.objectiveType);
    if (quest->id == QuestId::HEART_OF_THE_ASH)
    {
        guide.instruction = "Take food and healing tonics. Mara sells both.";
        guide.questDetails.insert(guide.questDetails.begin(),
            "Sell spare shields to Mara for tonic money. Keep yours equipped.");
    }
    switch (definition.objectiveType)
    {
    case QuestObjectiveType::TALK_TO_CHARACTER:
    case QuestObjectiveType::DEFEAT_CHARACTER:
        guide.npcTarget = definition.objectiveNpc;
        break;
    case QuestObjectiveType::GATHER_ITEM:
        guide.destination = definition.objectiveItem == ItemType::LOG ? Destination::NORMAL_TREE : Destination::COPPER;
        break;
    case QuestObjectiveType::CRAFT_ITEM:
    {
        const int planks = Amount(RecipeDatabase::Get(RecipeType::WOODEN_SHIELD), ItemType::WOODEN_PLANKS);
        const int perLog = RecipeDatabase::Get(RecipeType::WOODEN_PLANKS).GetOutputAmount();
        guide.destination = Destination::TABLE;
        const auto carriedPlanks = Carried(player, ItemType::WOODEN_PLANKS, crafting);
        // The story quest accepts any Wooden planks, not only those from
        // normal logs. Count only complete batches the player's skill permits.
        const auto plankPotential = [&](bool includeBank)
        {
            const auto quantity = [&](ItemType item)
            {
                return includeBank ? CountOwned(player, item, crafting) :
                    Carried(player, item, crafting);
            };
            auto total = quantity(ItemType::WOODEN_PLANKS);
            for (const auto type : {RecipeType::WOODEN_PLANKS,
                     RecipeType::OAK_PLANKS, RecipeType::WILLOW_PLANKS})
            {
                const auto &recipe = RecipeDatabase::Get(type);
                if (recipe.GetRequiredSkill() != SkillType::NONE &&
                    player.GetSkills().GetSkill(recipe.GetRequiredSkill()).GetLevel() <
                        recipe.GetRequiredLevel())
                    continue;
                if (recipe.GetOutputItem() != ItemType::WOODEN_PLANKS ||
                    recipe.GetRequiredStationType() != StationType::CRAFTING_TABLE ||
                    recipe.GetIngredients().size() != 1 ||
                    recipe.GetIngredients().front().amount <= 0)
                    continue;
                const auto &input = recipe.GetIngredients().front();
                total += (quantity(input.itemType) / input.amount) * recipe.GetOutputAmount();
            }
            return total;
        };
        const auto potential = plankPotential(false);
        const auto ownedPotential = plankPotential(true);
        if (potential < planks && ownedPotential >= planks)
        {
            guide.destination = Destination::BANK;
            guide.instruction = "Withdraw your planks or timber before crafting.";
        }
        else if (ownedPotential < planks)
        {
            guide.destination = Destination::NORMAL_TREE;
            guide.instruction = "Need " + std::to_string(planks) + " planks; normal Logs make " + std::to_string(perLog) + " each.";
        }
        else if (carriedPlanks < planks)
            guide.instruction = "Cut your usable timber into planks, then craft a new shield.";
        break;
    }
    }
    return ToolHint(player, std::move(guide), sources, crafting);
}
