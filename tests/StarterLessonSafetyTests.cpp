#include "TestSupport.h"
#include "../src/Core/RandomSource.h"
#include "../src/Player/Player.h"
#include "../src/Quest/QuestSystem.h"
#include "../src/Reward/DevelopmentRewardTables.h"
#include "../src/Tutorial/StarterJourney.h"
#include "../src/Tutorial/PracticeGuidance.h"
#include "../src/World/World.h"

#include <algorithm>
#include <limits>
#include <memory>
#include <string>

namespace
{
    using StarterJourney::Describe;
    using Destination = StarterJourney::Destination;
    constexpr auto wood = QuestId::GATHERING_BASICS;
    constexpr auto mine = QuestId::MINING_BASICS;
    constexpr auto axe = ItemType::BRONZE_AXE;
    constexpr auto pick = ItemType::BRONZE_PICKAXE;

    Player &Fresh(World &world, TutorialStep step)
    {
        auto &player = dynamic_cast<Player &>(*world.GetEntityByID(world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
        player.GetTutorialState().TryRestore(step, false);
        return player;
    }

    int Slot(const Player &player, ItemType type)
    {
        const auto &slots = player.GetInventory().GetSlots();
        for (int i = 0; i < Inventory::SlotCount; ++i)
            if (slots[i].GetItemType() == type) return i;
        return -1;
    }

    bool Has(const std::string &text, const std::string &part)
    {
        return text.find(part) != std::string::npos;
    }

    void CheckJournal(TestContext &test)
    {
        for (int mask = 0; mask < 4; ++mask)
        {
            World world(71U);
            auto &p = Fresh(world, TutorialStep::GATHER_LOG);
            auto &journal = p.GetQuestJournal();
            if (mask & 1) QuestSystem::Accept(journal, wood);
            if (mask & 2) QuestSystem::Accept(journal, mine);
            if (!(mask & 1))
                test.Expect(Describe(p).destination == Destination::GUIDE, "Explain missed acceptance at Mara");
            QuestSystem::RecordGathered(journal, ItemType::OAK_LOG, 2);
            QuestSystem::RecordGathered(journal, ItemType::WILLOW_LOG, 3);
            QuestSystem::RecordGathered(journal, ItemType::LOG, 1);
            QuestSystem::RecordGathered(journal, ItemType::COPPER_ORE, 3);
            p.GetInventory().AddItem(ItemType::LOG, 1);
            world.Update();
            const auto one = Describe(p);
            test.Expect(one.destination == Destination::TABLE && Has(one.progress, "One more normal Log") &&
                Has(one.basicQuests, mask & 1 ? "Logs 1/10" : "Logs Accept") &&
                Has(one.basicQuests, mask & 2 ? "Copper 3/5" : "Copper Accept"),
                "Crafting readiness and two independent quest counters at one log");
            if (!(mask & 1)) QuestSystem::Accept(journal, wood);
            p.GetBank().TryDeposit(p.GetInventory(), Slot(p, ItemType::LOG), 1);
            test.Expect(Describe(p).destination == Destination::BANK &&
                Has(Describe(p).basicQuests, mask & 1 ? "Logs 1/10" : "Logs 0/10"),
                "Banking and late acceptance cannot manufacture credit");
            QuestSystem::RecordGathered(journal, ItemType::LOG, 10);
            test.Expect(Has(Describe(p).basicQuests, "Logs Claim"), "Ready to claim");
            test.Expect(QuestSystem::Complete(journal, wood, p.GetInventory()) &&
                !QuestSystem::Complete(journal, wood, p.GetInventory()) &&
                Has(Describe(p).basicQuests, "Logs Paid") && p.GetInventory().GetItemAmount(ItemType::COINS) == 10,
                "A paid quest cannot be paid twice");
            QuestSystem::Accept(journal, QuestId::TRACKS_IN_THE_ASH);
            QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT);
            QuestSystem::Complete(journal, QuestId::TRACKS_IN_THE_ASH, p.GetInventory());
            QuestSystem::RecordCrafted(journal, ItemType::WOODEN_SHIELD, 1);
            test.Expect(Has(Describe(p).shieldAdvice, "Earlier shields") &&
                QuestSystem::Accept(journal, QuestId::SHIELD_OR_SHELTER) &&
                Has(Describe(p).shieldAdvice, "craft a new shield"),
                "A shield made before acceptance cannot stand in for the requested craft");
        }
    }

    void CheckTools(TestContext &test)
    {
        World world(73U);
        auto &p = Fresh(world, TutorialStep::GATHER_LOG);
        auto &bag = p.GetInventory();
        QuestSystem::Accept(p.GetQuestJournal(), wood);
        p.GetPosition().SetPosition(2, 3);
        world.EnqueueCommand(DropInventoryItemCommand{p.GetID(), Slot(p, pick), 1});
        world.Update();
        test.Expect(world.GetGroundItems().empty() && bag.HasItem(pick) &&
            p.GetTutorialState().ProtectedToolNotice() == 1, "Refuse a last-tool drop and signal why");
        bag.AddItem(ItemType::IRON_AXE, 1);
        test.Expect(StarterJourney::ProtectsLastTool(p, axe, 1), "An unusable upgrade cannot replace the axe");
        bag.AddItem(axe, 1);
        world.EnqueueCommand(NpcInteractionCommand{p.GetID(), 1, NpcInteractionType::TRADE});
        world.Update();
        const auto *session = world.GetActiveShopSession(p.GetID());
        test.Expect(session != nullptr, "Mara opens trade");
        if (!session) return;
        const auto id = session->sessionId;
        for (int i = 0; i < 2; ++i)
            world.EnqueueCommand(ShopSellCommand{p.GetID(), id, axe, 1});
        world.EnqueueCommand(ShopSellCommand{p.GetID(), id, pick, 1});
        world.Update();
        test.Expect(bag.GetItemAmount(axe) == 1 && bag.GetItemAmount(pick) == 1 &&
            bag.GetItemAmount(ItemType::COINS) == 10 && world.GetShopTransactionEvents().size() == 1,
            "Re-evaluate queued sales at commit and pay for the surplus only");
        p.GetBank().TryDeposit(bag, Slot(p, axe), 1);
        test.Expect(Describe(p).destination == Destination::BANK, "Prefer usable banked equipment");
        p.GetSkills().AddXP(SkillType::WOODCUTTING, 100000);
        test.Expect(Has(Describe(p).instruction, "Iron axe") &&
            !StarterJourney::ProtectsLastTool(p, ItemType::IRON_AXE, 1), "Carried upgrade and usable banked spare");
        p.GetTutorialState().Skip();
        test.Expect(!StarterJourney::ProtectsLastTool(p, pick, 1), "Protection ends with the lesson");

        auto &old = Fresh(world, TutorialStep::GATHER_LOG);
        QuestSystem::Accept(old.GetQuestJournal(), wood);
        old.GetInventory().RemoveItem(axe, 1);
        old.GetInventory().RemoveItem(pick, 1);
        old.GetInventory().AddItem(ItemType::COINS, 20);
        test.Expect(Has(Describe(old).instruction, "Tracks in the Ash"), "Point an old save to the available side task");
        QuestSystem::Accept(old.GetQuestJournal(), QuestId::TRACKS_IN_THE_ASH);
        test.Expect(Describe(old).npcTarget == NpcType::SERA_FLINT, "Active side task directs to Sera");
        const PlayerRecoveryPile pile{old.GetID(), Position(7, 5), {{axe, 1}}, 500};
        const std::vector<GroundItem> drops{{4, pick, 1, Position(3, 4)}};
        test.Expect(Has(Describe(old, nullptr, {&pile, &drops}).instruction, "(7, 5)"),
            "Tell the player about their own recovery pile");
        const PlayerRecoveryPile oversized{old.GetID(), Position(7, 5),
            {{ItemType::LOG, 30}, {axe, 1}, {pick, 1}}, 500};
        const auto trip = Describe(old, nullptr, {&oversized, &drops});
        test.Expect(trip.destination == Destination::NONE &&
            Has(trip.instruction, "Collect what fits") && Has(trip.instruction, "(7, 5)"),
            "An oversized old pile points to successive recovery trips");
        test.Expect(old.GetInventory().AddItem(ItemType::COAL, Inventory::SlotCount - 1),
            "Fill every free slot before the legacy recovery hint");
        const auto blocked = Describe(old, nullptr, {&oversized, &drops});
        test.Expect(blocked.destination == Destination::BANK &&
            Has(blocked.objective, "recovery trip") && !old.GetInventory().HasItem(axe) &&
            !old.GetInventory().HasItem(pick) && oversized.items.front().quantity == 30,
            "Full bag redirects to storage without claiming or changing the pile");
        test.Expect(old.GetInventory().RemoveItem(ItemType::COAL, Inventory::SlotCount - 1),
            "Restore the original bag for the following guidance fixtures");
        old.GetTutorialState().TryRestore(TutorialStep::MINE_ORES, false);
        test.Expect(Has(Describe(old, nullptr, {&pile, &drops}).instruction, "(3, 4)"),
            "A dropped pickaxe can be found without buying one");
        old.GetInventory().AddItem(ItemType::COINS, 5);
        test.Expect(Has(Describe(old).instruction, "trade") && !old.GetInventory().HasItem(pick),
            "Show an affordable purchase without creating equipment");
    }

    void CheckToolFunding(TestContext &test)
    {
        World world(77U);
        auto &p = Fresh(world, TutorialStep::GATHER_LOG);
        auto &bag = p.GetInventory();
        auto &journal = p.GetQuestJournal();
        bag = Inventory{};
        QuestSystem::Accept(journal, wood);
        QuestSystem::Accept(journal, mine);
        QuestSystem::RecordGathered(journal, ItemType::LOG, 10);
        QuestSystem::RecordGathered(journal, ItemType::COPPER_ORE, 5);
        test.Expect(Has(Describe(p).instruction, "Claim Gathering Basics") &&
            bag.GetItemAmount(ItemType::COINS) == 0,
            "Prefer an earned basic reward over a new recovery side task");
        test.Expect(bag.AddItem(ItemType::WOODEN_SHIELD, Inventory::SlotCount),
            "Fill the bag without timber or a coin stack");
        test.Expect(Describe(p).destination == Destination::BANK &&
            journal.TryGet(wood)->state == QuestState::READY_TO_COMPLETE,
            "A blocked recovery reward directs to the bank without paying");
        bag = Inventory{};
        test.Expect(QuestSystem::Complete(journal, wood, bag) &&
            Has(Describe(p).instruction, "Claim Mining Basics"),
            "After one reward, direct to the other earned basic reward");
        test.Expect(QuestSystem::Complete(journal, mine, bag) &&
            Has(Describe(p).instruction, "Tracks in the Ash"),
            "Already paid basic rewards are not offered again");
        QuestSystem::Accept(journal, QuestId::TRACKS_IN_THE_ASH);
        QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT);
        test.Expect(QuestSystem::Complete(journal, QuestId::TRACKS_IN_THE_ASH, bag) &&
            Has(Describe(p).instruction, "trade"), "Actual funds allow the replacement purchase");
        bag = Inventory{};
        test.Expect(Describe(p).destination == Destination::GUIDE &&
            Has(Describe(p).instruction, "I have lost both gathering tools") &&
            !bag.HasItem(axe) && !bag.HasItem(pick),
            "Exhausted recovery state directs to Mara without promising or issuing a loan");
        CraftingSessionSnapshot crafting;
        crafting.actorEntityID = p.GetID();
        crafting.cursor.SetItem(axe, 1);
        test.Expect(Describe(p, &crafting).destination == Destination::NONE &&
            Has(Describe(p, &crafting).instruction, "Return crafting items"),
            "A held crafting tool must be recovered before asking for a loan");
        crafting.cursor.SetItem(pick, 1);
        test.Expect(Has(Describe(p, &crafting).instruction, "Return your crafting tool"),
            "The other family held in crafting is a funding source");
        crafting.actorEntityID = p.GetID() + 1;
        test.Expect(Describe(p, &crafting).destination == Destination::GUIDE &&
            Has(Describe(p, &crafting).instruction, "I have lost both gathering tools"),
            "A different actor's crafting holdings cannot block the recovery hint");
        const PlayerRecoveryPile funds{p.GetID(), Position(7, 5), {{ItemType::COINS, 25}}, 500};
        test.Expect(Has(Describe(p, nullptr, {&funds, nullptr}).instruction, "(7, 5)"),
            "Recover existing personal funds instead of requesting loaned tools");
        const PlayerRecoveryPile foreignFunds{p.GetID() + 1, Position(7, 5), {{ItemType::COINS, 25}}, 500};
        test.Expect(Has(Describe(p, nullptr, {&foreignFunds, nullptr}).instruction, "I have lost both gathering tools"),
            "Another actor's money is not an owned funding source");
        test.Expect(bag.AddItem(ItemType::WOODEN_SHIELD, 3) &&
            Has(Describe(p).instruction, "sell it to Mara") &&
            bag.GetItemAmount(ItemType::WOODEN_SHIELD) == 3,
            "Actual saleable equipment is a voluntary funding route, not an automatic sale");
        bag = Inventory{};
        test.Expect(bag.AddItem(ItemType::HEALING_TONIC, 1) &&
            p.GetBank().TryDeposit(bag, Slot(p, ItemType::HEALING_TONIC), 1) &&
            Describe(p).destination == Destination::BANK &&
            Has(Describe(p).instruction, "Withdraw spare"),
            "Banked saleable supplies are not mistaken for an exhausted character");
        test.Expect(p.GetBank().TryWithdraw(bag, ItemType::HEALING_TONIC, 1),
            "Restore the test bank before testing ordinary resource funding");
        bag = Inventory{};
        test.Expect(bag.AddItem(ItemType::COAL, 1) &&
            Has(Describe(p).instruction, "Sell spare Coal"),
            "Suggest an actual saleable resource without creating money");
        test.Expect(p.GetBank().TryDeposit(bag, Slot(p, ItemType::COAL), 1) &&
            Describe(p).destination == Destination::BANK &&
            Has(Describe(p).instruction, "Withdraw spare Coal"),
            "Banked saleable resources get a withdrawal hint");
        test.Expect(bag.GetItemAmount(ItemType::COINS) == 0 &&
            p.GetBank().GetItemAmount(ItemType::COAL) == 1 &&
            !bag.HasItem(axe) && !bag.HasItem(pick),
            "Funding hints are read-only and never grant replacement items");
    }

