#include "TestSupport.h"

#include "../src/Entity/Manager/EntityManager.h"
#include "../src/Entity/Monster/Monster.h"
#include "../src/NPC/NPC.h"
#include "../src/Player/Player.h"
#include "../src/Combat/IntroductoryCombatAuthorization.h"
#include "../src/Combat/MeleeEngagementSystem.h"

#include <memory>
#include <type_traits>

struct EntityManagerTestAccess
{
    static int GetNextEntityIDCandidate(const EntityManager &manager)
    {
        return manager.GetNextEntityIDCandidate();
    }

    static int RegisterPreparedPlayer(
        EntityManager &manager,
        std::unique_ptr<Player> player)
    {
        return manager.RegisterPreparedPlayer(std::move(player));
    }

    static Entity *RegisterEntity(
        EntityManager &manager,
        std::unique_ptr<Entity> entity)
    {
        return manager.RegisterEntity(std::move(entity));
    }

    static int CreateIntroductoryMossling(EntityManager &manager, int ownerID, int x, int y)
    {
        return manager.CreateIntroductoryMossling(ownerID, x, y);
    }

    static bool RemoveEntity(EntityManager &manager, int id)
    {
        return manager.RemoveEntity(id);
    }

    static std::size_t GetLookupCount(
        const EntityManager &manager)
    {
        return manager.entityLookup.size();
    }
};

