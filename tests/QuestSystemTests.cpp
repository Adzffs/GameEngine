#include "TestSupport.h"
#include "../src/Inventory/Inventory.h"
#include "../src/Quest/QuestDefinitionDatabase.h"
#include "../src/Quest/QuestSystem.h"

#include <limits>
#include <type_traits>

namespace
{
    const QuestRecord *Gathering(const QuestJournal &journal)
    {
        return journal.TryGet(QuestId::GATHERING_BASICS);
    }
    std::vector<QuestRecord> Records(
        QuestState gatheringState, int gatheringProgress,
        QuestState miningState = QuestState::AVAILABLE, int miningProgress = 0)
    {
        return {{QuestId::GATHERING_BASICS, gatheringState, gatheringProgress},
                {QuestId::MINING_BASICS, miningState, miningProgress},
                {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0},
                {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0},
                {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0},
                {QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0}};
    }
}

struct QuestJournalTestAccess
{
    static QuestJournal FromDefinitions(
        const std::vector<QuestDefinition> &definitions)
    {
        return QuestJournal(definitions);
    }
    static void ActivateAll(QuestJournal &journal)
    {
        for (auto &[id, record] : journal.records)
            record.state = QuestState::ACTIVE;
    }
};

struct QuestSystemTestAccess
{
    static std::vector<QuestId> RecordGathered(
        QuestJournal &journal, ItemType itemType, int quantity,
        const std::vector<QuestDefinition> &definitions)
    {
        return QuestSystem::RecordGatheredAgainstDefinitions(
            journal, itemType, quantity, definitions);
    }
    static std::vector<QuestId> RecordTalkedTo(
        QuestJournal &journal, NpcType npcType,
        const std::vector<QuestDefinition> &definitions)
    {
        return QuestSystem::RecordTalkedToAgainstDefinitions(
            journal, npcType, definitions);
    }
    static std::vector<QuestId> RecordCrafted(
        QuestJournal &journal, ItemType itemType, int quantity,
        const std::vector<QuestDefinition> &definitions)
    {
        return QuestSystem::RecordCraftedAgainstDefinitions(
            journal, itemType, quantity, definitions);
    }
    static bool CompleteWithReward(QuestJournal &journal, QuestId questId,
        Inventory &inventory, ItemType rewardItem, int rewardAmount)
    {
        return QuestSystem::CompleteWithReward(
            journal, questId, inventory, rewardItem, rewardAmount);
    }
    static std::vector<QuestId> RecordDefeated(
        QuestJournal &journal, NpcType npcType, int quantity,
        const std::vector<QuestDefinition> &definitions)
    {
        return QuestSystem::RecordDefeatedAgainstDefinitions(
            journal, npcType, quantity, definitions);
    }
};

namespace
{
    std::vector<QuestRecord> Snapshot(const QuestJournal &journal)
    {
        std::vector<QuestRecord> records;
        for (const auto &[id, record] : journal.GetRecords())
            records.push_back(record);
        return records;
    }

