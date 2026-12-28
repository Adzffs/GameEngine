// Opt-in diagnostic only. Keep the original starter-to-Heart fixture unchanged.
#define ContinueEarnedStory ContinueEarnedStoryToHeart
#include "continuous-story.cpp"
#undef ContinueEarnedStory

#ifndef EMBERVALE_WARDEN_TARGET_TONICS
#define EMBERVALE_WARDEN_TARGET_TONICS 32
#endif

bool ContinueEarnedStory(AuthoritativeReplay &run, bool alternate)
{
    Need(ContinueEarnedStoryToHeart(run, alternate), "Heart acceptance failed");
    auto &world = run.world;
    auto &p = run.player;
    const int id = p.GetID();
    const int origin = run.ticks - world.GetCurrentTick();
    const int mara = Npc(world, NpcType::DEVELOPMENT_GUIDE);
    const auto mark = [&](const char *label)
    {
        Need(p.IsAlive() && p.GetTutorialState().IsCompleted() &&
            !p.GetTutorialState().IsSkipped() && run.ticks - world.GetCurrentTick() == origin,
            "continuous Warden tutorial/clock invariant broken");
        const auto &slots = p.GetInventory().GetSlots();
        std::cerr << label << "_ticks=" << run.ticks
            << " world=" << world.GetCurrentTick() << " hp=" << p.GetCurrentHealth()
            << " coins=" << Amount(p, ItemType::COINS)
            << " free=" << std::count_if(slots.begin(), slots.end(),
                [](const auto &slot){ return slot.IsEmpty(); }) << std::endl;
    };
    State(p, QuestId::HEART_OF_THE_ASH, QuestState::ACTIVE, 0);
    // Use the stock probe's conservative 32-tonic target, but fund it on the
    // continuous actor. Ore is nonstackable; never assume a fixed bag capacity.
    constexpr int targetTonics = EMBERVALE_WARDEN_TARGET_TONICS;
    static_assert(targetTonics >= 0 && targetTonics <= 32, "Warden tonic target outside diagnostic bounds");
    const int initialTonics = Amount(p, ItemType::HEALING_TONIC);
    const int needed = std::max(0, targetTonics - initialTonics);
    const int budget = needed * 20;
    const int prepStart = run.ticks;
    int sales = 0;
    if (Amount(p, ItemType::COINS) < budget)
    {
#ifdef EMBERVALE_WARDEN_SHIELD_FUNDING
        // Gather ordinary logs, then sell only newly crafted surplus shields.
        // Preserve the equipped shield and all pre-existing bag materials.
        run.Equip(ItemType::BRONZE_AXE);
        const std::array<ItemType, 9> shieldGrid{
            ItemType::WOODEN_PLANKS, ItemType::NONE, ItemType::WOODEN_PLANKS,
            ItemType::WOODEN_PLANKS, ItemType::WOODEN_PLANKS, ItemType::WOODEN_PLANKS,
            ItemType::NONE, ItemType::WOODEN_PLANKS, ItemType::NONE};
        std::array<ItemType, 9> plankGrid{};
        plankGrid[4] = ItemType::LOG;
        while (Amount(p, ItemType::COINS) < budget)
        {
            Need(sales < 64, "continuous Warden shield funding exceeded trip bound");
            const int coins = Amount(p, ItemType::COINS);
            const int logs = Amount(p, ItemType::LOG);
            const int planks = Amount(p, ItemType::WOODEN_PLANKS);
            const int shields = Amount(p, ItemType::WOODEN_SHIELD);
            const auto &slots = p.GetInventory().GetSlots();
            const int free = static_cast<int>(std::count_if(slots.begin(), slots.end(),
                [](const auto &slot){ return slot.IsEmpty(); }));
            const int shortfall = budget - coins;
            const int pairs = std::min({4, std::max(0, free - 1) / 3, (shortfall + 23) / 24});
            Need(pairs > 0, "no earned capacity for Warden shield funding");
            const int start = run.ticks;
            run.Gather(ResourceType::NORMAL_TREE, ItemType::LOG, logs + 3 * pairs);
            Need(Amount(p, ItemType::LOG) == logs + 3 * pairs, "shield funding log delta mismatch");
            const int gathered = run.ticks;
            run.OpenStation(Table(world));
            for (int i = 0; i < 3 * pairs; ++i) run.Craft(plankGrid);
            Need(Amount(p, ItemType::LOG) == logs &&
                Amount(p, ItemType::WOODEN_PLANKS) == planks + 12 * pairs,
                "shield funding plank delta mismatch");
            for (int i = 0; i < 2 * pairs; ++i) run.Craft(shieldGrid);
            run.Submit(CloseStationCommand{id});
            Need(Amount(p, ItemType::WOODEN_PLANKS) == planks &&
                Amount(p, ItemType::WOODEN_SHIELD) == shields + 2 * pairs &&
                p.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD),
                "shield funding craft delta mismatch");
            const int crafted = run.ticks;
            const auto shop = run.OpenShop(mara);
            Need(Amount(p, ItemType::COINS) == coins, "unexpected coins before shield sale");
            run.Submit(ShopSellCommand{id, shop, ItemType::WOODEN_SHIELD, 2 * pairs});
            Need(Amount(p, ItemType::COINS) == coins + 24 * pairs &&
                Amount(p, ItemType::WOODEN_SHIELD) == shields &&
                p.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD),
                "shield funding sale mismatch");
            run.Submit(ShopCloseCommand{id, shop});
            ++sales;
            std::cerr << "shield_funding_batch=" << sales << " pairs=" << pairs
                << " gather_ticks=" << gathered - start << " craft_ticks=" << crafted - gathered
                << " sale_ticks=" << run.ticks - crafted << std::endl;
        }
