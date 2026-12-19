// Opt-in authored-map acceptance probe. Link against the pinned production core.
#include "Content/Import/StarterWorldRuntimeInput.h"
#include "NPC/NPC.h"
#include "Entity/Monster/Monster.h"
#include "Tutorial/StarterJourney.h"
#include "Quest/QuestJournal.h"
#include "Tools/AuthoritativeReplay.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

namespace
{
int checks = 0;
unsigned int ParseWardenSeed(const std::string &text)
{
    unsigned int seed = 0;
    const auto end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, seed);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::runtime_error("invalid Warden combat seed: expected an unsigned decimal integer");
    return seed;
}
void Need(bool condition, const char *message)
{
    if (!condition) throw std::runtime_error(message);
    ++checks;
}

Player &Actor(World &world, int id)
{
    auto *actor = dynamic_cast<Player *>(world.GetEntityByID(id));
    if (!actor) throw std::runtime_error("missing replay player");
    return *actor;
}

int Npc(World &world, NpcType type)
{
    for (const auto &entity : world.GetEntities())
        if (const auto *npc = dynamic_cast<const NPC *>(entity.get());
            npc && npc->GetNpcType() == type)
            return npc->GetID();
    throw std::runtime_error("missing authored quest contact");
}

int Table(World &world)
{
    for (const auto &station : world.GetStations())
        if (station.GetStationType() == StationType::CRAFTING_TABLE)
            return station.GetID();
    throw std::runtime_error("missing authored crafting table");
}

void State(const Player &actor, QuestId id, QuestState state, int progress)
{
    const auto *record = actor.GetQuestJournal().TryGet(id);
    Need(record && record->state == state && record->progress == progress,
        "unexpected story quest state or progress");
}

int Amount(const Player &actor, ItemType item)
{
    return actor.GetInventory().GetItemAmount(item);
}

void Reject(AuthoritativeReplay &run, ServerCommandData command)
{
    const auto id = run.world.EnqueueCommand(std::move(command));
    run.Step();
    for (const auto &result : run.world.GetCommandProcessingResults())
        if (result.commandID == id)
        {
            Need(result.resultCode != CommandResultCode::ACCEPTED,
                "invalid quest command accepted");
            return;
        }
    throw std::runtime_error("missing command result");
}

void Visit(AuthoritativeReplay &run, int npc)
{
    const auto session = run.Talk(npc);
    run.Submit(DialogueCloseCommand{run.player.GetID(), session});
}

void Prepare(const StarterWorldExport::Snapshot &snapshot,
    const std::filesystem::path &ready)
{
    World world(snapshot, 1337U, 7331U, 9001U);
    auto &actor = Actor(world, world.CreatePlayer(PlayerInitializationMode::FRESH_START));
    AuthoritativeReplay run{world, actor};
    const int id = actor.GetID();
    const int mara = Npc(world, NpcType::DEVELOPMENT_GUIDE);
    const int sera = Npc(world, NpcType::SERA_FLINT);
    const int torren = Npc(world, NpcType::TORREN_ASH);
    const int nessa = Npc(world, NpcType::NESSA_THORNE);

    State(actor, QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0);
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::UNAVAILABLE, 0);
    Visit(run, sera);
    State(actor, QuestId::TRACKS_IN_THE_ASH, QuestState::AVAILABLE, 0);

    auto session = run.Talk(mara);
    run.Submit(QuestAcceptCommand{id, mara, session, QuestId::TRACKS_IN_THE_ASH});
    State(actor, QuestId::TRACKS_IN_THE_ASH, QuestState::ACTIVE, 0);
    run.Submit(DialogueCloseCommand{id, session});
    Visit(run, sera);
    State(actor, QuestId::TRACKS_IN_THE_ASH, QuestState::READY_TO_COMPLETE, 1);
    session = run.Talk(mara);
    const int coins = Amount(actor, ItemType::COINS);
    run.Submit(QuestCompleteCommand{id, mara, session, QuestId::TRACKS_IN_THE_ASH});
    Need(Amount(actor, ItemType::COINS) == coins + 15, "Tracks reward mismatch");
    State(actor, QuestId::TRACKS_IN_THE_ASH, QuestState::COMPLETED, 1);
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0);
    Reject(run, QuestCompleteCommand{id, mara, session, QuestId::TRACKS_IN_THE_ASH});
    Need(Amount(actor, ItemType::COINS) == coins + 15, "Tracks rewarded twice");
    run.Submit(DialogueCloseCommand{id, session});

    session = run.Talk(nessa);
    Reject(run, QuestAcceptCommand{id, nessa, session, QuestId::SHIELD_OR_SHELTER});
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::AVAILABLE, 0);
    run.Submit(DialogueCloseCommand{id, session});
    session = run.Talk(torren);
    run.Submit(QuestAcceptCommand{id, torren, session, QuestId::SHIELD_OR_SHELTER});
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::ACTIVE, 0);
    run.Submit(DialogueCloseCommand{id, session});

    run.Equip(ItemType::BRONZE_AXE);
    run.Gather(ResourceType::NORMAL_TREE, ItemType::LOG, 2);
    run.OpenStation(Table(world));
    std::array<ItemType, 9> plank{};
    plank[4] = ItemType::LOG;
    while (Amount(actor, ItemType::WOODEN_PLANKS) < 6)
        run.Craft(plank);
    const std::array<ItemType, 9> shield{
        ItemType::WOODEN_PLANKS, ItemType::NONE, ItemType::WOODEN_PLANKS,
        ItemType::WOODEN_PLANKS, ItemType::WOODEN_PLANKS, ItemType::WOODEN_PLANKS,
        ItemType::NONE, ItemType::WOODEN_PLANKS, ItemType::NONE};
    run.Craft(shield);
    run.Submit(CloseStationCommand{id});
    Need(Amount(actor, ItemType::WOODEN_SHIELD) == 1, "shield not crafted");
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::READY_TO_COMPLETE, 1);
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::UNAVAILABLE, 0);
    Need(world.SavePlayerToFile(id, ready).IsSuccess(), "ready checkpoint save failed");
    std::cout << "ready_ticks=" << run.ticks << '\n';
}

