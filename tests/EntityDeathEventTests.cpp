#include "TestSupport.h"

#include "../src/Action/Action.h"
#include "../src/Action/ActionCancelReason.h"
#include "../src/Action/ActionType.h"
#include "../src/Core/RandomSource.h"
#include "../src/Entity/Monster/Monster.h"
#include "../src/Inventory/ItemType.h"
#include "../src/Player/Player.h"
#include "../src/Recipe/RecipeType.h"
#include "../src/Stats/CombatRatings.h"
#include "../src/World/Event/EntityDiedEvent.h"
#include "../src/World/Development/DevelopmentWorldContent.h"
#include "../src/World/Object/Station/CraftingStation.h"
#include "../src/World/World.h"
#include "../src/World/LegacyRecoveryClaim.h"
#include "../src/Persistence/PlayerSaveFileStore.h"
#include "../src/Persistence/PlayerSaveState.h"

#include <memory>
#include <cstdint>
#include <limits>
#include <filesystem>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
    class SequenceRandomSource : public RandomSource
    {
    public:
        explicit SequenceRandomSource(std::vector<int> values)
            : values(std::move(values))
        {
        }

        int NextIntInclusive(
            int minimum,
            int maximum) override
        {
            (void)minimum;
            (void)maximum;

            if (nextIndex >= static_cast<int>(values.size()))
            {
                return 0;
            }

            return values[nextIndex++];
        }

    private:
        std::vector<int> values;
        int nextIndex = 0;
    };

    Player *GetPlayer(
        World &world,
        int entityID)
    {
        return dynamic_cast<Player *>(
            world.GetEntityByID(entityID));
    }

    Monster *GetMonster(
        World &world,
        int entityID)
    {
        return dynamic_cast<Monster *>(
            world.GetEntityByID(entityID));
    }

    void AdvanceWorldTicks(
        World &world,
        int ticks)
    {
        for (int index = 0; index < ticks; ++index)
        {
            world.Update();
        }
    }

    void OpenFurnace(
        TestContext &test,
        World &world,
        int playerID)
    {
        CraftingStation *station =
            world.GetStationAt(14, 9);

        test.Expect(
            station != nullptr,
            "Furnace exists for unrelated-action validation");

        if (station == nullptr)
        {
            return;
        }

        world.QueueStationInteraction(
            playerID,
            station->GetID());
        world.Update();
    }

    std::int64_t PileAmount(const World &world, int playerID, ItemType item)
    {
        std::int64_t total = 0;
        if (const auto *pile = world.GetPlayerRecoveryPile(playerID))
            for (const auto &entry : pile->items)
                if (entry.itemType == item) total += entry.quantity;
        return total;
    }

    void CheckEmergencyToolPreflight(TestContext &test)
    {
        using EmergencyToolRecovery::Preflight;
        constexpr auto axe = ItemType::BRONZE_AXE;
        constexpr auto pick = ItemType::BRONZE_PICKAXE;
        World world(71U);
        const int id = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
        auto *player = GetPlayer(world, id);
        test.Expect(player != nullptr, "Create fresh character for loaner preflight");
        if (!player) return;
        auto &bag = player->GetInventory();
        const auto expect = [&](ToolType family, Preflight wanted, const char *message)
        {
            test.Expect(world.InspectEmergencyTool(id, family) == wanted, message);
        };
        expect(ToolType::NONE, Preflight::INVALID_FAMILY, "NONE family rejects");
        expect(static_cast<ToolType>(999), Preflight::INVALID_FAMILY,
            "Unknown family rejects");
        test.Expect(world.InspectEmergencyTool(-1, ToolType::AXE) ==
            Preflight::ACTOR_UNAVAILABLE, "Missing actor rejects");
        expect(ToolType::AXE, Preflight::OWNED_USABLE_TOOL, "Fresh axe is owned");
        expect(ToolType::PICKAXE, Preflight::OWNED_USABLE_TOOL, "Fresh pickaxe is owned");
        test.Expect(bag.RemoveItem(axe, 1) && bag.RemoveItem(pick, 1),
            "Prepare legacy missing-tool character");
        expect(ToolType::AXE, Preflight::MISSING_USABLE_TOOL, "No usable axe");
        expect(ToolType::PICKAXE, Preflight::MISSING_USABLE_TOOL, "No usable pickaxe");

        test.Expect(player->GetBank().TryRestore({{ItemType::IRON_AXE, 1}, {pick, 1}}),
            "Bank locked axe and usable pickaxe");
        const auto revision = player->GetBank().GetRevision();
        expect(ToolType::AXE, Preflight::MISSING_USABLE_TOOL, "Locked upgrade is not a usable axe");
        expect(ToolType::PICKAXE, Preflight::OWNED_USABLE_TOOL, "Banked pickaxe blocks duplicate");
        test.Expect(player->GetBank().GetRevision() == revision &&
            player->GetBank().GetItemAmount(pick) == 1 && bag.GetItemAmount(pick) == 0,
            "Preflight cannot withdraw or grant items");
        test.Expect(player->GetEquipment().Equip(EquipmentSlotType::WEAPON, axe),
            "Prepare equipped axe");
        expect(ToolType::AXE, Preflight::OWNED_USABLE_TOOL, "Equipped axe blocks duplicate");
        player->GetEquipment().Unequip(EquipmentSlotType::WEAPON);
        test.Expect(player->GetBank().TryRestore({}) && bag.TryReplaceSlotsAtomically({}) &&
            bag.AddItem(ItemType::LOG, Inventory::SlotCount), "Prepare full bag");
        expect(ToolType::AXE, Preflight::INVENTORY_FULL, "Missing tool cannot fit in full bag");
        test.Expect(bag.GetItemAmount(ItemType::LOG) == Inventory::SlotCount,
            "Preflight does not discard items for capacity");
        test.Expect(bag.TryReplaceSlotsAtomically({}) && bag.AddItem(axe, 1) &&
            bag.AddItem(pick, 1), "Prepare recoverable tools");
        player->GetTutorialState().Skip();
        player->GetPosition().SetPosition(10, 10);
        player->ApplyDamage(100000);
        world.Update();
        expect(ToolType::AXE, Preflight::ACTOR_UNAVAILABLE, "Dead actor cannot request tools");
        AdvanceWorldTicks(world, 4);
        test.Expect(player->IsAlive(), "Character respawns");
        expect(ToolType::AXE, Preflight::RECOVERABLE_USABLE_TOOL, "Live own pile blocks duplicate axe");
        expect(ToolType::PICKAXE, Preflight::RECOVERABLE_USABLE_TOOL, "Live own pile blocks duplicate pickaxe");
        const int otherID = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
        auto *other = GetPlayer(world, otherID);
        test.Expect(other != nullptr, "Create independent character");
        if (other)
        {
            test.Expect(other->GetInventory().RemoveItem(axe, 1), "Remove other actor's axe");
            test.Expect(world.InspectEmergencyTool(otherID, ToolType::AXE) ==
                Preflight::MISSING_USABLE_TOOL, "Foreign pile cannot block recovery");
        }
        player->GetPosition().SetPosition(10, 10);
        world.Update();
        expect(ToolType::AXE, Preflight::OWNED_USABLE_TOOL, "Reclaimed axe blocks duplicate");
        expect(ToolType::PICKAXE, Preflight::OWNED_USABLE_TOOL, "Reclaimed pickaxe blocks duplicate");

        player->ApplyDamage(100000);
        world.Update();
        AdvanceWorldTicks(world, 4);
        const auto *pile = world.GetPlayerRecoveryPile(id);
        test.Expect(pile != nullptr, "Second loss leaves a pile");
        if (pile)
        {
            const int remaining = pile->expiryTick - world.GetCurrentTick();
            AdvanceWorldTicks(world, remaining);
        }
        expect(ToolType::AXE, Preflight::MISSING_USABLE_TOOL, "Expired axe no longer counts");
        expect(ToolType::PICKAXE, Preflight::MISSING_USABLE_TOOL, "Expired pickaxe no longer counts");
        test.Expect(bag.GetItemAmount(axe) == 0 && bag.GetItemAmount(pick) == 0,
            "Preflight never issues ordinary bronze tools");
    }

    void CheckStarterDeathProtection(TestContext &test)
    {
        constexpr auto axe = ItemType::BRONZE_AXE;
        constexpr auto pick = ItemType::BRONZE_PICKAXE;
        constexpr auto iron = ItemType::IRON_AXE;
        for (int scenario = 0; scenario < 6; ++scenario)
        {
            World world(71U);
            const int id = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
            auto &player = *GetPlayer(world, id);
            auto &bag = player.GetInventory();
            player.GetTutorialState().TryRestore(TutorialStep::GATHER_LOG, false);
            if (scenario == 0)
            {
                bag.AddItem(axe, 1);
                bag.AddItem(iron, 1);
                bag.AddItem(ItemType::COAL, 3);
            }
            if (scenario == 1)
            {
                test.Expect(player.GetBank().TryRestore({{axe, 1}}) &&
                    player.GetEquipment().Equip(EquipmentSlotType::WEAPON, pick),
                    "Prepare surviving banked and equipped alternatives");
            }
            if (scenario == 2)
                test.Expect(player.GetBank().TryRestore({{iron, 1}}),
                    "Prepare a banked but skill-locked alternative");
            if (scenario == 3) player.GetTutorialState().Skip();
            if (scenario == 4)
                player.GetTutorialState().TryRestore(TutorialStep::COMPLETE, false);
            if (scenario == 5) bag.RemoveItem(axe, 1);

            player.GetPosition().SetPosition(10, 10);
            player.ApplyDamage(100000);
            world.Update();
            const int retainedAxe = scenario == 0 || scenario == 2 ? 1 : 0;
            const int retainedPick = scenario == 0 || scenario == 2 || scenario == 5 ? 1 : 0;
            test.ExpectEqual(bag.GetItemAmount(axe), retainedAxe,
                "Death retains one usable axe only if still needed and owned");
            test.ExpectEqual(bag.GetItemAmount(pick), retainedPick,
                "Death retains one usable pickaxe only if still needed and owned");
            test.ExpectEqual(PileAmount(world, id, axe),
                (scenario == 0 ? 2 : scenario == 5 ? 0 : 1) - retainedAxe,
                "Axe ownership is conserved between retained bag and pile");
            test.ExpectEqual(PileAmount(world, id, pick), 1 - retainedPick,
                "Pickaxe ownership is conserved between retained bag and pile");
            test.ExpectEqual(PileAmount(world, id, iron), scenario == 0 ? 1 : 0,
                "Skill-locked upgrade remains subject to ordinary loss");
            test.ExpectEqual(PileAmount(world, id, ItemType::COAL), scenario == 0 ? 3 : 0,
                "Non-tool inventory remains subject to ordinary loss");

            if (scenario == 0)
            {
                AdvanceWorldTicks(world, 4);
                test.Expect(player.IsAlive(), "Protected starter tools survive respawn");
                const auto *pile = world.GetPlayerRecoveryPile(id);
                test.Expect(pile != nullptr, "Surplus items create a recovery pile");
                if (pile)
                {
                    const int remaining = pile->expiryTick - world.GetCurrentTick();
                    AdvanceWorldTicks(world, remaining);
                }
                test.Expect(world.GetPlayerRecoveryPile(id) == nullptr &&
                    bag.GetItemAmount(axe) == 1 && bag.GetItemAmount(pick) == 1 &&
                    !bag.HasItem(iron) && !bag.HasItem(ItemType::COAL),
                    "Pile expiry cannot strand this learner or duplicate items");
                player.GetPosition().SetPosition(10, 10);
                player.ApplyDamage(100000);
                world.Update();
                test.Expect(world.GetPlayerRecoveryPile(id) == nullptr &&
                    bag.GetItemAmount(axe) == 1 && bag.GetItemAmount(pick) == 1,
                    "Repeated death with only protected tools creates no pile");
            }
            if (scenario == 1)
                test.Expect(player.GetBank().GetItemAmount(axe) == 1 &&
                    player.GetEquipment().IsEquipped(pick),
                    "Death protection never changes bank or equipment");
        }
    }

    void CheckRecoveryPileQuantityRoundTrip(TestContext &test)
    {
        constexpr int maximum = std::numeric_limits<int>::max();
        constexpr auto coins = ItemType::COINS;
        constexpr auto axe = ItemType::BRONZE_AXE;
        constexpr auto pick = ItemType::BRONZE_PICKAXE;
        World world(71U);
        const int id = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
        auto *player = GetPlayer(world, id);
        test.Expect(player != nullptr, "Create a fresh player for the recovery boundary");
        if (!player) return;
        player->GetTutorialState().TryRestore(TutorialStep::GATHER_LOG, false);
        auto &bag = player->GetInventory();
        test.Expect(bag.AddItem(coins, maximum - 1), "Prepare a near-limit stack");
        player->GetPosition().SetPosition(10, 10);
        player->ApplyDamage(100000);
        world.Update();
        AdvanceWorldTicks(world, 4);
        test.Expect(player->IsAlive() &&
            PileAmount(world, id, coins) == maximum - 1 &&
            bag.GetItemAmount(coins) == 0, "First loss creates a near-limit pile");
        test.Expect(bag.AddItem(coins, 2), "Prepare a second loss before reclaiming");
        player->GetPosition().SetPosition(10, 10);
        player->ApplyDamage(100000);
        world.Update();
        AdvanceWorldTicks(world, 4);
        test.Expect(player->IsAlive(), "Second loss respawns");
        test.ExpectEqual(PileAmount(world, id, coins), maximum,
            "Repeated death cannot exceed the persisted per-item pile limit");
        test.ExpectEqual(bag.GetItemAmount(coins), 1,
            "Unrepresentable excess remains in the bag instead of disappearing");
        test.Expect(bag.GetItemAmount(axe) == 1 && bag.GetItemAmount(pick) == 1,
            "Starter protection still applies across repeated losses");

        // Use a newly created directory, never overwrite an unrelated save.
        std::filesystem::path directory;
        for (int suffix = 0; suffix < 100; ++suffix)
        {
            const auto candidate = std::filesystem::temp_directory_path() /
                ("gameengine_recovery_limit_" + std::to_string(suffix));
            if (std::filesystem::create_directory(candidate))
            {
                directory = candidate;
                break;
            }
        }
        test.Expect(!directory.empty(), "Reserve a disposable save directory");
        if (directory.empty()) return;
        struct Cleanup
        {
            std::filesystem::path path;
            ~Cleanup() { std::error_code error; std::filesystem::remove_all(path, error); }
        } cleanup{directory};
        const auto savePath = directory / "player.save";
        const bool saved = world.SavePlayerToFile(id, savePath).IsSuccess();
        test.Expect(saved, "A bounded outstanding pile can be persisted");
        if (!saved) return;
        World loadedWorld(71U, 72U, 73U);
        const auto loaded = loadedWorld.LoadOrCreatePlayerFromFile(savePath);
        auto *restored = GetPlayer(loadedWorld, loaded.GetPlayerEntityID());
        test.Expect(loaded.IsSuccess() && restored != nullptr, "Reload the bounded pile");
        if (!loaded.IsSuccess() || !restored) return;
        const int restoredID = restored->GetID();
        auto &restoredBag = restored->GetInventory();
        test.Expect(restoredBag.GetItemAmount(coins) == 1 &&
            restoredBag.GetItemAmount(axe) == 1 && restoredBag.GetItemAmount(pick) == 1 &&
            PileAmount(loadedWorld, restoredID, coins) == maximum &&
            !restored->GetTutorialState().IsCompleted(),
            "Reload preserves excess, starter tools, tutorial state and pile separately");
        const auto *pile = loadedWorld.GetPlayerRecoveryPile(restoredID);
        if (!pile) return;
        restored->GetPosition().SetPosition(pile->position.GetX(), pile->position.GetY());
        loadedWorld.Update();
        test.Expect(restoredBag.GetItemAmount(coins) == 1 &&
            PileAmount(loadedWorld, restoredID, coins) == maximum,
            "Overflowing reclaim is rejected without partial transfer");
        test.Expect(restoredBag.RemoveItem(coins, 1), "Make room for the full stack");
        loadedWorld.Update();
        test.Expect(restoredBag.GetItemAmount(coins) == maximum &&
            loadedWorld.GetPlayerRecoveryPile(restoredID) == nullptr,
            "Reclaim succeeds once capacity is available");
        loadedWorld.Update();
        test.ExpectEqual(restoredBag.GetItemAmount(coins), maximum,
            "Another tick cannot duplicate the reclaimed stack");
        test.Expect(loadedWorld.SavePlayerToFile(restoredID, savePath).IsSuccess(),
            "Post-claim save remains valid");
    }

    void CheckRecoveryPileSlotCapacity(TestContext &test)
    {
        constexpr auto log = ItemType::LOG;
        constexpr auto coins = ItemType::COINS;
        constexpr auto axe = ItemType::BRONZE_AXE;
        constexpr auto pick = ItemType::BRONZE_PICKAXE;
        World world(71U);
        const int id = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
        auto *player = GetPlayer(world, id);
        test.Expect(player != nullptr, "Create the repeated-death capacity fixture");
        if (!player) return;
        player->GetTutorialState().TryRestore(TutorialStep::GATHER_LOG, false);
        auto &bag = player->GetInventory();
        const auto die = [&] {
            player->GetPosition().SetPosition(10, 10);
            player->ApplyDamage(100000);
            world.Update();
            AdvanceWorldTicks(world, 4);
            test.Expect(player->IsAlive(), "Capacity fixture respawns");
        };

        // 25 nonstackable Logs and a coin stack occupy 26 recovery slots.
        test.Expect(bag.AddItem(log, 25) && bag.AddItem(coins, 3),
            "Prepare a full bag including two protected tools");
        die();
        test.Expect(PileAmount(world, id, log) == 25 &&
            PileAmount(world, id, coins) == 3,
            "First pile holds 26 slots");
        test.Expect(bag.AddItem(log, 5) && bag.AddItem(coins, 7),
            "Prepare a second loss before reclaiming");
        die();
        test.ExpectEqual(PileAmount(world, id, log), 27,
            "Second death fills only the remaining two recovery slots");
        test.ExpectEqual(PileAmount(world, id, coins), 10,
            "An existing stack can grow without consuming a new slot");
        test.ExpectEqual(bag.GetItemAmount(log), 3,
            "Items beyond the slot budget stay in the bag");
        test.Expect(bag.GetItemAmount(axe) == 1 && bag.GetItemAmount(pick) == 1,
            "Last usable starter tools remain protected");

        const auto *pile = world.GetPlayerRecoveryPile(id);
        test.Expect(pile != nullptr, "The bounded pile remains available");
        if (!pile) return;
        player->GetPosition().SetPosition(pile->position.GetX(), pile->position.GetY());
        world.Update();
        test.Expect(PileAmount(world, id, log) == 27 &&
            bag.GetItemAmount(log) == 3,
            "A claim without enough space has no partial effect");

        // Stage an empty bag, representing storage before an all-or-nothing
        // reclaim. No live command replay is claimed by this fixture.
        test.Expect(player->GetBank().TryRestore({{log, 3}, {axe, 1}, {pick, 1}}) &&
            bag.RemoveItem(log, 3) && bag.RemoveItem(axe, 1) &&
            bag.RemoveItem(pick, 1), "Stage storage for the entire pile");
        world.Update();
        test.Expect(bag.GetItemAmount(log) == 27 &&
            bag.GetItemAmount(coins) == 10 &&
            world.GetPlayerRecoveryPile(id) == nullptr,
            "A previously impossible repeated-death pile now fits exactly");
        world.Update();
        test.Expect(bag.GetItemAmount(log) == 27 && bag.GetItemAmount(coins) == 10,
            "An additional tick cannot duplicate the claim");
    }

    void CheckOversizedLegacyRecovery(TestContext &test)
    {
        constexpr auto log = ItemType::LOG;
        constexpr auto axe = ItemType::BRONZE_AXE;
        constexpr auto pick = ItemType::BRONZE_PICKAXE;
        constexpr auto coins = ItemType::COINS;

        // A normal pile must not become a partial claim simply because the
        // player's current bag cannot hold it.
        Inventory occupied;
        test.Expect(occupied.AddItem(log, 27), "Prepare a nearly full bag");
        std::vector<ItemAmount> normal{{axe, 1}, {pick, 1}};
        test.Expect(!TryClaimOversizedRecoveryPile(occupied, normal) &&
            !occupied.HasItem(axe) && normal.size() == 2,
            "A normal recovery pile retains its all-or-nothing policy");

        std::vector<ItemAmount> invalid{{log, 30}, {coins, std::numeric_limits<int>::max()}, {coins, 1}};
        Inventory empty;
        test.Expect(!TryClaimOversizedRecoveryPile(empty, invalid) &&
            !empty.HasItem(log) && invalid.size() == 3,
            "An unrepresentable legacy pile is rejected before any transfer");

        std::filesystem::path directory;
        for (int suffix = 0; suffix < 100; ++suffix)
        {
            const auto candidate = std::filesystem::temp_directory_path() /
                ("gameengine_legacy_pile_" + std::to_string(suffix));
            if (std::filesystem::create_directory(candidate))
            {
                directory = candidate;
                break;
            }
        }
        test.Expect(!directory.empty(), "Reserve a disposable legacy save directory");
        if (directory.empty()) return;
        struct Cleanup
        {
            std::filesystem::path path;
            ~Cleanup() { std::error_code error; std::filesystem::remove_all(path, error); }
        } cleanup{directory};
        const auto savePath = directory / "player.save";

        World source(71U);
        const int sourceID = source.CreatePlayer(PlayerInitializationMode::FRESH_START);
        auto *original = GetPlayer(source, sourceID);
        if (!original) { test.Expect(false, "Create legacy fixture player"); return; }
        original->GetTutorialState().TryRestore(TutorialStep::GATHER_LOG, false);
        test.Expect(original->GetInventory().RemoveItem(axe, 1) &&
            original->GetInventory().RemoveItem(pick, 1), "Move both tools into the legacy pile");
        auto data = PlayerSaveState::Capture(*original);
        data.recoveryPile = {true, 10, 10, 100, {{log, 30}, {axe, 1}, {pick, 1}}};
        const bool saved = PlayerSaveFileStore::Save(savePath, data).IsSuccess();
        test.Expect(saved, "Persist an old valid v13 save with a 32-slot pile");
        if (!saved) return;

        World world(71U, 72U, 73U);
        const auto loaded = world.LoadOrCreatePlayerFromFile(savePath);
        auto *player = GetPlayer(world, loaded.GetPlayerEntityID());
        test.Expect(loaded.IsSuccess() && player != nullptr, "Load oversized legacy pile");
        if (!loaded.IsSuccess() || !player) return;
        const int id = player->GetID();
        const auto *pile = world.GetPlayerRecoveryPile(id);
        if (!pile) { test.Expect(false, "Legacy pile exists"); return; }
        const int expiry = pile->expiryTick;
        player->GetPosition().SetPosition(pile->position.GetX(), pile->position.GetY());
        world.Update();
        test.Expect(player->GetInventory().GetItemAmount(log) == 28 &&
            PileAmount(world, id, log) == 2 && PileAmount(world, id, axe) == 1 &&
            PileAmount(world, id, pick) == 1,
            "First trip takes only fitting items and leaves both tools recoverable");
        pile = world.GetPlayerRecoveryPile(id);
        test.Expect(pile && pile->expiryTick == expiry, "Partial claim does not refresh expiry");
        world.Update();
        test.Expect(player->GetInventory().GetItemAmount(log) == 28 &&
            PileAmount(world, id, log) == 2, "Full bag cannot claim the remainder or duplicate items");
        const int timeLeft = expiry - world.GetCurrentTick();
        const bool checkpoint = world.SavePlayerToFile(id, savePath).IsSuccess();
        test.Expect(checkpoint, "Save after partial recovery");
        if (!checkpoint) return;

        World reloaded(71U, 72U, 73U);
        const auto resumed = reloaded.LoadOrCreatePlayerFromFile(savePath);
        auto *restored = GetPlayer(reloaded, resumed.GetPlayerEntityID());
        test.Expect(resumed.IsSuccess() && restored != nullptr, "Reload after first recovery trip");
        if (!resumed.IsSuccess() || !restored) return;
        const int restoredID = restored->GetID();
        pile = reloaded.GetPlayerRecoveryPile(restoredID);
        test.Expect(pile && pile->expiryTick - reloaded.GetCurrentTick() == timeLeft &&
            restored->GetInventory().GetItemAmount(log) == 28 &&
            PileAmount(reloaded, restoredID, log) == 2,
            "Save/reload preserves the remainder, claimed items and expiry separately");
        if (!pile) return;
        test.Expect(restored->GetBank().TryRestore({{log, 28}}) &&
            restored->GetInventory().RemoveItem(log, 28), "Stage storage between recovery trips");
        restored->GetPosition().SetPosition(pile->position.GetX(), pile->position.GetY());
        reloaded.Update();
        test.Expect(reloaded.GetPlayerRecoveryPile(restoredID) == nullptr &&
            restored->GetBank().GetItemAmount(log) == 28 &&
            restored->GetInventory().GetItemAmount(log) == 2 &&
            restored->GetInventory().GetItemAmount(axe) == 1 &&
            restored->GetInventory().GetItemAmount(pick) == 1,
            "Second trip reclaims both original tools and conserves all 30 logs");
        reloaded.Update();
        test.Expect(restored->GetInventory().GetItemAmount(axe) == 1 &&
            restored->GetInventory().GetItemAmount(pick) == 1,
            "Another tick cannot grant the tools again");
    }

    CombatRatings MakeRatings(
        int attackAccuracy,
        int meleeStrength,
        int defence,
        int maximumHealth)
    {
        CombatRatings ratings;
        ratings.attackAccuracy = attackAccuracy;
        ratings.meleeStrength = meleeStrength;
        ratings.defence = defence;
        ratings.maximumHealth = maximumHealth;
        return ratings;
    }
}

