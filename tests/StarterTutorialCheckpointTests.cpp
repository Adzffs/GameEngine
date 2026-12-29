#include "TestSupport.h"
#include "IntroductoryPlacementCases.h"
#include "../src/World/World.h"
#include "../src/Player/Player.h"
#include "../src/NPC/NPC.h"
#include "../src/Quest/QuestSystem.h"
#include "../src/Tutorial/StarterJourney.h"
#include "../src/Tutorial/IntroductoryMosslingPlacement.h"
#include "../src/Entity/Monster/Monster.h"

struct WorldTestAccess
{
    static bool RemoveEntity(World &world, int id)
    {
        return world.RemoveEntity(id);
    }
};

namespace
{
    int Slot(const Player &player, ItemType item)
    {
        const auto &slots = player.GetInventory().GetSlots();
        for (int i = 0; i < Inventory::SlotCount; ++i)
            if (!slots[i].IsEmpty() && slots[i].GetItemType() == item) return i;
        return -1;
    }
    NPC *FindNpc(World &world, NpcType type)
    {
        for (const auto &entity : world.GetEntities())
            if (auto *npc = dynamic_cast<NPC *>(entity.get()); npc && npc->GetNpcType() == type)
                return npc;
        return nullptr;
    }
    void Talk(World &world, Player &player, NPC &npc)
    {
        player.GetPosition().SetPosition(npc.GetPosition().GetX() - 1, npc.GetPosition().GetY());
        world.EnqueueCommand(NpcInteractionCommand{player.GetID(), npc.GetID(), NpcInteractionType::TALK});
        world.Update();
    }
}