void Claim(const StarterWorldExport::Snapshot &snapshot,
    const std::filesystem::path &ready, const std::filesystem::path &completed,
    bool alternate)
{
    World world(snapshot, 1337U, 7331U, 9001U);
    const auto load = world.LoadOrCreatePlayerFromFile(ready);
    Need(load.IsSuccess() && load.WasLoadedFromFile() && !load.UsedSpawnFallback(),
        "ready checkpoint did not reload at saved position");
    auto &actor = Actor(world, load.GetPlayerEntityID());
    AuthoritativeReplay run{world, actor};
    const int id = actor.GetID();
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::READY_TO_COMPLETE, 1);
    Need(Amount(actor, ItemType::WOODEN_SHIELD) == 1, "saved shield missing");
    const int coins = Amount(actor, ItemType::COINS);
    const int meat = Amount(actor, ItemType::COOKED_MEAT);
    const int contact = Npc(world, alternate ? NpcType::NESSA_THORNE : NpcType::TORREN_ASH);
    const auto session = run.Talk(contact);
    run.Submit(QuestCompleteCommand{id, contact, session, QuestId::SHIELD_OR_SHELTER});
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::COMPLETED, 1);
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0);
    Need(Amount(actor, ItemType::COINS) == coins + (alternate ? 0 : 25), "shield coin reward mismatch");
    Need(Amount(actor, ItemType::COOKED_MEAT) == meat + (alternate ? 3 : 0), "shield food reward mismatch");
    Need(Amount(actor, ItemType::WOODEN_SHIELD) == 1, "claim consumed shield");
    run.Submit(DialogueCloseCommand{id, session});
    Need(world.SavePlayerToFile(id, completed).IsSuccess(), "completed checkpoint save failed");
    std::cout << "claim_ticks=" << run.ticks << '\n';
}


int Station(World &world, StationType type)
{
    for (const auto &station : world.GetStations())
        if (station.GetStationType() == type) return station.GetID();
    throw std::runtime_error("missing combat preparation station");
}