#else
        run.Equip(ItemType::BRONZE_PICKAXE);
        while (Amount(p, ItemType::COINS) < budget)
        {
            Need(sales < 64, "continuous Warden funding exceeded trip bound");
            const int coins = Amount(p, ItemType::COINS);
            const int held = Amount(p, ItemType::COPPER_ORE);
            const auto &slots = p.GetInventory().GetSlots();
            const int free = static_cast<int>(std::count_if(slots.begin(), slots.end(),
                [](const auto &slot){ return slot.IsEmpty(); }));
            const int quantity = std::min({10, free + held, (budget - coins + 1) / 2});
            Need(quantity > 0, "no earned capacity for Warden ore funding");
            run.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, quantity);
            const auto shop = run.OpenShop(mara);
            const int ore = Amount(p, ItemType::COPPER_ORE);
            run.Submit(ShopSellCommand{id, shop, ItemType::COPPER_ORE, quantity});
            Need(Amount(p, ItemType::COINS) == coins + 2 * quantity &&
                Amount(p, ItemType::COPPER_ORE) == ore - quantity, "Warden funding sale mismatch");
            run.Submit(ShopCloseCommand{id, shop});
            ++sales;
        }
#endif
    }
    if (needed > 0)
    {
        const auto shop = run.OpenShop(mara);
        const int coins = Amount(p, ItemType::COINS);
        run.Submit(ShopBuyCommand{id, shop, ItemType::HEALING_TONIC, needed});
        Need(Amount(p, ItemType::COINS) == coins - budget &&
            Amount(p, ItemType::HEALING_TONIC) == initialTonics + needed,
            "continuous Warden tonic purchase mismatch");
        run.Submit(ShopCloseCommand{id, shop});
    }
    if (!p.GetEquipment().IsEquipped(ItemType::BRONZE_SWORD))
        run.Equip(ItemType::BRONZE_SWORD);
    Need(p.GetEquipment().IsEquipped(ItemType::WOODEN_SHIELD), "Warden shield missing");
    run.Submit(SetCombatStyleCommand{id, CombatStyle::AGGRESSIVE});
    Need(p.GetCombatStyle() == CombatStyle::AGGRESSIVE, "Warden style did not apply");
#ifdef EMBERVALE_WARDEN_SHIELD_FUNDING
    std::cerr << "continuous_warden_funding=shields" << std::endl;
#endif
    std::cerr << "continuous_warden_target_tonics=" << targetTonics << '\n';
    std::cerr << "continuous_warden_sales=" << sales
        << " continuous_warden_prep_ticks=" << run.ticks - prepStart
        << " continuous_warden_tonics_purchased=" << needed << std::endl;
    const int tonicsBeforeFight = Amount(p, ItemType::HEALING_TONIC);
    const int meatBeforeFight = Amount(p, ItemType::COOKED_MEAT);
    const int steelBeforeFight = Amount(p, ItemType::STEEL_BAR);
    mark("warden_prepared");
    FightWarden(run);
    // Snapshot before the separate quest reward, without spending a tick.
    std::cerr << "continuous_warden_supplies=tonics_before:" << tonicsBeforeFight
        << " meat_before:" << meatBeforeFight
        << " tonics_after:" << Amount(p, ItemType::HEALING_TONIC)
        << " meat_after:" << Amount(p, ItemType::COOKED_MEAT) << std::endl;
    mark("warden_defeated");

    // One reward contact per fresh journey; the disconnected probe covers
    // all four shield/Heart combinations and post-reload alternate rejection.
    const int contact = alternate ? Npc(world, NpcType::BRANN_DEEPWELL) : mara;
    const int coins = Amount(p, ItemType::COINS);
    const int steel = Amount(p, ItemType::STEEL_BAR);
    const auto session = run.Talk(contact);
    run.Submit(QuestCompleteCommand{id, contact, session, QuestId::HEART_OF_THE_ASH});
    State(p, QuestId::HEART_OF_THE_ASH, QuestState::COMPLETED, 1);
    const int expectedCoins = coins + (alternate ? 0 : 75);
    const int expectedSteel = steel + (alternate ? 2 : 0);
    const auto checkReward = [&]()
    {
        Need(Amount(p, ItemType::COINS) == expectedCoins &&
            Amount(p, ItemType::STEEL_BAR) == expectedSteel, "continuous Heart reward mismatch");
    };
    checkReward();
    const int steelAfterClaim = Amount(p, ItemType::STEEL_BAR);
    Reject(run, QuestCompleteCommand{id, contact, session, QuestId::HEART_OF_THE_ASH});
    checkReward();
    const int steelAfterDuplicate = Amount(p, ItemType::STEEL_BAR);
    run.Submit(DialogueCloseCommand{id, session});
    State(p, QuestId::FANGS_AT_THE_GATE, QuestState::COMPLETED, 3);
    std::cerr << "continuous_heart_steel=before_fight:" << steelBeforeFight
        << " before_claim:" << steel
        << " after_claim:" << steelAfterClaim
        << " after_duplicate:" << steelAfterDuplicate << std::endl;
    std::cerr << "continuous_heart_reward_contact=" << (alternate ? "Brann" : "Mara") << std::endl;
    mark("heart_claimed");
    return true;
}