int main()
{
    TestContext test;
    TestIntroductoryPlacementBoundaries(test);
    {
        using namespace IntroductoryMosslingPlacement;
        using PlacementTile = IntroductoryMosslingPlacement::Tile;
        const auto walkable = [](PlacementTile tile) {
            return tile.first >= 0 && tile.first < 8 && tile.second >= 0 && tile.second < 8;
        };
        const auto free = [](PlacementTile) { return true; };
        const auto first = Find({3, 3}, {3, 3}, walkable, free);
        test.Expect(first == PlacementTile{3, 1}, "Cardinal search has deterministic north-first tie-breaking");
        test.Expect(!Find({0, 0}, {7, 7}, walkable, free), "Outside activation radius");
        test.Expect(!Find({3, 3}, {3, 3}, walkable, [](PlacementTile) { return false; }),
            "No available placement fails without a target");
        const auto isolated = [](PlacementTile tile) { return tile == PlacementTile{1, 1} || tile == PlacementTile{3, 3}; };
        test.Expect(!Find({1, 1}, {3, 3}, isolated, free), "Unreachable anchor area does not spawn");
        test.Expect(!Find({3, 3}, {4, 4}, [](PlacementTile tile) { return tile == PlacementTile{3, 3}; }, free),
            "Blocked authored anchor fails closed");
    }
    {
        World world(79U);
        auto &player = *dynamic_cast<Player *>(world.GetEntityByID(
            world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
        player.GetTutorialState().TryRestore(TutorialStep::SAFE_COMBAT, false);
        const auto practiceID = [&]() {
            int id = 0;
            int count = 0;
            for (const auto &entity : world.GetEntities())
            {
                const auto *monster = dynamic_cast<const Monster *>(entity.get());
                if (!monster || monster->GetIntroductoryOwnerID() != player.GetID()) continue;
                ++count;
                id = monster->GetID();
            }
            test.Expect(count <= 1, "At most one practice target per owner");
            return id;
        };
        player.GetPosition().SetPosition(19, 3);
        world.Update();
        test.Expect(practiceID() == 0, "Practice target does not spawn across the settlement");
        player.GetPosition().SetPosition(6, 1);
        world.Update();
        const int id = practiceID();
        test.Expect(id > 0, "Approaching authored Mossling area spawns practice target");
        if (id > 0)
        {
            const auto *target = dynamic_cast<const Monster *>(world.GetEntityByID(id));
            test.Expect(target && target->GetCurrentHealth() == 10 &&
                target->GetMaximumHealth() == 10, "Practice target begins with ten HP");
            test.Expect(target && world.GetMap().IsValidPosition(
                target->GetPosition().GetX(), target->GetPosition().GetY()),
                "Practice target is on valid terrain");
        }
        world.Update();
        test.Expect(practiceID() == id, "Repeated ticks do not create or replace a practice target");
        world.CreatePlayer(PlayerInitializationMode::FRESH_START);
        world.Update();
        test.Expect(practiceID() == 0, "Multi-actor world retires practice target pending visibility support");
        world.Update();
        test.Expect(practiceID() == 0, "Multi-actor world cannot respawn a practice target");
    }
    {
        World world(83U);
        const int ownerID = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
        auto *owner = dynamic_cast<Player *>(world.GetEntityByID(ownerID));
        test.Expect(owner != nullptr, "Owner removal fixture has a player");
        if (!owner) return test.Finish();
        owner->GetTutorialState().TryRestore(TutorialStep::SAFE_COMBAT, false);
        owner->GetPosition().SetPosition(6, 1);
        const auto findPractice = [&]() -> Monster * {
            for (const auto &entity : world.GetEntities())
                if (auto *monster = dynamic_cast<Monster *>(entity.get());
                    monster && monster->GetIntroductoryOwnerID() == ownerID)
                    return monster;
            return nullptr;
        };
        world.Update();
        auto *target = findPractice();
        test.Expect(target != nullptr, "World creates a lesson before removal");
        if (!target) return test.Finish();
        const int targetID = target->GetID();
        // Seed a consistent partially completed lesson, without rolling
        // combat or granting XP in this lifecycle-specific fixture.
        test.ExpectEqual(target->ApplyDamage(3), 3, "Seed partial target damage");
        test.Expect(owner->GetIntroductoryEncounter().RecordCommittedDamage(
            TutorialStep::SAFE_COMBAT, ownerID, targetID, 10, 7, 10, 3) ==
            IntroductoryEncounterState::DamageCommit::DAMAGED,
            "Seed matching committed damage budget");
        owner->GetPosition().SetPosition(target->GetPosition().GetX(),
                                        target->GetPosition().GetY());
        test.Expect(world.TryStartMeleeAttack(ownerID, targetID, 6) &&
                    world.TryStartMeleeAttack(targetID, ownerID, 6),
            "Both directions have outstanding actions before target removal");
        test.Expect(WorldTestAccess::RemoveEntity(world, targetID),
            "Direct practice removal succeeds");
        test.Expect(world.GetEntityByID(targetID) == nullptr &&
                    !world.GetActionForEntity(ownerID) &&
                    !world.GetActionForEntity(targetID) &&
                    !world.GetMeleeAttackPresentations().contains(ownerID) &&
                    !world.GetMeleeAttackPresentations().contains(targetID),
            "Direct removal immediately cancels both actions and presentations");
        test.Expect(owner->GetIntroductoryEncounter().SaveHealth(TutorialStep::SAFE_COMBAT) == 7,
            "Direct removal preserves the seven-HP save budget");

        owner->GetPosition().SetPosition(6, 1);
        world.Update();
        auto *replacement = findPractice();
        test.Expect(replacement && replacement->GetID() != targetID &&
                    replacement->GetCurrentHealth() == 7,
            "Next eligible tick rebinds a new identity with seven HP");
        if (!replacement) return test.Finish();
        const int replacementID = replacement->GetID();
        owner->GetPosition().SetPosition(replacement->GetPosition().GetX(),
                                        replacement->GetPosition().GetY());
        test.Expect(world.TryStartMeleeAttack(ownerID, replacementID, 6) &&
                    world.TryStartMeleeAttack(replacementID, ownerID, 6),
            "Both replacement actions are live before owner departure");
        const int sharedID = world.CreateMonster(19, 3, CombatRatings{1, 1, 1, 20});
        test.Expect(WorldTestAccess::RemoveEntity(world, ownerID),
            "Removing owner synchronously retires the owned practice target");
        test.Expect(world.GetEntityByID(ownerID) == nullptr &&
                    world.GetEntityByID(replacementID) == nullptr &&
                    world.GetEntityByID(sharedID) != nullptr &&
                    !world.GetActionForEntity(ownerID) &&
                    !world.GetActionForEntity(replacementID) &&
                    !world.GetMeleeAttackPresentations().contains(ownerID) &&
                    !world.GetMeleeAttackPresentations().contains(replacementID),
            "No orphan target, action or presentation; shared monster preserved");
        test.Expect(!WorldTestAccess::RemoveEntity(world, replacementID),
            "Repeated target removal fails safely");
        world.Update();
        test.Expect(world.GetEntityByID(replacementID) == nullptr,
            "No orphan respawn after owner departure");
    }
    {
        World world(71U);
        auto &first = *dynamic_cast<Player *>(world.GetEntityByID(world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
        auto &second = *dynamic_cast<Player *>(world.GetEntityByID(world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
        for (auto *player : {&first, &second})
        {
            player->GetInventory().AddItem(ItemType::COINS, 2);
            player->GetBank().TryDeposit(player->GetInventory(), Slot(*player, ItemType::COINS), 1);
            player->GetTutorialState().TryRestore(TutorialStep::LOOT_AND_BANK, false);
        }
        first.GetPosition().SetPosition(19, 3);
        auto *bank = world.GetStationAt(20, 3);
        test.Expect(bank != nullptr, "Authored bank exists for checkpoint fixture");
        if (!bank) return test.Finish();
        world.EnqueueCommand(InteractCommand{first.GetID(), InteractionTargetType::STATION,
            bank->GetID(), Position{20, 3}});
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK &&
            second.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK,
            "Historic bank contents and opening a session cannot complete a new deposit checkpoint");
        const auto *session = world.GetBankSession(first.GetID());
        test.Expect(session != nullptr, "Real bank session opens");
        if (!session) return test.Finish();
        const auto sessionID = session->sessionId;
        world.EnqueueCommand(BankWithdrawCommand{first.GetID(), sessionID,
            first.GetBank().GetRevision(), ItemType::COINS, 1});
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK,
            "A successful withdrawal cannot impersonate a deposit");
        world.EnqueueCommand(BankDepositCommand{first.GetID(), sessionID,
            first.GetBank().GetRevision(), Slot(first, ItemType::COINS), 0});
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK,
            "A rejected deposit cannot complete the checkpoint");
        world.EnqueueCommand(BankDepositCommand{first.GetID(), sessionID,
            first.GetBank().GetRevision(), Slot(first, ItemType::COINS), 1});
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::RETURN_AND_CHOOSE,
            "An accepted deposit with a real revision change completes the checkpoint");
        test.Expect(second.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK,
            "Another actor cannot inherit the depositor's progress");
        first.GetTutorialState().TryRestore(TutorialStep::LOOT_AND_BANK, false);
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK,
            "A prior tick's deposit cannot complete a later checkpoint");
        world.EnqueueCommand(BankDepositInventoryCommand{first.GetID(), sessionID, first.GetBank().GetRevision()});
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::RETURN_AND_CHOOSE,
            "A committed deposit-all also completes the checkpoint");
        first.GetTutorialState().TryRestore(TutorialStep::LOOT_AND_BANK, false);
        world.EnqueueCommand(BankDepositInventoryCommand{first.GetID(), sessionID, first.GetBank().GetRevision()});
        world.Update();
        test.Expect(first.GetTutorialState().GetStep() == TutorialStep::LOOT_AND_BANK,
            "An empty deposit-all cannot manufacture a new deposit");
    }
    {
        World world(73U);
        auto &player = *dynamic_cast<Player *>(world.GetEntityByID(world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
        test.Expect(QuestSystem::Accept(player.GetQuestJournal(), QuestId::GATHERING_BASICS),
            "Gathering quest is available for early-reward fixture");
        QuestSystem::RecordGathered(player.GetQuestJournal(), ItemType::LOG, 10);
        test.Expect(QuestSystem::Complete(player.GetQuestJournal(), QuestId::GATHERING_BASICS, player.GetInventory()),
            "Early reward can legitimately precede combat");
        player.GetTutorialState().TryRestore(TutorialStep::RETURN_AND_CHOOSE, false);
        world.Update();
        test.Expect(player.GetTutorialState().GetStep() == TutorialStep::RETURN_AND_CHOOSE,
            "An earlier claimed reward does not prove a physical return to Mara");
        const auto guidance = StarterJourney::Describe(player);
        test.Expect(guidance.objective == "Return to Mara" &&
            guidance.progress.find("already claimed") != std::string::npos,
            "Guidance does not ask for an already claimed reward again");
        auto *other = FindNpc(world, NpcType::TORREN_ASH);
        auto *mara = FindNpc(world, NpcType::DEVELOPMENT_GUIDE);
        test.Expect(other && mara, "Both dialogue targets exist");
        if (!other || !mara) return test.Finish();
        Talk(world, player, *other);
        test.Expect(player.GetTutorialState().GetStep() == TutorialStep::RETURN_AND_CHOOSE,
            "Talking to another character does not impersonate returning to Mara");
        Talk(world, player, *mara);
        test.Expect(player.GetTutorialState().IsCompleted() && !player.GetTutorialState().IsSkipped(),
            "A real return to Mara completes the already-rewarded route");

        auto &unfinished = *dynamic_cast<Player *>(world.GetEntityByID(world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
        unfinished.GetTutorialState().TryRestore(TutorialStep::RETURN_AND_CHOOSE, false);
        Talk(world, unfinished, *mara);
        test.Expect(unfinished.GetTutorialState().GetStep() == TutorialStep::RETURN_AND_CHOOSE,
            "Mara conversation still requires the outstanding Gathering Basics reward");
    }
    return test.Finish();
}