// Story-only control: explicitly skip the tutorial via its public command.
// Do not inject any gear, money, XP, healing or objective credit.
void PrepareCombat(AuthoritativeReplay &run)
{
    auto &actor = run.player;
    const int id = actor.GetID();
    run.Submit(SkipTutorialCommand{id});
    Need(actor.GetTutorialState().IsCompleted() && actor.GetTutorialState().IsSkipped(),
        "tutorial skip did not apply");
    const auto plan = StarterJourney::GetMaterialPlan(false);
    run.Equip(ItemType::WOODEN_SHIELD);
    run.Equip(ItemType::BRONZE_PICKAXE);
    run.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, plan.copperOre);
    run.Gather(ResourceType::TIN_ROCK, ItemType::TIN_ORE, plan.tinOre);
    run.OpenStation(Station(run.world, StationType::FURNACE), StationType::FURNACE);
    run.Submit(StartRecipeCommand{id, RecipeType::BRONZE_BAR});
    run.FinishAction();
    Need(Amount(actor, ItemType::BRONZE_BAR) >= plan.bronzeBars, "missing sword bars");
    run.Submit(StartRecipeCommand{id, RecipeType::BRONZE_SWORD});
    run.FinishAction();
    run.Submit(CloseStationCommand{id});

    // Fund four stackable tonics from existing quest rewards and earned ore.
    const int guide = Npc(run.world, NpcType::DEVELOPMENT_GUIDE);
    constexpr int tonicBudget = 80;
    for (int batch = 0; Amount(actor, ItemType::COINS) < tonicBudget; ++batch)
    {
        Need(batch < 8, "bounded food funding failed");
        Need(actor.GetEquipment().IsEquipped(ItemType::BRONZE_PICKAXE), "funding tool not equipped");
        run.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, 10);
        const int before = Amount(actor, ItemType::COINS);
        auto shop = run.OpenShop(guide);
        run.Submit(ShopSellCommand{id, shop, ItemType::COPPER_ORE, 10});
        run.Submit(ShopCloseCommand{id, shop});
        Need(Amount(actor, ItemType::COINS) == before + 20, "ore sale value changed");
    }
    auto shop = run.OpenShop(guide);
    const int before = Amount(actor, ItemType::COINS);
    run.Submit(ShopBuyCommand{id, shop, ItemType::HEALING_TONIC, 4});
    run.Submit(ShopCloseCommand{id, shop});
    Need(Amount(actor, ItemType::HEALING_TONIC) == 4 &&
        Amount(actor, ItemType::COINS) == before - tonicBudget, "food purchase mismatch");
    run.Equip(ItemType::BRONZE_SWORD);
    Need(actor.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD), "shield lost during preparation");
    std::cout << "combat_preparation_ticks=" << run.ticks << '\n';
}

template<class Observe>
int LivingAshfang(AuthoritativeReplay &run, Observe observe)
{
    for (int bound = 0; bound < 2000; ++bound)
    {
        for (const auto &entity : run.world.GetEntities())
            if (const auto *monster = dynamic_cast<const Monster *>(entity.get());
                monster && monster->IsAlive() &&
                monster->GetNpcType() == NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER)
                return monster->GetID();
        run.Step();
        observe(-1);
    }
    throw std::runtime_error("Ashfang did not respawn within the replay bound");
}

void FightAshfangs(AuthoritativeReplay &run)
{
    auto &actor = run.player;
    const int id = actor.GetID();
    int foodUsed = 0, damageTaken = 0, minimumHealth = actor.GetCurrentHealth();
    const int start = run.ticks;
    const auto observe = [&](int target)
    {
        minimumHealth = std::min(minimumHealth, actor.GetCurrentHealth());
        for (const auto &event : run.world.GetMeleeCombatEvents())
            if (event.defenderEntityID == id) damageTaken += event.actualDamageApplied;
        for (const auto &event : run.world.GetEntityDiedEvents())
            if (event.deadEntityID == target && event.killerEntityID == id) return true;
        return false;
    };
    for (int kills = 1; kills <= 3; ++kills)
    {
        const int target = LivingAshfang(run, observe);
        run.Submit(AttackCommand{id, target});
        bool defeated = observe(target);
        for (int bound = 0; !defeated; ++bound)
        {
            Need(bound < 2000, "Ashfang fight exceeded its bound");
            ItemType food = ItemType::NONE;
            const int missing = actor.GetMaximumHealth() - actor.GetCurrentHealth();
            if (missing >= 12 && Amount(actor, ItemType::HEALING_TONIC) > 0)
                food = ItemType::HEALING_TONIC;
            else if (missing >= 5 && Amount(actor, ItemType::COOKED_MEAT) > 0)
                food = ItemType::COOKED_MEAT;
            if (food != ItemType::NONE)
            {
                const int before = Amount(actor, food);
                run.Submit(UseInventoryItemCommand{id, run.Slot(food)});
                Need(Amount(actor, food) == before - 1, "food use did not consume one item");
                ++foodUsed;
            }
            else run.Step();
            defeated = observe(target);
        }
        State(actor, QuestId::FANGS_AT_THE_GATE,
            kills == 3 ? QuestState::READY_TO_COMPLETE : QuestState::ACTIVE, kills);
    }
    State(actor, QuestId::HEART_OF_THE_ASH, QuestState::UNAVAILABLE, 0);
    std::cout << "fangs_kills=3\nfangs_fight_phase_ticks=" << run.ticks - start
        << "\nfangs_damage_taken=" << damageTaken << "\nfangs_minimum_health=" << minimumHealth
        << "\nfangs_food_used=" << foodUsed << '\n';
}