    void CheckStoryRewards(TestContext &test, bool shieldAlternate,
        bool heartAlternate)
    {
        constexpr auto tracks = QuestId::TRACKS_IN_THE_ASH;
        constexpr auto shield = QuestId::SHIELD_OR_SHELTER;
        constexpr auto fangs = QuestId::FANGS_AT_THE_GATE;
        constexpr auto heart = QuestId::HEART_OF_THE_ASH;
        QuestJournal journal;
        Inventory bag;
        const auto claim = [&](QuestId id, bool alternate)
        {
            if (!alternate) return QuestSystem::Complete(journal, id, bag);
            const auto &reward = QuestDefinitionDatabase::TryGet(id)->alternateCompletion;
            return QuestSystemTestAccess::CompleteWithReward(journal, id, bag,
                reward.rewardItem, reward.rewardAmount);
        };
        test.Expect(!QuestSystem::Accept(journal, shield) &&
            QuestSystem::RecordCrafted(journal, ItemType::WOODEN_SHIELD, 1).empty() &&
            QuestSystem::Accept(journal, tracks) &&
            QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT) ==
                std::vector<QuestId>{tracks} &&
            journal.TryGet(shield)->state == QuestState::UNAVAILABLE &&
            claim(tracks, false) && bag.GetItemAmount(ItemType::COINS) == 15 &&
            QuestSystem::Accept(journal, shield),
            "Story starts with a real prerequisite and no pre-acceptance craft credit");
        test.Expect(QuestSystem::RecordCrafted(journal, ItemType::WOODEN_SHIELD, 1) ==
                std::vector<QuestId>{shield} &&
            bag.RemoveItem(ItemType::COINS, 15),
            "Shield craft becomes ready; spend the earlier coin reward");
        test.Expect(bag.AddItem(ItemType::LOG, Inventory::SlotCount),
            "Fill the bag with non-stackable logs");
        test.Expect(!claim(shield, shieldAlternate) &&
            journal.TryGet(shield)->state == QuestState::READY_TO_COMPLETE &&
            journal.TryGet(fangs)->state == QuestState::UNAVAILABLE &&
            bag.GetItemAmount(ItemType::LOG) == Inventory::SlotCount &&
            bag.GetItemAmount(ItemType::COINS) == 0 &&
            bag.GetItemAmount(ItemType::COOKED_MEAT) == 0,
            "Failed choice reward preserves bag, ready state and successor lock");
        const auto ready = Snapshot(journal);
        test.Expect(QuestSystem::TryRestore(journal, ready) &&
            bag.RemoveItem(ItemType::LOG, Inventory::SlotCount) &&
            claim(shield, shieldAlternate) &&
            !claim(shield, !shieldAlternate) &&
            bag.GetItemAmount(ItemType::COINS) == (shieldAlternate ? 0 : 25) &&
            bag.GetItemAmount(ItemType::COOKED_MEAT) == (shieldAlternate ? 3 : 0) &&
            QuestSystem::Accept(journal, fangs),
            "Restored ready reward can be claimed once after banking space");
        test.Expect(QuestSystem::RecordDefeated(journal,
                NpcType::ELITE_DEVELOPMENT_MONSTER, 1).empty() &&
            QuestSystem::RecordDefeated(journal,
                NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER, 2) ==
                    std::vector<QuestId>{fangs} &&
            journal.TryGet(fangs)->progress == 2 &&
            QuestSystem::RecordDefeated(journal,
                NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER, 1) ==
                    std::vector<QuestId>{fangs} &&
            claim(fangs, false) &&
            bag.GetItemAmount(ItemType::COOKED_MEAT) == (shieldAlternate ? 8 : 5) &&
            QuestSystem::Accept(journal, heart),
            "Only accepted Ashfang kills count; claim unlocks the final chapter");
        test.Expect(QuestSystem::RecordDefeated(journal,
                NpcType::ELITE_DEVELOPMENT_MONSTER, 1) ==
                    std::vector<QuestId>{heart} &&
            claim(heart, heartAlternate) &&
            bag.GetItemAmount(ItemType::COINS) ==
                (shieldAlternate ? 0 : 25) + (heartAlternate ? 0 : 75) &&
            bag.GetItemAmount(ItemType::STEEL_BAR) == (heartAlternate ? 2 : 0),
            "Final encounter grants the selected reward only");
        const auto completed = Snapshot(journal);
        test.Expect(QuestSystem::TryRestore(journal, completed) &&
            !claim(tracks, false) && !claim(shield, false) && !claim(shield, true) &&
            !claim(fangs, false) && !claim(heart, false) && !claim(heart, true) &&
            bag.GetItemAmount(ItemType::COINS) ==
                (shieldAlternate ? 0 : 25) + (heartAlternate ? 0 : 75) &&
            bag.GetItemAmount(ItemType::COOKED_MEAT) == (shieldAlternate ? 8 : 5) &&
            bag.GetItemAmount(ItemType::STEEL_BAR) == (heartAlternate ? 2 : 0),
            "Restored completed story cannot pay any reward twice");
    }
}