    void CheckAlternateToolFunding(TestContext &test)
    {
        for (const bool missingAxe : {true, false})
        {
            World world(78U);
            auto &p = Fresh(world, missingAxe ? TutorialStep::GATHER_LOG : TutorialStep::MINE_ORES);
            auto &bag = p.GetInventory();
            auto &journal = p.GetQuestJournal();
            bag = Inventory{};
            QuestSystem::Accept(journal, wood);
            QuestSystem::Accept(journal, mine);
            QuestSystem::RecordGathered(journal, ItemType::LOG, 10);
            QuestSystem::RecordGathered(journal, ItemType::COPPER_ORE, 5);
            test.Expect(QuestSystem::Complete(journal, wood, bag) &&
                QuestSystem::Complete(journal, mine, bag), "Spend the two basic rewards");
            QuestSystem::Accept(journal, QuestId::TRACKS_IN_THE_ASH);
            QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT);
            test.Expect(QuestSystem::Complete(journal, QuestId::TRACKS_IN_THE_ASH, bag),
                "Spend the side-task reward");
            bag = Inventory{};
            const auto other = missingAxe ? pick : axe;
            const auto missing = missingAxe ? axe : pick;
            const auto output = missingAxe ? ItemType::COPPER_ORE : ItemType::LOG;
            const auto gather = missingAxe ? Destination::COPPER : Destination::NORMAL_TREE;
            // A legacy character may have lost the other tool too, but
            // recovering it can still fund the missing family.
            const PlayerRecoveryPile otherPile{p.GetID(), Position(7, 5), {{other, 1}}, 500};
            const PlayerRecoveryPile foreignPile{p.GetID() + 1, Position(7, 5), {{other, 1}}, 500};
            const PlayerRecoveryPile oversized{p.GetID(), Position(7, 5),
                {{ItemType::COAL, 30}, {other, 1}}, 500};
            const std::vector<GroundItem> otherDrops{{4, other, 1, Position(3, 4)}};
            const auto recover = Describe(p, nullptr, {&otherPile, &otherDrops});
            test.Expect(recover.destination == Destination::NONE &&
                Has(recover.instruction, "(7, 5)") && Has(recover.instruction, "gather items to sell"),
                "Recover the other family from the actor's own pile to fund a replacement");
            const auto foreign = Describe(p, nullptr, {&foreignPile, nullptr});
            test.Expect(Has(foreign.instruction, "No known tool or funding source"),
                "Do not suggest collecting another player's recovery pile");
            const auto ground = Describe(p, nullptr, {&foreignPile, &otherDrops});
            test.Expect(ground.destination == Destination::NONE &&
                Has(ground.instruction, "(3, 4)") && Has(ground.instruction, "gather items to sell"),
                "A live ground tool provides an alternate funding route");
            const auto trip = Describe(p, nullptr, {&oversized, nullptr});
            test.Expect(Has(trip.instruction, "Collect what fits") &&
                Has(trip.instruction, "gather items to sell"),
                "Oversized alternate-tool pile uses the same incremental recovery guidance");
            const auto locked = missingAxe ? ItemType::IRON_PICKAXE : ItemType::IRON_AXE;
            const PlayerRecoveryPile lockedPile{p.GetID(), Position(7, 5), {{locked, 1}}, 500};
            const std::vector<GroundItem> invalidDrops{{5, other, 0, Position(3, 4)}};
            test.Expect(Has(Describe(p, nullptr, {&lockedPile, &invalidDrops}).instruction,
                "No known tool or funding source"), "Locked upgrades and zero quantities do not fund a replacement");
            test.Expect(bag.AddItem(ItemType::WOODEN_SHIELD, Inventory::SlotCount) &&
                Describe(p, nullptr, {&otherPile, nullptr}).destination == Destination::BANK &&
                Describe(p, nullptr, {nullptr, &otherDrops}).destination == Destination::BANK,
                "A full bag blocks either alternate-tool recovery route");
            bag = Inventory{};
            test.Expect(otherPile.items.front().quantity == 1 && otherDrops.front().amount == 1 &&
                !bag.HasItem(other) && !bag.HasItem(missing),
                "Alternate recovery previews cannot consume or issue tools");
            test.Expect(bag.AddItem(other, 1) &&
                p.GetBank().TryDeposit(bag, Slot(p, other), 1),
                "Store the only remaining usable tool");
            test.Expect(Describe(p).destination == Destination::BANK &&
                Has(Describe(p).instruction, "Withdraw your"), "Withdraw before gathering");
            test.Expect(bag.AddItem(ItemType::WOODEN_SHIELD, Inventory::SlotCount) &&
                Has(Describe(p).objective, "Make room"), "Full bag blocks the withdrawal");
            bag = Inventory{};
            test.Expect(p.GetBank().TryWithdraw(bag, other, 1) &&
                Describe(p).destination == Destination::NONE &&
                Has(Describe(p).instruction, "Equip your"), "Equip before gathering");
            test.Expect(bag.RemoveItem(other, 1) &&
                p.GetEquipment().Equip(EquipmentSlotType::WEAPON, other),
                "Equip the remaining tool");
            test.Expect(Describe(p).destination == gather, "Direct to the actual funding resource");
            test.Expect(bag.AddItem(ItemType::WOODEN_SHIELD, Inventory::SlotCount) &&
                Describe(p).destination == Destination::BANK,
                "An equipped tool still needs room for gathered output");
            bag = Inventory{};
            test.Expect(bag.AddItem(output, 1) &&
                Describe(p).destination == Destination::GUIDE &&
                Has(Describe(p).instruction, "Sell spare"), "Sell held output before gathering more");
            test.Expect(bag.GetItemAmount(output) == 1 && bag.GetItemAmount(ItemType::COINS) == 0 &&
                !bag.HasItem(missing) && p.GetEquipment().IsEquipped(other),
                "Repeated funding guidance neither sells nor grants anything");
        }
    }

    void CheckShieldTimber(TestContext &test)
    {
        for (const auto timber : {ItemType::OAK_LOG, ItemType::WILLOW_LOG})
        {
            World world(79U);
            auto &p = Fresh(world, TutorialStep::COMPLETE);
            auto &journal = p.GetQuestJournal();
            auto &bag = p.GetInventory();
            test.Expect(QuestSystem::Accept(journal, QuestId::TRACKS_IN_THE_ASH),
                "Accept the first story lead");
            QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT);
            test.Expect(QuestSystem::Complete(journal, QuestId::TRACKS_IN_THE_ASH, bag) &&
                QuestSystem::Accept(journal, QuestId::SHIELD_OR_SHELTER),
                "Unlock and accept the shield quest");
            test.Expect(bag.AddItem(timber, 1), "Supply alternate timber");
            const auto locked = Describe(p);
            test.Expect(locked.questId == QuestId::SHIELD_OR_SHELTER &&
                locked.destination != Destination::TABLE && locked.destination != Destination::BANK,
                "Timber above the player's skill cannot satisfy the crafting hint");
            p.GetSkills().AddXP(SkillType::WOODCUTTING, 100000);
            const auto ready = Describe(p);
            test.Expect(ready.destination == Destination::TABLE &&
                Has(ready.instruction, "usable timber") && bag.GetItemAmount(timber) == 1,
                "Usable oak or willow alone covers a shield without gathering more");
            test.Expect(p.GetBank().TryDeposit(bag, Slot(p, timber), 1),
                "Store alternate timber");
            test.Expect(Describe(p).destination == Destination::BANK,
                "Enough usable banked timber directs the player to withdraw it");
            test.Expect(bag.AddItem(ItemType::WOODEN_PLANKS, 6),
                "Supply sufficient finished planks");
            test.Expect(Describe(p).destination == Destination::TABLE &&
                !Has(Describe(p).instruction, "usable timber"),
                "Finished carried planks take priority over banked timber");
            const auto *record = journal.TryGet(QuestId::SHIELD_OR_SHELTER);
            test.Expect(record && record->state == QuestState::ACTIVE && record->progress == 0,
                "Advice and material ownership never grant crafting credit");
        }

        World world(81U);
        auto &p = Fresh(world, TutorialStep::COMPLETE);
        auto &journal = p.GetQuestJournal();
        auto &bag = p.GetInventory();
        QuestSystem::Accept(journal, QuestId::TRACKS_IN_THE_ASH);
        QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT);
        QuestSystem::Complete(journal, QuestId::TRACKS_IN_THE_ASH, bag);
        QuestSystem::Accept(journal, QuestId::SHIELD_OR_SHELTER);
        test.Expect(bag.AddItem(ItemType::LOG, 1) && bag.AddItem(ItemType::WOODEN_PLANKS, 2),
            "Combine normal timber and finished planks");
        test.Expect(Describe(p).destination == Destination::TABLE,
            "Mixed carried materials cover the six-plank recipe");
    }

    void CheckQuestRewardCapacity(TestContext &test)
    {
        World world(83U);
        auto &p = Fresh(world, TutorialStep::COMPLETE);
        auto &journal = p.GetQuestJournal();
        auto &bag = p.GetInventory();
        const auto tracks = QuestId::TRACKS_IN_THE_ASH;
        const auto shield = QuestId::SHIELD_OR_SHELTER;
        test.Expect(QuestSystem::Accept(journal, tracks) &&
            QuestSystem::RecordTalkedTo(journal, NpcType::SERA_FLINT) ==
                std::vector<QuestId>{tracks}, "Prepare a single ready reward");
        bag = Inventory{};
        test.Expect(bag.AddItem(ItemType::LOG, Inventory::SlotCount),
            "Fill every slot without a coin stack");
        const auto blocked = Describe(p);
        test.Expect(blocked.questId == tracks && blocked.destination == Destination::BANK &&
            blocked.npcTarget == NpcType::NONE && Has(blocked.instruction, "Bank") &&
            journal.TryGet(tracks)->state == QuestState::READY_TO_COMPLETE &&
            bag.GetItemAmount(ItemType::COINS) == 0,
            "A blocked single reward points to the bank without granting coins");
        test.Expect(bag.RemoveItem(ItemType::LOG, 1) &&
            Describe(p).destination == Destination::QUEST_NPC &&
            QuestSystem::Complete(journal, tracks, bag) &&
            QuestSystem::Accept(journal, shield) &&
            QuestSystem::RecordCrafted(journal, ItemType::WOODEN_SHIELD, 1) ==
                std::vector<QuestId>{shield}, "Free space, claim once and prepare a choice reward");

        // The same ready journal is used for every capacity preview.
        struct Case { int coins; int emptySlots; bool primaryFits; bool alternateFits; };
        const Case cases[]{
            {0, 0, false, false},
            {1, 0, true, false},
            {0, 1, true, false},
            {std::numeric_limits<int>::max(), 3, false, true},
            {std::numeric_limits<int>::max(), 0, false, false},
            {1, 3, true, true},
        };
        for (const auto &scenario : cases)
        {
            bag = Inventory{};
            const int logs = Inventory::SlotCount - scenario.emptySlots -
                (scenario.coins > 0 ? 1 : 0);
            test.Expect((scenario.coins == 0 || bag.AddItem(ItemType::COINS, scenario.coins)) &&
                bag.AddItem(ItemType::LOG, logs), "Prepare exact choice reward capacity");
            test.Expect(bag.CanAddItem(ItemType::COINS, 25) == scenario.primaryFits &&
                bag.CanAddItem(ItemType::COOKED_MEAT, 3) == scenario.alternateFits,
                "Fixture capacity matches authoritative inventory rules");
            const auto guide = Describe(p);
            const bool anyFits = scenario.primaryFits || scenario.alternateFits;
            const bool oneFits = scenario.primaryFits != scenario.alternateFits;
            test.Expect(guide.questId == shield &&
                guide.destination == (anyFits ? Destination::QUEST_NPC : Destination::BANK) &&
                guide.npcTarget == (anyFits ? NpcType::TORREN_ASH : NpcType::NONE) &&
                guide.alternateNpcTarget == (anyFits ? NpcType::NESSA_THORNE : NpcType::NONE) &&
                (oneFits ? Has(guide.instruction, scenario.primaryFits ? "25 Coins" : "3 x Cooked meat") &&
                    Has(guide.instruction, "Bank first for the other") :
                    Has(guide.instruction, anyFits ? "both reward choices" : "Bank")),
                "Guide previews capacity without removing a reward choice");
            test.Expect(journal.TryGet(shield)->state == QuestState::READY_TO_COMPLETE &&
                journal.TryGet(QuestId::FANGS_AT_THE_GATE)->state == QuestState::UNAVAILABLE &&
                bag.GetItemAmount(ItemType::COINS) == scenario.coins &&
                bag.GetItemAmount(ItemType::LOG) == logs &&
                bag.GetItemAmount(ItemType::COOKED_MEAT) == 0,
                "Repeated guidance cannot pay rewards, change inventory or unlock quests");
        }

        auto &learner = Fresh(world, TutorialStep::RETURN_AND_CHOOSE);
        auto &learnerJournal = learner.GetQuestJournal();
        auto &learnerBag = learner.GetInventory();
        learnerBag = Inventory{};
        test.Expect(QuestSystem::Accept(learnerJournal, wood) &&
            !QuestSystem::RecordGathered(learnerJournal, ItemType::LOG, 10).empty() &&
            learnerBag.AddItem(ItemType::LOG, Inventory::SlotCount) &&
            Describe(learner).destination == Destination::BANK,
            "The tutorial return also explains a blocked Gathering Basics payout");
        test.Expect(learnerBag.RemoveItem(ItemType::LOG, 1) &&
            Describe(learner).destination == Destination::GUIDE &&
            learnerJournal.TryGet(wood)->state == QuestState::READY_TO_COMPLETE,
            "After making space, the tutorial directs back to Mara without paying");
    }

    struct Rolls final : RandomSource
    {
        int calls = 0;
        int NextIntInclusive(int minimum, int maximum) override
        {
            if (minimum == maximum) return minimum;
            ++calls;
            return std::clamp(calls == 1 ? 6 : 2, minimum, maximum);
        }
    };

    void CheckPracticeLifecycle(TestContext &test)
    {
        World world(71U);
        auto &p = Fresh(world, TutorialStep::SAFE_COMBAT);
        auto &map = world.GetMap();
        const Monster *anchor = nullptr;
        for (const auto &entity : world.GetEntities())
            if (auto *monster = dynamic_cast<const Monster *>(entity.get());
                monster && monster->GetNpcSpawnId() == NpcSpawnId::PASSIVE_DEVELOPMENT_SPAWN)
                anchor = monster;
        test.Expect(anchor != nullptr, "Compiled world has a passive spawn");
        if (!anchor) return;
        const int x = anchor->GetOriginalSpawnX(), y = anchor->GetOriginalSpawnY();
        for (auto [dx,dy] : {std::pair{1,0}, {-1,0}, {0,1}, {0,-1}})
            map.SetTileType(x + dx, y + dy, TileType::WALL);
        world.Update();
        auto guide = Describe(p);
        test.Expect(!StarterJourney::SelectPracticeTarget(guide, p, world.GetEntities()) &&
            !Has(guide.progress, "Practice") && Has(guide.progress, "passive"),
            "Blocked clearing suggests an ordinary Mossling");
        map.SetTileType(x + 1, y, TileType::GRASS);
        world.Update();
        guide = Describe(p);
        const auto *practice = StarterJourney::SelectPracticeTarget(guide, p, world.GetEntities());
        test.Expect(practice && Has(guide.progress, "marked V"), "Opening a tile enables the cue");
        if (!practice) return;
        const int id = practice->GetID();
        auto &bag = p.GetInventory();
        test.Expect(bag.AddItem(ItemType::LOG, Inventory::SlotCount - 3), "Leave one slot free");
        guide = Describe(p);
        test.Expect(!StarterJourney::SelectPracticeTarget(guide, p, world.GetEntities()) &&
            guide.destination == Destination::BANK, "Space warning wins over a bound target");
        world.EnqueueCommand(AttackCommand{p.GetID(), id});
        world.Update();
        test.Expect(world.GetCommandProcessingResults().size() == 1 &&
            world.GetCommandProcessingResults().front().resultCode == CommandResultCode::GAMEPLAY_REJECTED,
            "Cannot start practice with only one free slot");
        bag.RemoveItem(ItemType::LOG, Inventory::SlotCount - 3);
        p.GetPosition().SetPosition(x, y);
        world.EnqueueCommand(AttackCommand{p.GetID(), id});
        for (int i = 0; i < 100 && p.GetIntroductoryEncounter().GetRemainingHealth() == 10; ++i)
            world.Update();
        const int remaining = p.GetIntroductoryEncounter().GetRemainingHealth();
        test.Expect(remaining > 0 && remaining < 10, "Player made partial progress before dying");
        p.ApplyDamage(p.GetCurrentHealth());
        world.Update();
        test.Expect(!world.GetEntityByID(id), "Death retires the old practice target");
        for (int i = 0; i < 30 && !p.IsAlive(); ++i) world.Update();
        world.Update();
        guide = Describe(p);
        practice = StarterJourney::SelectPracticeTarget(guide, p, world.GetEntities());
        test.Expect(practice && practice->GetID() != id && practice->GetCurrentHealth() == remaining &&
            p.GetTutorialState().GetLessonLoot() == LessonLoot::UNKNOWN,
            "Respawn preserves the practice budget without loot");
    }

    void CheckLoot(TestContext &test, int space, bool lateFill)
    {
        auto rewards = std::make_unique<Rolls>();
        auto *count = rewards.get();
        World world(std::make_unique<Rolls>(), std::move(rewards));
        auto &p = Fresh(world, TutorialStep::SAFE_COMBAT);
        p.GetSkills().AddXP(SkillType::ATTACK, 100000);
        p.GetPosition().SetPosition(10, 10);
        CombatRatings stats{};
        stats.attackAccuracy = stats.meleeStrength = stats.defence = stats.maximumHealth = 1;
        const int target = world.CreateMonster(11, 10, stats, RewardTableType::DEVELOPMENT_MONSTER);
        auto &bag = p.GetInventory();
        test.Expect(bag.AddItem(ItemType::LOG, Inventory::SlotCount - 2 - space), "Prepare exact capacity");
        test.Expect(StarterJourney::CanCarryRewards(p, DevelopmentRewardTables::GetDevelopmentMonsterRewardTable()) ==
            (space >= 2) && (Describe(p).destination == Destination::BANK) == (space < 2) && count->calls == 0,
            "Capacity preview checks the real bundle without rolling");
        if (lateFill)
        {
            test.Expect(world.TryStartMeleeAttack(p.GetID(), target, 1) && bag.AddItem(ItemType::LOG, 1),
                "Space can change between starting an action and reward delivery");
        }
        else world.EnqueueCommand(AttackCommand{p.GetID(), target});
        world.Update();
        if (space < 2)
        {
            test.Expect(world.GetCommandProcessingResults().size() == 1 &&
                world.GetCommandProcessingResults().front().resultCode == CommandResultCode::GAMEPLAY_REJECTED &&
                !world.GetMeleeTargetEntityID(p.GetID()) && count->calls == 0 &&
                p.GetTutorialState().GetStep() == TutorialStep::SAFE_COMBAT, "No fight or roll before banking");
            return;
        }
        test.Expect(p.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK &&
            bag.GetItemAmount(ItemType::COAL) == (lateFill ? 0 : 1) &&
            bag.GetItemAmount(ItemType::COPPER_ORE) == (lateFill ? 0 : 1) &&
            Has(Describe(p).progress, lateFill ? "No loot delivered" : "Loot delivered") && count->calls == 1,
            "Show the committed all-or-nothing outcome and keep deposit pending");
        p.GetTutorialState().TryRestore(TutorialStep::LOOT_AND_BANK, false);
        test.Expect(p.GetTutorialState().GetLessonLoot() == LessonLoot::UNKNOWN &&
            !Has(Describe(p).progress, "delivered"), "Restoring a checkpoint cannot fabricate a receipt");
    }
}

int main()
{
    TestContext test;
    CheckPracticeLifecycle(test);
    CheckJournal(test);
    CheckTools(test);
    CheckToolFunding(test);
    CheckAlternateToolFunding(test);
    CheckShieldTimber(test);
    CheckQuestRewardCapacity(test);
    for (int slots : {0, 1, 2}) CheckLoot(test, slots, false);
    CheckLoot(test, 2, true);
    return test.Finish();
}