int main()
{
    TestContext test;

    static_assert(
        std::is_same_v<
            decltype(std::declval<const World &>().GetEntityDiedEvents()),
            const std::vector<EntityDiedEvent> &>,
        "Death-event collection must be exposed as a const reference");

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{5, 1, 1}));

        int attackerID = world.CreatePlayer();
        int defenderID = world.CreatePlayer();

        Player *attacker = GetPlayer(world, attackerID);
        Player *defender = GetPlayer(world, defenderID);

        attacker->GetPosition().SetPosition(10, 10);
        defender->GetPosition().SetPosition(11, 10);

        world.TryStartMeleeAttack(
            attackerID,
            defenderID,
            1);

        world.Update();

        test.Expect(
            defender->GetCurrentHealth() > 0,
            "Nonlethal damage keeps defender alive");
        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Nonlethal damage creates no death event");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{1, 3, 1}));

        int attackerID = world.CreatePlayer();
        int defenderID = world.CreatePlayer();

        Player *attacker = GetPlayer(world, attackerID);
        Player *defender = GetPlayer(world, defenderID);

        attacker->GetPosition().SetPosition(10, 10);
        defender->GetPosition().SetPosition(11, 10);

        world.TryStartMeleeAttack(
            attackerID,
            defenderID,
            1);

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Miss creates no death event");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{5, 1, 0}));

        int attackerID = world.CreatePlayer();
        int defenderID = world.CreatePlayer();

        Player *attacker = GetPlayer(world, attackerID);
        Player *defender = GetPlayer(world, defenderID);

        attacker->GetPosition().SetPosition(10, 10);
        defender->GetPosition().SetPosition(11, 10);

        world.TryStartMeleeAttack(
            attackerID,
            defenderID,
            1);

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Zero-damage hit creates no death event");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{9, 1, 1}));

        int playerID = world.CreatePlayer();
        int monsterID = world.CreateMonster(
            11,
            10,
            MakeRatings(1, 1, 1, 1));

        Player *player = GetPlayer(world, playerID);
        player->GetPosition().SetPosition(10, 10);

        world.TryStartMeleeAttack(
            playerID,
            monsterID,
            1);

        world.Update();

        const std::vector<EntityDiedEvent> &events =
            world.GetEntityDiedEvents();

        test.ExpectEqual(
            static_cast<int>(events.size()),
            1,
            "Killing damage creates exactly one death event");

        if (!events.empty())
        {
            test.ExpectEqual(
                events[0].deadEntityID,
                monsterID,
                "Death event records the dead entity");
            test.ExpectEqual(
                events[0].killerEntityID,
                playerID,
                "Death event records the killer entity");
            test.ExpectEqual(
                events[0].deathTick,
                world.GetCurrentTick(),
                "Death event records the authoritative world tick");
        }

        test.Expect(
            world.GetEntityByID(monsterID) != nullptr,
            "Dead monster remains in EntityManager");

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Death events are cleared deterministically on the next update");

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Repeated world updates do not duplicate death events");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{9, 1, 1, 9, 1, 1}));

        int firstKillerID = world.CreatePlayer();
        int secondKillerID = world.CreatePlayer();
        int monsterID = world.CreateMonster(
            11,
            10,
            MakeRatings(1, 1, 1, 1));

        Player *firstKiller =
            GetPlayer(world, firstKillerID);
        Player *secondKiller =
            GetPlayer(world, secondKillerID);
        Monster *monster =
            GetMonster(world, monsterID);

        firstKiller->GetPosition().SetPosition(10, 10);
        secondKiller->GetPosition().SetPosition(12, 10);

        world.TryStartMeleeAttack(
            firstKillerID,
            monsterID,
            1);

        world.Update();

        const std::vector<EntityDiedEvent> &firstDeathEvents =
            world.GetEntityDiedEvents();

        test.ExpectEqual(
            static_cast<int>(firstDeathEvents.size()),
            1,
            "First monster death produces exactly one event");

        int firstDeathTick = -1;

        if (!firstDeathEvents.empty())
        {
            firstDeathTick =
                firstDeathEvents[0].deathTick;

            test.ExpectEqual(
                firstDeathEvents[0].deadEntityID,
                monsterID,
                "First death records the monster ID");
            test.ExpectEqual(
                firstDeathEvents[0].killerEntityID,
                firstKillerID,
                "First death records the first killer");
        }

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "First death event clears on next update without duplication");

        test.Expect(
            monster != nullptr,
            "Monster exists for repeated lifecycle validation");

        if (monster != nullptr)
        {
            monster->RestoreHealthToFull();
        }

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Revival re-arm update creates no death event");

        world.TryStartMeleeAttack(
            secondKillerID,
            monsterID,
            1);

        world.Update();

        const std::vector<EntityDiedEvent> &secondDeathEvents =
            world.GetEntityDiedEvents();

        test.ExpectEqual(
            static_cast<int>(secondDeathEvents.size()),
            1,
            "Second death after revival produces exactly one new event");

        if (!secondDeathEvents.empty())
        {
            test.ExpectEqual(
                secondDeathEvents[0].deadEntityID,
                monsterID,
                "Second death records the same monster ID");
            test.ExpectEqual(
                secondDeathEvents[0].killerEntityID,
                secondKillerID,
                "Second death records the second killer");
            test.Expect(
                secondDeathEvents[0].deathTick >
                    firstDeathTick,
                "Second death event records a later world tick");
        }

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Further dead ticks do not duplicate the second death event");
    }

    {
        World world;

        int playerID = world.CreatePlayer();

        Player *player = GetPlayer(world, playerID);
        player->ApplyDamage(100000);

        world.Update();

        const std::vector<EntityDiedEvent> &events =
            world.GetEntityDiedEvents();

        test.ExpectEqual(
            static_cast<int>(events.size()),
            1,
            "Dead-combatant cleanup discovers an out-of-combat death once");

        if (!events.empty())
        {
            test.ExpectEqual(
                events[0].deadEntityID,
                playerID,
                "Cleanup death event records the dead entity");
            test.ExpectEqual(
                events[0].killerEntityID,
                EntityDiedEvent::InvalidKillerEntityID,
                "Cleanup death event uses invalid killer when no damage source is known");
        }

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Dead-combatant cleanup remains idempotent across updates");
        test.Expect(
            world.GetEntityByID(playerID) != nullptr,
            "Dead player remains in EntityManager");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{9, 1, 1}));

        int attackerID = world.CreatePlayer();
        int defenderID = world.CreatePlayer();

        Player *attacker = GetPlayer(world, attackerID);
        Player *defender = GetPlayer(world, defenderID);

        attacker->GetPosition().SetPosition(10, 10);
        defender->GetPosition().SetPosition(11, 10);

        world.TryStartMeleeAttack(
            attackerID,
            defenderID,
            2);

        world.CancelActionsForEntity(
            attackerID,
            ActionCancelReason::INTERFACE_CLOSED);

        AdvanceWorldTicks(world, 2);

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Cancelled attacks create no death event");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{9, 1, 1}));

        int attackerID = world.CreatePlayer();
        int defenderID = world.CreatePlayer();

        Player *attacker = GetPlayer(world, attackerID);
        Player *defender = GetPlayer(world, defenderID);

        attacker->GetPosition().SetPosition(10, 10);
        defender->GetPosition().SetPosition(11, 10);

        world.TryStartMeleeAttack(
            attackerID,
            defenderID,
            1);

        defender->GetPosition().SetPosition(40, 40);

        world.Update();

        test.Expect(
            world.GetEntityDiedEvents().empty(),
            "Invalidated completion creates no death event");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{9, 1, 1}));

        int defenderID = world.CreatePlayer();
        int attackerID = world.CreateMonster(
            11,
            10,
            MakeRatings(10, 15, 1, 30));

        Player *defender = GetPlayer(world, defenderID);
        Monster *attacker = GetMonster(world, attackerID);

        defender->GetInventory().AddItem(ItemType::COAL, 3);

        attacker->GetPosition().SetPosition(11, 10);
        defender->GetPosition().SetPosition(10, 10);
        defender->ApplyDamage(defender->GetCurrentHealth() - 1);

        world.TryStartMeleeAttack(
            attackerID,
            defenderID,
            1);

        world.Update();

        const std::vector<EntityDiedEvent> &events =
            world.GetEntityDiedEvents();

        test.ExpectEqual(
            static_cast<int>(events.size()),
            1,
            "Monster killing player creates one death event");

        if (!events.empty())
        {
            test.ExpectEqual(
                events[0].deadEntityID,
                defenderID,
                "Monster kill records dead player");
            test.ExpectEqual(
                events[0].killerEntityID,
                attackerID,
                "Monster kill records monster as killer");
        }

        const World::PlayerDeathRecovery *recovery =
            world.GetPlayerDeathRecovery(defenderID);
        test.Expect(recovery != nullptr,
            "Player death schedules a visible recovery state");
        if (recovery != nullptr)
        {
            test.ExpectEqual(recovery->killerEntityID, attackerID,
                "Recovery state explains which entity caused the death");
            test.ExpectEqual(recovery->deathX, 10,
                "Recovery state records the death location");
            test.ExpectEqual(recovery->deathY, 10,
                "Recovery state records the death location Y");
        }

        const PlayerRecoveryPile *pile =
            world.GetPlayerRecoveryPile(defenderID);
        test.Expect(pile != nullptr,
            "Player death protects ordinary inventory in a recovery pile");
        test.ExpectEqual(defender->GetInventory().GetItemAmount(ItemType::COAL),
            0, "Recovered items leave the respawn inventory");
        for (int tick = 0; tick < 3; ++tick)
        {
            world.Update();
        }

        test.Expect(!defender->IsAlive(),
            "Player remains dead until the recovery delay expires");
        world.Update();
        test.Expect(defender->IsAlive(),
            "Player respawns when the recovery delay expires");
        test.ExpectEqual(defender->GetCurrentHealth(),
            defender->GetMaximumHealth(),
            "Respawn restores the player to full health");
        test.ExpectEqual(defender->GetPosition().GetX(),
            DevelopmentWorldContent::PlayerSpawnX,
            "Respawn returns the player to the village safe point X");
        test.ExpectEqual(defender->GetPosition().GetY(),
            DevelopmentWorldContent::PlayerSpawnY,
            "Respawn returns the player to the village safe point Y");
        test.Expect(world.GetPlayerDeathRecovery(defenderID) == nullptr,
            "Completed recovery no longer remains pending");

        const std::filesystem::path recoverySavePath =
            std::filesystem::temp_directory_path() /
            "gameengine_recovery_pile_roundtrip.save";
        std::filesystem::remove(recoverySavePath);
        test.Expect(world.SavePlayerToFile(defenderID, recoverySavePath).IsSuccess(),
            "Outstanding recovery pile saves with the living player");
        World loadedWorld(71U, 72U, 73U);
        const WorldPlayerLoadResult loaded =
            loadedWorld.LoadOrCreatePlayerFromFile(recoverySavePath);
        Player *loadedPlayer = dynamic_cast<Player *>(
            loadedWorld.GetEntityByID(loaded.GetPlayerEntityID()));
        const PlayerRecoveryPile *loadedPile = loadedPlayer == nullptr
            ? nullptr
            : loadedWorld.GetPlayerRecoveryPile(loadedPlayer->GetID());
        test.Expect(loaded.IsSuccess() && loadedPlayer != nullptr &&
                loadedPile != nullptr &&
                loadedPlayer->GetInventory().GetItemAmount(ItemType::COAL) == 0,
            "Load restores protected items only in the recovery pile");
        if (loadedPlayer != nullptr && loadedPile != nullptr)
        {
            loadedPlayer->GetPosition().SetPosition(
                loadedPile->position.GetX(), loadedPile->position.GetY());
            loadedWorld.Update();
            test.ExpectEqual(
                loadedPlayer->GetInventory().GetItemAmount(ItemType::COAL), 3,
                "Loaded recovery pile can be reclaimed exactly once");
            test.Expect(loadedWorld.GetPlayerRecoveryPile(
                    loadedPlayer->GetID()) == nullptr,
                "Loaded recovery claim removes persisted pile state");
        }
        std::filesystem::remove(recoverySavePath);

        defender->GetPosition().SetPosition(10, 10);
        world.Update();
        test.ExpectEqual(defender->GetInventory().GetItemAmount(ItemType::COAL),
            3, "Returning to the death location restores pile items");
        test.Expect(world.GetPlayerRecoveryPile(defenderID) == nullptr,
            "Claimed recovery pile cannot be collected twice");
        world.Update();
        test.ExpectEqual(defender->GetInventory().GetItemAmount(ItemType::COAL),
            3, "Repeated updates cannot duplicate recovered items");
    }

    {
        World world(std::make_unique<SequenceRandomSource>(
            std::vector<int>{9, 1, 1}));

        int attackerID = world.CreatePlayer();
        int defenderID = world.CreatePlayer();

        int observerID = world.CreatePlayer();
        Player *attacker = GetPlayer(world, attackerID);
        Player *defender = GetPlayer(world, defenderID);
        Player *observer = GetPlayer(world, observerID);

        attacker->GetPosition().SetPosition(10, 10);
        defender->GetPosition().SetPosition(11, 10);
        observer->GetPosition().SetPosition(13, 9);

        OpenFurnace(test, world, observerID);

        observer->GetInventory().AddItem(ItemType::COPPER_ORE, 2);
        observer->GetInventory().AddItem(ItemType::TIN_ORE, 2);

        world.TryStartRecipeAction(
            observerID,
            RecipeType::BRONZE_BAR);

        defender->ApplyDamage(defender->GetCurrentHealth() - 1);

        world.TryStartMeleeEngagement(
            attackerID,
            defenderID,
            1);

        world.TryStartMeleeEngagement(
            defenderID,
            attackerID,
            1);

        world.Update();

        const Action *attackerAction =
            world.GetActionForEntity(attackerID);
        const Action *defenderAction =
            world.GetActionForEntity(defenderID);
        const Action *observerAction =
            world.GetActionForEntity(observerID);

        test.Expect(
            attackerAction == nullptr,
            "Death cleanup cancels reciprocal melee action from the killer's side");
        test.Expect(
            defenderAction == nullptr,
            "Death cleanup cancels reciprocal melee action from the dead side");
        test.Expect(
            observerAction != nullptr &&
                observerAction->GetType() == ActionType::RECIPE,
            "Unrelated action remains active during combat death cleanup");
    }

    CheckEmergencyToolPreflight(test);
    CheckStarterDeathProtection(test);
    CheckRecoveryPileQuantityRoundTrip(test);
    CheckRecoveryPileSlotCapacity(test);
    CheckOversizedLegacyRecovery(test);
    return test.Finish();
}