int main()
{
    TestContext test;
    for (bool shieldAlternate : {false, true})
        for (bool heartAlternate : {false, true})
            CheckStoryRewards(test, shieldAlternate, heartAlternate);
    static_assert(std::is_same_v<
        decltype(std::declval<const QuestJournal &>().GetRecords()),
        const std::map<QuestId, QuestRecord> &>);
    QuestJournal journal;
    const QuestRecord *initial = Gathering(journal);
    test.Expect(initial != nullptr && initial->state == QuestState::AVAILABLE &&
                    initial->progress == 0 && journal.GetRecords().size() == 6 &&
                    journal.TryGet(QuestId::MINING_BASICS)->state == QuestState::AVAILABLE &&
                    journal.TryGet(QuestId::SHIELD_OR_SHELTER)->state ==
                        QuestState::UNAVAILABLE &&
                    journal.TryGet(QuestId::FANGS_AT_THE_GATE)->state ==
                        QuestState::UNAVAILABLE &&
                    journal.TryGet(QuestId::HEART_OF_THE_ASH)->state ==
                        QuestState::UNAVAILABLE,
                "Default journal derives canonical initial records");
    QuestJournal storyArc;
    test.Expect(QuestSystem::TryRestore(storyArc, {
                    {QuestId::GATHERING_BASICS, QuestState::AVAILABLE, 0},
                    {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0},
                    {QuestId::TRACKS_IN_THE_ASH,
                        QuestState::READY_TO_COMPLETE, 1},
                    {QuestId::SHIELD_OR_SHELTER, QuestState::UNAVAILABLE, 0},
                    {QuestId::FANGS_AT_THE_GATE, QuestState::UNAVAILABLE, 0},
                    {QuestId::HEART_OF_THE_ASH, QuestState::UNAVAILABLE, 0}}),
                "Story unlock fixture restores");
    Inventory storyRewards;
    test.Expect(QuestSystem::Complete(storyArc, QuestId::TRACKS_IN_THE_ASH,
                    storyRewards) &&
                    storyArc.TryGet(QuestId::SHIELD_OR_SHELTER)->state ==
                        QuestState::AVAILABLE &&
                    QuestSystem::Accept(storyArc, QuestId::SHIELD_OR_SHELTER) &&
                    !QuestSystem::RecordCrafted(storyArc,
                        ItemType::WOODEN_SHIELD, 1).empty() &&
                    QuestSystem::Complete(storyArc, QuestId::SHIELD_OR_SHELTER,
                        storyRewards) &&
                    storyArc.TryGet(QuestId::FANGS_AT_THE_GATE)->state ==
                        QuestState::AVAILABLE &&
                    QuestSystem::Accept(storyArc, QuestId::FANGS_AT_THE_GATE) &&
                    !QuestSystem::RecordDefeated(storyArc,
                        NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER, 3).empty() &&
                    QuestSystem::Complete(storyArc, QuestId::FANGS_AT_THE_GATE,
                        storyRewards) &&
                    storyArc.TryGet(QuestId::HEART_OF_THE_ASH)->state ==
                        QuestState::AVAILABLE,
                "Completing each story chapter unlocks the next authored quest");
    test.Expect(QuestSystem::Accept(journal, QuestId::GATHERING_BASICS) &&
                    !QuestSystem::Accept(journal, QuestId::GATHERING_BASICS) &&
                    !QuestSystem::Accept(journal, static_cast<QuestId>(999)),
                "Generic Accept succeeds exactly once and rejects unknown ID");
    test.Expect(QuestSystem::RecordGathered(journal, ItemType::OAK_LOG, 1).empty() &&
                    QuestSystem::RecordGathered(journal, ItemType::WILLOW_LOG, 1).empty() &&
                    QuestSystem::RecordGathered(journal, ItemType::LOG, 0).empty() &&
                    QuestSystem::RecordGathered(journal, ItemType::LOG, -1).empty(),
                "Other logs and non-positive quantities do not progress");
    const auto changed = QuestSystem::RecordGathered(journal, ItemType::LOG, 6);
    test.Expect(changed == std::vector<QuestId>{QuestId::GATHERING_BASICS} &&
                    Gathering(journal)->progress == 6 &&
                    Gathering(journal)->state == QuestState::ACTIVE,
                "Quantity-based progress reports deterministic changed IDs");
    QuestSystem::RecordGathered(journal, ItemType::LOG, 100);
    test.Expect(Gathering(journal)->progress == 10 &&
                    Gathering(journal)->state == QuestState::READY_TO_COMPLETE,
                "Oversized quantity caps directly and transitions once");

    Inventory inventory;
    test.Expect(QuestSystem::Complete(
                    journal, QuestId::GATHERING_BASICS, inventory) &&
                    inventory.GetItemAmount(ItemType::COINS) == 10,
                "Generic completion grants exact reward");
    test.Expect(!QuestSystem::Complete(
                    journal, QuestId::GATHERING_BASICS, inventory) &&
                    inventory.GetItemAmount(ItemType::COINS) == 10,
                "Completion cannot reward twice");

    QuestJournal restored;
    test.Expect(QuestSystem::TryRestore(restored, Records(
                    QuestState::ACTIVE, 4)) &&
                    Gathering(restored)->progress == 4,
                "Transactional restoration accepts complete valid schema");
    const QuestRecord before = *Gathering(restored);
    const std::vector<std::vector<QuestRecord>> rejected{
        {{QuestId::NONE, QuestState::AVAILABLE, 0}},
        {{static_cast<QuestId>(999), QuestState::AVAILABLE, 0}},
        {{QuestId::GATHERING_BASICS, QuestState::ACTIVE, 10},
         {QuestId::MINING_BASICS, QuestState::AVAILABLE, 0},
         {QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0},
         {QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0},
         {QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0}},
        {},
        {{QuestId::GATHERING_BASICS, QuestState::ACTIVE, 4},
         {QuestId::GATHERING_BASICS, QuestState::ACTIVE, 4}}};
    for (const auto &records : rejected)
    {
        test.Expect(!QuestSystem::TryRestore(restored, records) &&
                        Gathering(restored)->state == before.state &&
                        Gathering(restored)->progress == before.progress,
                    "Each failed restoration leaves journal unchanged");
    }

    QuestJournal fullJournal;
    QuestSystem::TryRestore(fullJournal, Records(
        QuestState::READY_TO_COMPLETE, 10));
    Inventory full;
    for (int index = 0; index < Inventory::SlotCount; ++index)
        full.AddItem(ItemType::LOG, 1);
    test.Expect(!QuestSystem::Complete(fullJournal,
                    QuestId::GATHERING_BASICS, full) &&
                    Gathering(fullJournal)->state == QuestState::READY_TO_COMPLETE &&
                    full.GetItemAmount(ItemType::COINS) == 0,
                "Atomic reward failure preserves inventory and quest state");

    QuestDefinition first = *QuestDefinitionDatabase::TryGet(
        QuestId::GATHERING_BASICS);
    QuestDefinition second = first;
    first.id = static_cast<QuestId>(2);
    second.id = static_cast<QuestId>(3);
    std::vector<QuestDefinition> synthetic{first, second};
    QuestJournal multiple = QuestJournalTestAccess::FromDefinitions(synthetic);
    QuestJournalTestAccess::ActivateAll(multiple);
    const auto syntheticChanged = QuestSystemTestAccess::RecordGathered(
        multiple, ItemType::LOG, 1, synthetic);
    test.Expect(syntheticChanged == std::vector<QuestId>{
                    static_cast<QuestId>(2), static_cast<QuestId>(3)} &&
                    multiple.TryGet(static_cast<QuestId>(2))->progress == 1 &&
                    multiple.TryGet(static_cast<QuestId>(3))->progress == 1,
                "Multiple matching synthetic records progress in canonical order");

    QuestDefinition investigation = first;
    investigation.objectiveType = QuestObjectiveType::TALK_TO_CHARACTER;
    investigation.objectiveItem = ItemType::NONE;
    investigation.objectiveNpc = NpcType::SERA_FLINT;
    investigation.objectiveText = "Ask Sera about the tracks";
    investigation.requiredAmount = 1;
    std::vector<QuestDefinition> investigationDefinitions{investigation};
    QuestJournal investigationJournal =
        QuestJournalTestAccess::FromDefinitions(investigationDefinitions);
    QuestJournalTestAccess::ActivateAll(investigationJournal);
    test.Expect(
        QuestSystemTestAccess::RecordTalkedTo(investigationJournal,
            NpcType::BRANN_DEEPWELL, investigationDefinitions).empty() &&
        investigationJournal.TryGet(investigation.id)->progress == 0,
        "Talking to the wrong character does not advance an investigation");
    const auto investigated = QuestSystemTestAccess::RecordTalkedTo(
        investigationJournal, NpcType::SERA_FLINT, investigationDefinitions);
    test.Expect(investigated == std::vector<QuestId>{investigation.id} &&
                    investigationJournal.TryGet(investigation.id)->progress == 1 &&
                    investigationJournal.TryGet(investigation.id)->state ==
                        QuestState::READY_TO_COMPLETE,
                "Talking to the authored character completes an investigation objective");

    QuestDefinition crafting = first;
    crafting.objectiveType = QuestObjectiveType::CRAFT_ITEM;
    crafting.objectiveItem = ItemType::WOODEN_PLANKS;
    crafting.requiredAmount = 4;
    std::vector<QuestDefinition> craftingDefinitions{crafting};
    QuestJournal craftingJournal =
        QuestJournalTestAccess::FromDefinitions(craftingDefinitions);
    QuestJournalTestAccess::ActivateAll(craftingJournal);
    test.Expect(QuestSystemTestAccess::RecordCrafted(craftingJournal,
                    ItemType::LOG, 4, craftingDefinitions).empty() &&
                    QuestSystemTestAccess::RecordCrafted(craftingJournal,
                    ItemType::WOODEN_PLANKS, 0, craftingDefinitions).empty(),
                "Wrong outputs and failed crafts do not advance crafting objectives");
    QuestSystemTestAccess::RecordCrafted(craftingJournal,
        ItemType::WOODEN_PLANKS, 2, craftingDefinitions);
    const auto crafted = QuestSystemTestAccess::RecordCrafted(craftingJournal,
        ItemType::WOODEN_PLANKS, 5, craftingDefinitions);
    test.Expect(crafted == std::vector<QuestId>{crafting.id} &&
                    craftingJournal.TryGet(crafting.id)->progress == 4 &&
                    craftingJournal.TryGet(crafting.id)->state ==
                        QuestState::READY_TO_COMPLETE,
                "Successful crafted output advances and caps a crafting objective");

    QuestJournal largeCraft = QuestJournalTestAccess::FromDefinitions(craftingDefinitions);
    QuestJournalTestAccess::ActivateAll(largeCraft);
    QuestSystemTestAccess::RecordCrafted(largeCraft,
        ItemType::WOODEN_PLANKS, 2, craftingDefinitions);
    test.Expect(QuestSystemTestAccess::RecordCrafted(largeCraft,
                    ItemType::WOODEN_PLANKS, std::numeric_limits<int>::max(),
                    craftingDefinitions) == std::vector<QuestId>{crafting.id} &&
                    largeCraft.TryGet(crafting.id)->progress == 4 &&
                    largeCraft.TryGet(crafting.id)->state == QuestState::READY_TO_COMPLETE &&
                    QuestSystemTestAccess::RecordCrafted(largeCraft,
                        ItemType::WOODEN_PLANKS, 1, craftingDefinitions).empty(),
                "Large positive craft quantity caps without overflow or duplicate progress");

    QuestJournal choiceJournal;
    QuestSystem::TryRestore(choiceJournal, Records(
        QuestState::READY_TO_COMPLETE, 10));
    Inventory choiceInventory;
    test.Expect(QuestSystemTestAccess::CompleteWithReward(choiceJournal,
                    QuestId::GATHERING_BASICS, choiceInventory,
                    ItemType::COOKED_MEAT, 3) &&
                    choiceInventory.GetItemAmount(ItemType::COOKED_MEAT) == 3 &&
                    choiceInventory.GetItemAmount(ItemType::COINS) == 0 &&
                    !QuestSystem::Complete(choiceJournal,
                        QuestId::GATHERING_BASICS, choiceInventory),
                "A chosen alternate reward completes once and blocks the other outcome");

    QuestDefinition combat = first;
    combat.objectiveType = QuestObjectiveType::DEFEAT_CHARACTER;
    combat.objectiveItem = ItemType::NONE;
    combat.objectiveNpc = NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER;
    combat.objectiveText = "Defeat three Ashfangs on the east road";
    combat.requiredAmount = 3;
    std::vector<QuestDefinition> combatDefinitions{combat};
    QuestJournal combatJournal =
        QuestJournalTestAccess::FromDefinitions(combatDefinitions);
    QuestJournalTestAccess::ActivateAll(combatJournal);
    test.Expect(QuestSystemTestAccess::RecordDefeated(combatJournal,
                    NpcType::PASSIVE_DEVELOPMENT_MONSTER, 3,
                    combatDefinitions).empty() &&
                    QuestSystemTestAccess::RecordDefeated(combatJournal,
                    NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER, 0,
                    combatDefinitions).empty(),
                "Wrong enemies and invalid kill counts do not advance combat objectives");
    QuestSystemTestAccess::RecordDefeated(combatJournal,
        NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER, 1, combatDefinitions);
    const auto defeated = QuestSystemTestAccess::RecordDefeated(combatJournal,
        NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER, 5, combatDefinitions);
    test.Expect(defeated == std::vector<QuestId>{combat.id} &&
                    combatJournal.TryGet(combat.id)->progress == 3 &&
                    combatJournal.TryGet(combat.id)->state ==
                        QuestState::READY_TO_COMPLETE,
                "Authored enemy defeats advance and cap combat objectives");
    return test.Finish();
}
