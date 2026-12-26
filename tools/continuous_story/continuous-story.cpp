#define main disconnected_story_main
#include "pinned-story.cpp"
#undef main

#ifdef EMBERVALE_NESSA_CAPACITY_PROBE
#include <algorithm>
constexpr int CapacityFundingBatch(int remaining, int empty, int held)
{
    if (remaining <= 0 || remaining > 30 || empty < 0 || held < 0 ||
        empty > 28 || held > 28 || empty + held > 28)
        return 0;
    return std::min(remaining, empty + held);
}
static_assert(CapacityFundingBatch(30, 11, 2) == 13);
static_assert(CapacityFundingBatch(4, 13, 0) == 4);
static_assert(CapacityFundingBatch(30, 0, 2) == 2);
static_assert(CapacityFundingBatch(30, 0, 0) == 0);
static_assert(CapacityFundingBatch(30, 28, 1) == 0);
#endif

bool ContinueEarnedStory(AuthoritativeReplay &run, bool alternate)
{
    auto &world = run.world;
    auto &p = run.player;
    const int id = p.GetID();
    const int mara = Npc(world, NpcType::DEVELOPMENT_GUIDE);
    const int sera = Npc(world, NpcType::SERA_FLINT);
    const int torren = Npc(world, NpcType::TORREN_ASH);
    const int contact = alternate ? Npc(world, NpcType::NESSA_THORNE) : torren;
    const int origin = run.ticks - world.GetCurrentTick();
    const auto mark = [&](const char *label)
    {
        Need(p.IsAlive() && p.GetTutorialState().IsCompleted() &&
            !p.GetTutorialState().IsSkipped() && run.ticks - world.GetCurrentTick() == origin,
            "live tutorial/clock invariant broken");
        const auto &slots = p.GetInventory().GetSlots();
        std::cerr << label << "_ticks=" << run.ticks
            << " world=" << world.GetCurrentTick() << " hp=" << p.GetCurrentHealth()
            << " coins=" << Amount(p, ItemType::COINS)
            << " free=" << std::count_if(slots.begin(), slots.end(), [](const auto &q){return q.IsEmpty();})
            << std::endl;
    };
    const auto close = [&](auto session){ run.Submit(DialogueCloseCommand{id, session}); };
    const auto accept = [&](int npc, QuestId quest)
    {
        auto s = run.Talk(npc);
        run.Submit(QuestAcceptCommand{id, npc, s, quest});
        State(p, quest, QuestState::ACTIVE, 0);
        close(s);
    };
    const auto claim = [&](int npc, QuestId quest, ItemType reward, int quantity, int progress)
    {
        auto s = run.Talk(npc);
        const int prior = Amount(p, reward);
        run.Submit(QuestCompleteCommand{id, npc, s, quest});
        State(p, quest, QuestState::COMPLETED, progress);
        Need(Amount(p, reward) == prior + quantity, "earned reward delta mismatch");
        close(s);
    };
#ifdef EMBERVALE_NESSA_CAPACITY_PROBE
    Need(alternate, "capacity probe requires Nessa route");
    std::cerr << "continuous_route=NessaCapacity" << std::endl;
#else
    std::cerr << "continuous_route=" << (alternate ? "Nessa" : "Torren") << std::endl;
#endif
    mark("tutorial_completed");
    Need(p.GetQuestJournal().TryGet(QuestId::GATHERING_BASICS)->state == QuestState::COMPLETED &&
        p.GetQuestJournal().TryGet(QuestId::MINING_BASICS)->state == QuestState::COMPLETED &&
        p.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD) &&
        Amount(p, ItemType::WOODEN_SHIELD) == 0, "expected earned starter sword without shield");
    accept(mara, QuestId::TRACKS_IN_THE_ASH);
    Visit(run, sera);
    State(p, QuestId::TRACKS_IN_THE_ASH, QuestState::READY_TO_COMPLETE, 1);
    claim(mara, QuestId::TRACKS_IN_THE_ASH, ItemType::COINS, 15, 1);
    mark("tracks_claimed");
    accept(torren, QuestId::SHIELD_OR_SHELTER);
    if (Amount(p, ItemType::WOODEN_PLANKS) < 6)
    {
        run.Equip(ItemType::BRONZE_AXE);
        run.Gather(ResourceType::NORMAL_TREE, ItemType::LOG, 2);
    }
    run.OpenStation(Table(world));
    std::array<ItemType, 9> plank{};
    plank[4] = ItemType::LOG;
    while (Amount(p, ItemType::WOODEN_PLANKS) < 6) run.Craft(plank);
    const std::array<ItemType, 9> shield{
        ItemType::WOODEN_PLANKS, ItemType::NONE, ItemType::WOODEN_PLANKS,
        ItemType::WOODEN_PLANKS, ItemType::WOODEN_PLANKS, ItemType::WOODEN_PLANKS,
        ItemType::NONE, ItemType::WOODEN_PLANKS, ItemType::NONE};
    run.Craft(shield);
    run.Submit(CloseStationCommand{id});
    State(p, QuestId::SHIELD_OR_SHELTER, QuestState::READY_TO_COMPLETE, 1);
    claim(contact, QuestId::SHIELD_OR_SHELTER,
        alternate ? ItemType::COOKED_MEAT : ItemType::COINS, alternate ? 3 : 25, 1);
    Need(Amount(p, ItemType::WOODEN_SHIELD) == 1, "claim must retain new shield");
    mark("shield_claimed");
    accept(sera, QuestId::FANGS_AT_THE_GATE);
    mark("fangs_accepted");

    run.Equip(ItemType::WOODEN_SHIELD);
    const int tonics = 4, budget = tonics * 20;