// Fixed preparation budget for the first diagnostic boss attempt, not a
// recommended player route. All funding is earned through ordinary commands.
void PrepareWarden(AuthoritativeReplay &run, int targetTonics, bool largerOreBatch)
{
    auto &actor = run.player;
    const int id = actor.GetID();
    const int guide = Npc(run.world, NpcType::DEVELOPMENT_GUIDE);
    Need(targetTonics == 20 || targetTonics == 24 || targetTonics == 32,
        "unsupported Warden supply target");
    const int needed = std::max(0, targetTonics - Amount(actor, ItemType::HEALING_TONIC));
    const int budget = needed * 20;
    const int start = run.ticks;
    std::cout << "warden_supply_target=" << targetTonics << std::endl;
    // Match the ten-ore control's total earned coins, including its rounding.
    // The final larger-batch trip may be partial; do not overfund this arm.
    const int deficit = std::max(0, budget - Amount(actor, ItemType::COINS));
    const int fundingTarget = Amount(actor, ItemType::COINS) + ((deficit + 19) / 20) * 20;
    int sales = 0;
    if (largerOreBatch)
        std::cout << "warden_ore_batch_limit=18\nwarden_funding_coins="
            << fundingTarget - Amount(actor, ItemType::COINS) << std::endl;
    if (Amount(actor, ItemType::COINS) < budget)
    {
        run.Equip(ItemType::BRONZE_PICKAXE);
        for (int batch = 0; Amount(actor, ItemType::COINS) < (largerOreBatch ? fundingTarget : budget); ++batch)
        {
            Need(batch < 32, "bounded Warden supply funding failed");
            const int quantity = largerOreBatch
                ? std::min(18, (fundingTarget - Amount(actor, ItemType::COINS)) / 2) : 10;
            if (largerOreBatch)
            {
                const auto &slots = actor.GetInventory().GetSlots();
                const auto free = std::count_if(slots.begin(), slots.end(),
                    [](const auto &slot) { return slot.IsEmpty(); });
                Need(Amount(actor, ItemType::COPPER_ORE) == 0 && quantity > 0 &&
                    free >= quantity, "larger Warden ore batch lacks earned bag capacity");
            }
            run.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, quantity);
            const int before = Amount(actor, ItemType::COINS);
            const auto shop = run.OpenShop(guide);
            run.Submit(ShopSellCommand{id, shop, ItemType::COPPER_ORE, quantity});
            run.Submit(ShopCloseCommand{id, shop});
            Need(Amount(actor, ItemType::COINS) == before + 2 * quantity, "Warden ore sale mismatch");
            ++sales;
        }
    }
    if (largerOreBatch)
    {
        // A partial final trip is needed when a full batch crosses the
        // unrounded budget but not the control's rounded funding target.
        Need(Amount(actor, ItemType::COINS) == fundingTarget, "Warden funding total differs from control");
        std::cout << "warden_funding_sales=" << sales << std::endl;
    }
    if (needed > 0)
    {
        const int before = Amount(actor, ItemType::COINS);
        const auto shop = run.OpenShop(guide);
        run.Submit(ShopBuyCommand{id, shop, ItemType::HEALING_TONIC, needed});
        run.Submit(ShopCloseCommand{id, shop});
        Need(Amount(actor, ItemType::COINS) == before - budget, "Warden supply price mismatch");
    }
    if (!actor.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD))
        run.Equip(ItemType::BRONZE_SWORD);
    Need(actor.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD), "Warden shield missing");
    Need(Amount(actor, ItemType::HEALING_TONIC) >= targetTonics, "Warden supply target not met");
    std::cout << "warden_preparation_ticks=" << run.ticks - start
        << "\nwarden_tonics_purchased=" << needed
        << "\nwarden_supply_coins=" << budget << std::endl;
}