namespace
{
    void TestPreparedPlayerRegistration(TestContext &test)
    {
        EntityManager manager;
        test.ExpectEqual(EntityManagerTestAccess::GetNextEntityIDCandidate(manager), 1,
                         "Candidate ID is current next ID");
        test.ExpectEqual(EntityManagerTestAccess::GetNextEntityIDCandidate(manager), 1,
                         "Repeated candidate lookup does not reserve an ID");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(manager, nullptr),
                         0, "Prepared registration rejects null");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(
                             manager, std::make_unique<Player>(0)),
                         0, "Prepared registration rejects nonpositive ID");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(
                             manager, std::make_unique<Player>(-1)),
                         0, "Prepared registration rejects negative ID");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(
                             manager, std::make_unique<Player>(2)),
                         0, "Prepared registration rejects unexpected ID");
        test.Expect(manager.GetEntities().empty(),
                    "Rejected prepared Player leaves entity order unchanged");
        test.ExpectEqual(EntityManagerTestAccess::GetNextEntityIDCandidate(manager), 1,
                         "Rejected prepared Player does not consume ID");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(
                             manager, std::make_unique<Player>(1)),
                         1, "Prepared registration accepts current candidate");
        test.ExpectEqual(EntityManagerTestAccess::GetNextEntityIDCandidate(manager), 2,
                         "Successful prepared registration advances once");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(
                             manager, std::make_unique<Player>(1)),
                         0, "Prepared registration rejects past duplicate ID");
        test.ExpectEqual(EntityManagerTestAccess::RegisterPreparedPlayer(
                             manager, std::make_unique<Player>(3)),
                         0, "Prepared registration rejects future ID after insertion");
        test.Expect(manager.GetEntities().size() == 1 &&
                        manager.GetEntities().front()->GetID() == 1,
                    "Prepared rejections preserve successful entity order");
    }

    void TestPrivateMosslingRegistration(TestContext &test)
    {
        EntityManager manager;
        const int ownerID = manager.CreatePlayer();
        const int otherID = manager.CreatePlayer();
        const int npcID = manager.CreateNPC(1, 1);
        auto *owner = dynamic_cast<Player *>(manager.GetEntityByID(ownerID));
        auto *other = dynamic_cast<Player *>(manager.GetEntityByID(otherID));
        test.Expect(owner && other, "Fixture players exist");
        if (!owner || !other) return;
        auto create = [&](int id)
        {
            return EntityManagerTestAccess::CreateIntroductoryMossling(manager, id, 4, 5);
        };
        const auto firstCandidate = EntityManagerTestAccess::GetNextEntityIDCandidate(manager);
        test.ExpectEqual(create(0), 0, "Invalid owner rejected");
        test.ExpectEqual(create(npcID), 0, "NPC owner rejected");
        test.ExpectEqual(create(ownerID), 0, "Early tutorial owner rejected");
        test.Expect(owner->GetTutorialState().TryRestore(TutorialStep::SAFE_COMBAT, false),
                    "Restore lesson checkpoint");
        owner->ApplyDamage(owner->GetCurrentHealth());
        test.ExpectEqual(create(ownerID), 0, "Dead owner rejected");
        owner->RestoreHealthToFull();
        test.ExpectEqual(EntityManagerTestAccess::GetNextEntityIDCandidate(manager),
                         firstCandidate, "Failed creation never consumes entity ID");
        auto &state = owner->GetIntroductoryEncounter();
        state = *IntroductoryEncounterState::FromSave(TutorialStep::SAFE_COMBAT, 6);
        const int targetID = create(ownerID);
        auto *target = dynamic_cast<Monster *>(manager.GetEntityByID(targetID));
        test.Expect(target != nullptr, "Private target registered");
        if (!target) return;
        test.Expect(AllowsIntroductoryCombat(owner, target) &&
                        AllowsIntroductoryCombat(target, owner),
                    "Bound private peers authorized in both directions");
        test.Expect(!AllowsIntroductoryCombat(other, target) &&
                        !AllowsIntroductoryCombat(target, other) &&
                        !AllowsIntroductoryCombat(nullptr, target),
                    "Foreign or absent peers denied in both directions");
        MeleeEngagementSystem engagements;
        test.Expect(!engagements.RequestEngagement(otherID, targetID, 5, manager) &&
                        !engagements.RequestEngagement(targetID, otherID, 5, manager),
                    "Foreign engagements rejected before insertion");
        test.Expect(engagements.RequestEngagement(ownerID, targetID, 5, manager),
                    "Owner engagement admitted");
        test.Expect(owner->GetTutorialState().TryRestore(TutorialStep::LOOT_AND_BANK, false),
                    "Simulate a stale tutorial checkpoint");
        test.Expect(!AllowsIntroductoryCombat(owner, target) &&
                        !AllowsIntroductoryCombat(target, owner),
                    "Stale checkpoint denies attack and retaliation");
        const auto stale = engagements.Evaluate(manager);
        test.Expect(stale.size() == 1 &&
                        stale.front().type == MeleeEngagementIntentType::CLEAR_ENGAGEMENT &&
                        stale.front().clearReason == MeleeEngagementClearReason::CANCELLED &&
                        !engagements.HasEngagement(ownerID),
                    "Queued engagement loses authorization and is erased");
        test.Expect(owner->GetTutorialState().TryRestore(TutorialStep::SAFE_COMBAT, false),
                    "Restore eligible checkpoint for remaining fixture");
        owner->ApplyDamage(owner->GetCurrentHealth());
        test.Expect(!AllowsIntroductoryCombat(owner, target) &&
                        !AllowsIntroductoryCombat(target, owner),
                    "Dead owner cannot attack or receive retaliation");
        owner->RestoreHealthToFull();
        test.ExpectEqual(targetID, firstCandidate, "Uses next authoritative ID");
        test.Expect(target->GetIntroductoryOwnerID() == ownerID, "Exact owner tag");
        test.Expect(target->AllowsCombatWith(ownerID) && !target->AllowsCombatWith(otherID),
                    "Private combat peer classification");
        test.ExpectEqual(target->GetCurrentHealth(), 6, "Restores remaining HP");
        test.ExpectEqual(target->GetMaximumHealth(), 10, "Private maximum HP");
        test.Expect(!target->HasRespawnDefinition() && !target->HasAggressionDefinition() &&
                    target->GetNpcSpawnId() == NpcSpawnId::NONE &&
                    target->GetWanderRadius() == 0 && target->GetWanderIntervalTicks() == 0,
                    "No shared spawn, respawn, aggression or wandering");
        test.Expect(target->GetNpcType() == NpcType::PASSIVE_DEVELOPMENT_MONSTER &&
                    target->GetRewardTableType() == RewardTableType::DEVELOPMENT_MONSTER,
                    "Keeps ordinary Mossling visual type and reward table");
        test.ExpectEqual(target->GetAttackDurationTicks(), 6, "Keeps attack cadence");
        test.Expect(state.CanAttack(TutorialStep::SAFE_COMBAT, ownerID, targetID, 6, 10),
                    "Registration publishes exact encounter binding");
        test.ExpectEqual(create(ownerID), 0, "Second target rejected");
        target->RestoreHealthToFull();
        test.ExpectEqual(target->GetCurrentHealth(), 6, "Private health cannot refill");
        target->SetAggressionTargetEntityID(otherID);
        test.ExpectEqual(target->GetAggressionTargetEntityID(),
                         Monster::InvalidAggressionTargetEntityID, "Foreign aggression rejected");
        test.Expect(other->GetTutorialState().TryRestore(TutorialStep::SAFE_COMBAT, false),
                    "Other player eligible for own lesson");
        const int otherTargetID = create(otherID);
        test.Expect(otherTargetID > targetID, "Independent owner receives distinct target");
        const auto *otherTarget = manager.GetEntityByID(otherTargetID);
        test.Expect(!AllowsIntroductoryCombat(target, otherTarget),
                    "Two private monsters cannot engage");
        test.ExpectEqual(target->ApplyDamage(2), 2, "Damage applies to private target");
        test.Expect(!AllowsIntroductoryCombat(owner, target) &&
                        !AllowsIntroductoryCombat(target, owner),
                    "Uncommitted HP mismatch denies both directions");
        test.Expect(state.RecordCommittedDamage(TutorialStep::SAFE_COMBAT, ownerID,
                    targetID, 6, 4, 10, 2) == IntroductoryEncounterState::DamageCommit::DAMAGED,
                    "Committed damage updates owner budget");
        test.Expect(EntityManagerTestAccess::RemoveEntity(manager, targetID),
                    "Retire private target");
        test.Expect(manager.GetEntityByID(targetID) == nullptr &&
                    manager.GetEntityByID(otherTargetID) != nullptr,
                    "Retirement preserves other owner's target");
        const int replacementID = create(ownerID);
        auto *replacement = dynamic_cast<Monster *>(manager.GetEntityByID(replacementID));
        test.Expect(replacement && replacementID > otherTargetID &&
                    replacement->GetCurrentHealth() == 4,
                    "Rebind new target without refilling damage budget");
        const int sharedID = manager.CreateMonster(4, 5, CombatRatings{3, 2, 2, 20});
        auto *shared = dynamic_cast<Monster *>(manager.GetEntityByID(sharedID));
        test.Expect(shared != nullptr, "Shared monster fixture exists");
        if (shared)
        {
            test.Expect(AllowsIntroductoryCombat(other, shared) &&
                            AllowsIntroductoryCombat(shared, other),
                        "Ordinary combat is unaffected by private authorization");
            shared->ApplyDamage(5);
            shared->RestoreHealthToFull();
            test.Expect(!shared->GetIntroductoryOwnerID() && shared->AllowsCombatWith(otherID) &&
                        shared->GetCurrentHealth() == 20,
                        "Ordinary monster retains unrestricted peer and restoration behavior");
        }
        test.ExpectEqual(manager.GetEntities().size(),
                         EntityManagerTestAccess::GetLookupCount(manager),
                         "Private registration and retirement preserve lookup integrity");
    }

    void TestLookupBasics(TestContext &test)
    {
        EntityManager manager;

        test.Expect(manager.GetEntityByID(1) == nullptr,
                    "Empty manager returns null");
        test.Expect(manager.GetEntityByID(-1) == nullptr,
                    "Negative ID returns null");
        test.Expect(manager.GetEntityByID(1000000) == nullptr,
                    "Unknown large ID returns null");

        int playerID = manager.CreatePlayer();
        int npcID = manager.CreateNPC(3, 4);
        int monsterID = manager.CreateMonster(
            5, 6, CombatRatings{1, 2, 3, 10});

        Entity *player = manager.GetEntityByID(playerID);
        Entity *npc = manager.GetEntityByID(npcID);
        Entity *monster = manager.GetEntityByID(monsterID);

        test.Expect(dynamic_cast<Player *>(player) != nullptr,
                    "Created Player is retrievable by exact ID");
        test.Expect(dynamic_cast<NPC *>(npc) != nullptr,
                    "Created NPC is retrievable by exact ID");
        test.Expect(dynamic_cast<Monster *>(monster) != nullptr,
                    "Created Monster is retrievable by exact ID");
        test.Expect(player == manager.GetEntities()[0].get(),
                    "Lookup returns the exact owned object");

        const EntityManager &constManager = manager;
        static_assert(std::is_same_v<
                      decltype(constManager.GetEntityByID(playerID)),
                      const Entity *>);
        test.Expect(constManager.GetEntityByID(playerID) == player,
                    "Const lookup returns the exact const-visible object");

        std::size_t entityCount = manager.GetEntities().size();
        std::size_t lookupCount =
            EntityManagerTestAccess::GetLookupCount(manager);
        test.Expect(manager.GetEntityByID(999999) == nullptr,
                    "Absent lookup remains absent");
        test.ExpectEqual(manager.GetEntities().size(), entityCount,
                         "Absent lookup does not change entity count");
        test.ExpectEqual(
            EntityManagerTestAccess::GetLookupCount(manager),
            lookupCount,
            "Absent lookup does not insert into index");
    }

    void TestDeterministicIterationAndPointerStability(
        TestContext &test)
    {
        EntityManager manager;
        int playerID = manager.CreatePlayer();
        int npcID = manager.CreateNPC(1, 2);
        int monsterID = manager.CreateMonster(
            3, 4, CombatRatings{1, 1, 1, 5});

        const auto &initialEntities = manager.GetEntities();
        test.Expect(initialEntities[0]->GetID() == playerID &&
                        initialEntities[1]->GetID() == npcID &&
                        initialEntities[2]->GetID() == monsterID,
                    "Iteration order remains creation order");

        Entity *firstPointer = manager.GetEntityByID(playerID);
        for (int index = 0; index < 512; ++index)
        {
            manager.CreatePlayer();
        }

        test.Expect(manager.GetEntityByID(playerID) == firstPointer,
                    "Vector growth preserves indexed entity pointers");
        test.Expect(manager.GetEntities().front().get() == firstPointer,
                    "Owning collection still contains the original object");
    }

    void TestRegistrationIntegrity(TestContext &test)
    {
        EntityManager manager;
        manager.CreatePlayer();
        manager.CreateNPC(1, 1);
        manager.CreateMonster(2, 2, CombatRatings{1, 1, 1, 5});

        test.ExpectEqual(
            manager.GetEntities().size(),
            EntityManagerTestAccess::GetLookupCount(manager),
            "Every creation path registers exactly once");

        std::size_t entityCount = manager.GetEntities().size();
        std::size_t lookupCount =
            EntityManagerTestAccess::GetLookupCount(manager);
        int duplicateID = manager.GetEntities().front()->GetID();

        test.Expect(
            EntityManagerTestAccess::RegisterEntity(
                manager, std::make_unique<Player>(duplicateID)) == nullptr,
            "Duplicate ID registration fails safely");
        test.Expect(
            EntityManagerTestAccess::RegisterEntity(manager, nullptr) == nullptr,
            "Null registration fails safely");
        test.Expect(
            EntityManagerTestAccess::RegisterEntity(
                manager, std::make_unique<Player>(0)) == nullptr,
            "Invalid ID registration fails safely");
        test.Expect(
            manager.GetEntities().size() == entityCount &&
                EntityManagerTestAccess::GetLookupCount(manager) == lookupCount,
            "Failed registration leaves both structures unchanged");
    }

    void TestRemovalSynchronization(TestContext &test)
    {
        EntityManager manager;
        int firstID = manager.CreatePlayer();
        int removedID = manager.CreateNPC(1, 1);
        int lastID = manager.CreateMonster(
            2, 2, CombatRatings{1, 1, 1, 5});

        test.Expect(EntityManagerTestAccess::RemoveEntity(manager, removedID),
                    "Removing a known entity succeeds");
        test.Expect(manager.GetEntityByID(removedID) == nullptr,
                    "Removed ID returns null without a stale pointer");
        test.Expect(manager.GetEntityByID(firstID) != nullptr &&
                        manager.GetEntityByID(lastID) != nullptr,
                    "Other entities remain retrievable");
        test.Expect(manager.GetEntities().size() == 2 &&
                        manager.GetEntities()[0]->GetID() == firstID &&
                        manager.GetEntities()[1]->GetID() == lastID,
                    "Remaining iteration order is preserved");

        std::size_t entityCount = manager.GetEntities().size();
        std::size_t lookupCount =
            EntityManagerTestAccess::GetLookupCount(manager);
        test.Expect(!EntityManagerTestAccess::RemoveEntity(manager, 999999),
                    "Removing an unknown ID fails safely");
        test.Expect(!EntityManagerTestAccess::RemoveEntity(manager, removedID),
                    "Removing the same ID twice fails safely");
        test.Expect(manager.GetEntities().size() == entityCount &&
                        EntityManagerTestAccess::GetLookupCount(manager) == lookupCount,
                    "Failed removal does not mutate either structure");
    }
}

int main()
{
    TestContext test;

    TestPreparedPlayerRegistration(test);
    TestLookupBasics(test);
    TestPrivateMosslingRegistration(test);
    TestDeterministicIterationAndPointerStability(test);
    TestRegistrationIntegrity(test);
    TestRemovalSynchronization(test);
    return test.Finish();
}