#ifdef EMBERVALE_NESSA_CAPACITY_PROBE
    Need(Amount(p, ItemType::COINS) == 35 && Amount(p, ItemType::COOKED_MEAT) == 3,
         "capacity probe requires original earned purse and meat");
    run.Equip(ItemType::BRONZE_PICKAXE);
    int sold = 0;
    for (int batch = 0; sold < 30; ++batch)
    {
        Need(batch < 30, "capacity probe funding exceeded bound");
        const auto &slots = p.GetInventory().GetSlots();
        const int empty = std::count_if(slots.begin(), slots.end(), [](const auto &q){return q.IsEmpty();});
        const int held = Amount(p, ItemType::COPPER_ORE);
        const int amount = CapacityFundingBatch(30 - sold, empty, held);
        Need(amount > 0, "no earned bag capacity for funding");
        const int start = run.ticks;
        run.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, amount);
        const int gathered = run.ticks;
        auto s = run.OpenShop(mara);
        const int opened = run.ticks;
        const int pre = Amount(p, ItemType::COINS);
        const int ore = Amount(p, ItemType::COPPER_ORE);
        run.Submit(ShopSellCommand{id, s, ItemType::COPPER_ORE, amount});
        Need(Amount(p, ItemType::COINS) == pre + 2 * amount &&
             Amount(p, ItemType::COPPER_ORE) == ore - amount, "capacity probe sale delta changed");
        run.Submit(ShopCloseCommand{id, s});
        sold += amount;
        std::cerr << "capacity_batch=" << amount << " empty=" << empty << " held=" << held
                  << " sold_total=" << sold << " gather_ticks=" << gathered - start
                  << " approach_ticks=" << opened - gathered << " sale_close_ticks=" << run.ticks - opened
                  << std::endl;
    }
    Need(sold == 30 && Amount(p, ItemType::COINS) == 95 &&
         Amount(p, ItemType::COOKED_MEAT) == 3, "capacity probe changed matched budget");
#else
    if (Amount(p, ItemType::COINS) < budget)
    {
        run.Equip(ItemType::BRONZE_PICKAXE);
        for (int batch = 0; Amount(p, ItemType::COINS) < budget; ++batch)
        {
            Need(batch < 8, "Fangs funding exceeded bound");
            run.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, 10);
            auto s = run.OpenShop(mara);
            const int pre = Amount(p, ItemType::COINS);
            run.Submit(ShopSellCommand{id, s, ItemType::COPPER_ORE, 10});
            Need(Amount(p, ItemType::COINS) == pre + 20, "Fangs ore sale value changed");
            run.Submit(ShopCloseCommand{id, s});
        }
    }
#endif
    const auto shop = run.OpenShop(mara);
    const int preCoins = Amount(p, ItemType::COINS);
    const int preTonics = Amount(p, ItemType::HEALING_TONIC);
    run.Submit(ShopBuyCommand{id, shop, ItemType::HEALING_TONIC, tonics});
    Need(Amount(p, ItemType::COINS) == preCoins - budget &&
         Amount(p, ItemType::HEALING_TONIC) == preTonics + tonics,
         "Fangs prep tonic purchase changed");
    run.Submit(ShopCloseCommand{id, shop});
    if (!p.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD))
        run.Equip(ItemType::BRONZE_SWORD);
    Need(p.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD) &&
        p.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD), "Fangs gear not equipped");
    mark("fangs_prepared");
    FightAshfangs(run);
    mark("fangs_killed");
    claim(sera, QuestId::FANGS_AT_THE_GATE, ItemType::COOKED_MEAT, 5, 3);
    State(p, QuestId::HEART_OF_THE_ASH, QuestState::AVAILABLE, 0);
    mark("heart_unlocked");
    accept(mara, QuestId::HEART_OF_THE_ASH);
    mark("heart_accepted");
    return true;
}