void FightWarden(AuthoritativeReplay &run)
{
    auto &actor = run.player;
    const int id = actor.GetID();
    int target = -1;
    for (const auto &entity : run.world.GetEntities())
        if (const auto *monster = dynamic_cast<const Monster *>(entity.get());
            monster && monster->IsAlive() &&
            monster->GetNpcType() == NpcType::ELITE_DEVELOPMENT_MONSTER)
        {
            Need(target == -1, "ambiguous authored Cinder Warden");
            target = monster->GetID();
        }
    Need(target != -1, "missing living authored Cinder Warden");
    State(actor, QuestId::HEART_OF_THE_ASH, QuestState::ACTIVE, 0);
    const int start = run.ticks;
    int damageTaken = 0, damageDealt = 0, foodUsed = 0;
    int minimumHealth = actor.GetCurrentHealth();
    const auto observe = [&]()
    {
        minimumHealth = std::min(minimumHealth, actor.GetCurrentHealth());
        for (const auto &event : run.world.GetMeleeCombatEvents())
        {
            if (event.defenderEntityID == id) damageTaken += event.actualDamageApplied;
            if (event.attackerEntityID == id && event.defenderEntityID == target)
                damageDealt += event.actualDamageApplied;
        }
        for (const auto &event : run.world.GetEntityDiedEvents())
            if (event.deadEntityID == target && event.killerEntityID == id) return true;
        return false;
    };
    const auto report = [&]()
    {
        std::cout << "warden_fight_phase_ticks=" << run.ticks - start
            << "\nwarden_damage_taken=" << damageTaken
            << "\nwarden_damage_dealt=" << damageDealt
            << "\nwarden_minimum_health=" << minimumHealth
            << "\nwarden_food_used=" << foodUsed << std::endl;
    };
    try
    {
        run.Submit(AttackCommand{id, target});
        bool defeated = observe();
        for (int bound = 0; !defeated; ++bound)
        {
            Need(bound < 8000, "Cinder Warden fight exceeded its bound");
            State(actor, QuestId::HEART_OF_THE_ASH, QuestState::ACTIVE, 0);
            const int missing = actor.GetMaximumHealth() - actor.GetCurrentHealth();
            ItemType food = ItemType::NONE;
            if (missing >= 12 && Amount(actor, ItemType::HEALING_TONIC) > 0)
                food = ItemType::HEALING_TONIC;
            else if (missing >= 5 && Amount(actor, ItemType::COOKED_MEAT) > 0)
                food = ItemType::COOKED_MEAT;
            if (food != ItemType::NONE)
            {
                const int before = Amount(actor, food);
                run.Submit(UseInventoryItemCommand{id, run.Slot(food)});
                Need(Amount(actor, food) == before - 1, "Warden food use mismatch");
                ++foodUsed;
            }
            else run.Step();
            defeated = observe();
        }
        Need(damageDealt > 0, "Warden death lacked observed player combat damage");
        State(actor, QuestId::HEART_OF_THE_ASH, QuestState::READY_TO_COMPLETE, 1);
    }
    catch (...)
    {
        // The last throwing tick may not have reached observe(); these are partial metrics.
        minimumHealth = std::min(minimumHealth, actor.GetCurrentHealth());
        std::cout << "warden_attempt_failed=1\n";
        report();
        throw;
    }
    report();
    std::cout << "warden_kills=1\n";
}

