// Opt-in authored-map acceptance probe. Link against the pinned production core.
#include "Content/Import/StarterWorldRuntimeInput.h"
#include "NPC/NPC.h"
#include "Quest/QuestJournal.h"
#include "Tools/AuthoritativeReplay.h"
#include <array>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
int checks = 0;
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

void Continue(const StarterWorldExport::Snapshot &snapshot,
    const std::filesystem::path &completed, bool alternate)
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
}
}

int main(int argc, char **argv) try
{
    if (argc != 3) throw std::runtime_error("usage: story-opening-probe WORLD NEW_SAVE_DIRECTORY");
    const auto snapshot = StarterWorldImport::LoadFile(argv[1]);
    const std::filesystem::path dir = argv[2];
    if (!std::filesystem::create_directory(dir))
        throw std::runtime_error("save directory already exists; use a new private directory");
    const auto ready = dir / "ready.save";
    Prepare(snapshot, ready);
    for (bool alternate : {false, true})
    {
        std::cout << "reward_contact=" << (alternate ? "Nessa" : "Torren") << '\n';
        const auto completed = dir / (alternate ? "nessa.save" : "torren.save");
        Claim(snapshot, ready, completed, alternate);
        Continue(snapshot, completed, alternate);
    }
    std::cout << "checks_passed=" << checks << '\n';
    return 0;
}
catch (const std::exception &error)
{
    std::cerr << "story opening probe failed: " << error.what() << '\n';
    return 1;
}