void ClaimHeart(const StarterWorldExport::Snapshot &snapshot,
    const std::filesystem::path &ready, const std::filesystem::path &claimed,
    bool alternate)
{
    World world(snapshot, 1337U, 7331U, 9001U);
    const auto load = world.LoadOrCreatePlayerFromFile(ready);
    Need(load.IsSuccess() && load.WasLoadedFromFile() && !load.UsedSpawnFallback(),
        "Heart READY checkpoint did not reload");
    auto &actor = Actor(world, load.GetPlayerEntityID());
    AuthoritativeReplay run{world, actor};
    const int id = actor.GetID();
    State(actor, QuestId::HEART_OF_THE_ASH, QuestState::READY_TO_COMPLETE, 1);
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::COMPLETED, 3);
    const int coins = Amount(actor, ItemType::COINS);
    const int steel = Amount(actor, ItemType::STEEL_BAR);
    const auto contactType = alternate ? NpcType::BRANN_DEEPWELL : NpcType::DEVELOPMENT_GUIDE;
    const auto otherType = alternate ? NpcType::DEVELOPMENT_GUIDE : NpcType::BRANN_DEEPWELL;
    const int contact = Npc(world, contactType);
    const auto session = run.Talk(contact);
    run.Submit(QuestCompleteCommand{id, contact, session, QuestId::HEART_OF_THE_ASH});
    State(actor, QuestId::HEART_OF_THE_ASH, QuestState::COMPLETED, 1);
    const int expectedCoins = coins + (alternate ? 0 : 75);
    const int expectedSteel = steel + (alternate ? 2 : 0);
    Need(Amount(actor, ItemType::COINS) == expectedCoins &&
        Amount(actor, ItemType::STEEL_BAR) == expectedSteel, "Heart reward mismatch");
    Reject(run, QuestCompleteCommand{id, contact, session, QuestId::HEART_OF_THE_ASH});
    Need(Amount(actor, ItemType::COINS) == expectedCoins &&
        Amount(actor, ItemType::STEEL_BAR) == expectedSteel, "Heart duplicate at same contact");
    run.Submit(DialogueCloseCommand{id, session});
    Need(world.SavePlayerToFile(id, claimed).IsSuccess(), "Heart claimed save failed");

    World restored(snapshot, 1337U, 7331U, 9001U);
    const auto reload = restored.LoadOrCreatePlayerFromFile(claimed);
    Need(reload.IsSuccess() && reload.WasLoadedFromFile() && !reload.UsedSpawnFallback(),
        "Heart claimed checkpoint did not reload");
    auto &saved = Actor(restored, reload.GetPlayerEntityID());
    AuthoritativeReplay next{restored, saved};
    State(saved, QuestId::TRACKS_IN_THE_ASH, QuestState::COMPLETED, 1);
    State(saved, QuestId::SHIELD_OR_SHELTER, QuestState::COMPLETED, 1);
    State(saved, QuestId::FANGS_AT_THE_GATE, QuestState::COMPLETED, 3);
    State(saved, QuestId::HEART_OF_THE_ASH, QuestState::COMPLETED, 1);
    Need(saved.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD) &&
        saved.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD), "Heart combat equipment lost");
    Need(Amount(saved, ItemType::COINS) == expectedCoins &&
        Amount(saved, ItemType::STEEL_BAR) == expectedSteel, "Heart reward lost on reload");
    const int other = Npc(restored, otherType);
    const auto otherSession = next.Talk(other);
    Reject(next, QuestCompleteCommand{saved.GetID(), other, otherSession, QuestId::HEART_OF_THE_ASH});
    Need(Amount(saved, ItemType::COINS) == expectedCoins &&
        Amount(saved, ItemType::STEEL_BAR) == expectedSteel, "Heart alternate duplicate after reload");
    next.Submit(DialogueCloseCommand{saved.GetID(), otherSession});
    std::cout << "heart_reward_contact=" << (alternate ? "Brann" : "Mara")
        << "\nheart_completed_after_reload=1\n";
}

void VerifyFangsReward(const StarterWorldExport::Snapshot &snapshot,
    const std::filesystem::path &ready, const std::filesystem::path &claimed,
    bool heart, std::optional<CombatStyle> wardenStyle, int targetTonics,
    std::optional<unsigned int> wardenSeed, bool largerOreBatch)
{
    World world(snapshot, 1337U, 7331U, 9001U);
    const auto load = world.LoadOrCreatePlayerFromFile(ready);
    Need(load.IsSuccess() && load.WasLoadedFromFile() && !load.UsedSpawnFallback(),
        "Fangs READY checkpoint did not reload");
    auto &actor = Actor(world, load.GetPlayerEntityID());
    AuthoritativeReplay run{world, actor};
    const int id = actor.GetID();
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::READY_TO_COMPLETE, 3);
    State(actor, QuestId::HEART_OF_THE_ASH, QuestState::UNAVAILABLE, 0);
    const int sera = Npc(world, NpcType::SERA_FLINT);
    const int meat = Amount(actor, ItemType::COOKED_MEAT);
    const auto session = run.Talk(sera);
    run.Submit(QuestCompleteCommand{id, sera, session, QuestId::FANGS_AT_THE_GATE});
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::COMPLETED, 3);
    State(actor, QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0);
    Need(Amount(actor, ItemType::COOKED_MEAT) == meat + 5, "Fangs reward mismatch");
    run.Submit(DialogueCloseCommand{id, session});
    Need(world.SavePlayerToFile(id, claimed).IsSuccess(), "Fangs claimed save failed");

    // Only the post-Fangs world changes its combat stream. Gathering, rewards,
    // the earned checkpoint and all preceding world seeds stay fixed.
    World restored(snapshot, wardenSeed.value_or(1337U), 7331U, 9001U);
    const auto reload = restored.LoadOrCreatePlayerFromFile(claimed);
    Need(reload.IsSuccess() && reload.WasLoadedFromFile() && !reload.UsedSpawnFallback(),
        "Fangs claimed checkpoint did not reload");
    auto &saved = Actor(restored, reload.GetPlayerEntityID());
    AuthoritativeReplay next{restored, saved};
    State(saved, QuestId::FANGS_AT_THE_GATE, QuestState::COMPLETED, 3);
    State(saved, QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0);
    Need(saved.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD) &&
        saved.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD), "combat gear lost on reload");
    const int savedSera = Npc(restored, NpcType::SERA_FLINT);
    const auto savedSession = next.Talk(savedSera);
    Reject(next, QuestCompleteCommand{saved.GetID(), savedSera, savedSession, QuestId::FANGS_AT_THE_GATE});
    Need(Amount(saved, ItemType::COOKED_MEAT) == meat + 5, "Fangs reward lost or duplicated");
    next.Submit(DialogueCloseCommand{saved.GetID(), savedSession});
    const int mara = Npc(restored, NpcType::DEVELOPMENT_GUIDE);
    const auto maraSession = next.Talk(mara);
    next.Submit(QuestAcceptCommand{saved.GetID(), mara, maraSession, QuestId::HEART_OF_THE_ASH});
    State(saved, QuestId::HEART_OF_THE_ASH, QuestState::ACTIVE, 0);
    next.Submit(DialogueCloseCommand{saved.GetID(), maraSession});
    std::cout << "heart_accepted_at_zero=1\n";
    if (heart)
    {
        if (wardenSeed)
            std::cout << "warden_combat_seed=" << *wardenSeed << std::endl;
        PrepareWarden(next, targetTonics, largerOreBatch);
        // Keep the existing --heart control unchanged. Explicit style arms
        // all issue the same ordinary command after identical preparation.
        if (wardenStyle)
        {
            next.Submit(SetCombatStyleCommand{saved.GetID(), *wardenStyle});
            Need(saved.GetCombatStyle() == *wardenStyle, "Warden style selection did not apply");
            const auto ratings = saved.GetCombatRatings();
            std::cout << "warden_style=" << (*wardenStyle == CombatStyle::ACCURATE ? "accurate" :
                *wardenStyle == CombatStyle::AGGRESSIVE ? "aggressive" : "defensive")
                << "\nwarden_attack_accuracy=" << ratings.attackAccuracy
                << "\nwarden_melee_strength=" << ratings.meleeStrength
                << "\nwarden_defence=" << ratings.defence << std::endl;
        }
        FightWarden(next);
        Visit(next, mara);
        State(saved, QuestId::HEART_OF_THE_ASH, QuestState::READY_TO_COMPLETE, 1);
        const auto prefix = claimed.stem().string();
        const auto heartReady = claimed.parent_path() / (prefix + "-heart-ready.save");
        Need(restored.SavePlayerToFile(saved.GetID(), heartReady).IsSuccess(), "Heart READY save failed");
        for (bool alternateReward : {false, true})
        {
            const auto rewardSave = claimed.parent_path() /
                (prefix + (alternateReward ? "-heart-brann.save" : "-heart-mara.save"));
            ClaimHeart(snapshot, heartReady, rewardSave, alternateReward);
        }
    }
}

void Continue(const StarterWorldExport::Snapshot &snapshot,
    const std::filesystem::path &completed, bool alternate, bool fangs, bool heart,
    std::optional<CombatStyle> wardenStyle, int targetTonics,
    std::optional<unsigned int> wardenSeed, bool largerOreBatch)
{
    World world(snapshot, 1337U, 7331U, 9001U);
    const auto load = world.LoadOrCreatePlayerFromFile(completed);
    Need(load.IsSuccess() && load.WasLoadedFromFile() && !load.UsedSpawnFallback(),
        "completed checkpoint did not reload at saved position");
    auto &actor = Actor(world, load.GetPlayerEntityID());
    AuthoritativeReplay run{world, actor};
    const int id = actor.GetID();
    State(actor, QuestId::SHIELD_OR_SHELTER, QuestState::COMPLETED, 1);
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::AVAILABLE, 0);
    const int coins = Amount(actor, ItemType::COINS);
    const int meat = Amount(actor, ItemType::COOKED_MEAT);
    Need(coins == (alternate ? 15 : 40) && meat == (alternate ? 3 : 0),
        "completed checkpoint reward totals mismatch");
    const int other = Npc(world, alternate ? NpcType::TORREN_ASH : NpcType::NESSA_THORNE);
    auto session = run.Talk(other);
    Reject(run, QuestCompleteCommand{id, other, session, QuestId::SHIELD_OR_SHELTER});
    Need(Amount(actor, ItemType::COINS) == coins && Amount(actor, ItemType::COOKED_MEAT) == meat,
        "other contact granted duplicate reward");
    run.Submit(DialogueCloseCommand{id, session});
    const int sera = Npc(world, NpcType::SERA_FLINT);
    session = run.Talk(sera);
    run.Submit(QuestAcceptCommand{id, sera, session, QuestId::FANGS_AT_THE_GATE});
    State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::ACTIVE, 0);
    run.Submit(DialogueCloseCommand{id, session});
    std::cout << "continue_ticks=" << run.ticks << '\n';
    if (fangs)
    {
        PrepareCombat(run);
        FightAshfangs(run);
        // Save at the reward contact, not next to a resetting monster spawn.
        Visit(run, sera);
        State(actor, QuestId::FANGS_AT_THE_GATE, QuestState::READY_TO_COMPLETE, 3);
        const auto prefix = alternate ? "nessa" : "torren";
        const auto ready = completed.parent_path() / (std::string(prefix) + "-fangs-ready.save");
        const auto claimed = completed.parent_path() / (std::string(prefix) + "-fangs-claimed.save");
        Need(world.SavePlayerToFile(id, ready).IsSuccess(), "Fangs ready save failed");
        VerifyFangsReward(snapshot, ready, claimed, heart, wardenStyle, targetTonics, wardenSeed, largerOreBatch);
    }
}
}

int main(int argc, char **argv) try
{
    const std::string mode = argc >= 4 ? argv[3] : "";
    std::optional<CombatStyle> wardenStyle;
    int targetTonics = 32;
    if (mode == "--heart-accurate") wardenStyle = CombatStyle::ACCURATE;
    if (mode == "--heart-aggressive") wardenStyle = CombatStyle::AGGRESSIVE;
    if (mode == "--heart-defensive") wardenStyle = CombatStyle::DEFENSIVE;
    if (mode == "--heart-aggressive-24" || mode == "--heart-aggressive-20")
    {
        wardenStyle = CombatStyle::AGGRESSIVE;
        targetTonics = mode == "--heart-aggressive-24" ? 24 : 20;
    }
    const bool heart = mode == "--heart" || wardenStyle.has_value();
    const bool fangs = heart || mode == "--fangs";
    const std::string route = argc >= 5 ? argv[4] : "";
    // Optional single-route diagnostics keep the other route observable after
    // a failed fight. The original three-mode acceptance always runs both.
    const bool largerOreBatch = argc == 7 && std::string(argv[6]) == "--ore-batch-18";
    if (!(argc == 3 || (argc == 4 && fangs) ||
        ((argc == 5 || argc == 6 || largerOreBatch) && wardenStyle.has_value() &&
            (route == "--torren" || route == "--nessa"))))
        throw std::runtime_error("usage: story-opening-probe WORLD NEW_SAVE_DIRECTORY [--fangs|--heart|--heart-accurate|--heart-aggressive|--heart-defensive|--heart-aggressive-24|--heart-aggressive-20] [--torren|--nessa (explicit style only) [WARDEN_COMBAT_SEED [--ore-batch-18]]]");
    const std::optional<unsigned int> wardenSeed = argc >= 6
        ? std::optional<unsigned int>{ParseWardenSeed(argv[5])} : std::nullopt;
    const auto snapshot = StarterWorldImport::LoadFile(argv[1]);
    const std::filesystem::path dir = argv[2];
    if (!std::filesystem::create_directory(dir))
        throw std::runtime_error("save directory already exists; use a new private directory");
    const auto ready = dir / "ready.save";
    Prepare(snapshot, ready);
    for (bool alternate : {false, true})
    {
        if ((route == "--torren" && alternate) || (route == "--nessa" && !alternate))
            continue;
        std::cout << "reward_contact=" << (alternate ? "Nessa" : "Torren") << '\n';
        const auto completed = dir / (alternate ? "nessa.save" : "torren.save");
        Claim(snapshot, ready, completed, alternate);
        Continue(snapshot, completed, alternate, fangs, heart, wardenStyle, targetTonics, wardenSeed, largerOreBatch);
    }
    std::cout << "checks_passed=" << checks << '\n';
    return 0;
}
catch (const std::exception &error)
{
    std::cerr << "story opening probe failed: " << error.what() << '\n';
    return 1;
}
