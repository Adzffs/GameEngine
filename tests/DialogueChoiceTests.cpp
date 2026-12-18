#include "TestSupport.h"
#include "../src/Content/ContentValidator.h"
#include "../src/Dialogue/DialogueDefinitionDatabase.h"
#include "../src/Player/Player.h"
#include "../src/World/World.h"

#include "../src/Tools/AuthoritativeReplay.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <system_error>
#include <type_traits>

static_assert(std::is_same_v<decltype(DialogueChooseCommand::actorEntityID), int>);
static_assert(std::is_same_v<decltype(DialogueChooseCommand::sessionId), DialogueSessionId>);
static_assert(std::is_same_v<decltype(DialogueChooseCommand::choiceId), DialogueChoiceId>);
static_assert(!std::is_pointer_v<decltype(DialogueEventChoice::text)>);

namespace
{
    Player *CreateAdjacentPlayer(World &world)
    {
        Player *player = dynamic_cast<Player *>(world.GetEntityByID(world.CreatePlayer()));
        player->GetPosition().SetPosition(2, 3);
        return player;
    }

    DialogueSessionId ReachPrompt(World &world, Player &player)
    {
        world.EnqueueCommand(NpcInteractionCommand{
            player.GetID(), 1, NpcInteractionType::TALK});
        world.Update();
        const DialogueSessionId session = world.GetNpcTalkEvents()[0].sessionId;
        world.EnqueueCommand(DialogueContinueCommand{player.GetID(), session});
        world.Update();
        world.EnqueueCommand(DialogueContinueCommand{player.GetID(), session});
        world.Update();
        return session;
    }
    // Arrange a legacy stranded save once; all recovery and gathering afterwards
    // uses the ordinary server command queue and real player save files.
    void CheckLoanerRecoveryAcrossReload(TestContext &test)
    {
        std::filesystem::path directory;
        for (int suffix = 0; suffix < 100; ++suffix)
        {
            const auto candidate = std::filesystem::temp_directory_path() /
                ("embervale_loaner_recovery_" + std::to_string(suffix));
            if (std::filesystem::create_directory(candidate))
            {
                directory = candidate;
                break;
            }
        }
        test.Expect(!directory.empty(), "Reserve disposable loaner save directory");
        if (directory.empty()) return;
        struct Cleanup
        {
            std::filesystem::path path;
            ~Cleanup() { std::error_code error; std::filesystem::remove_all(path, error); }
        } cleanup{directory};

        try
        {
            const auto legacyPath = directory / "stranded.save";
            const auto loanPath = directory / "loaned.save";
            const auto gatheredPath = directory / "gathered.save";
            {
                World world(71U, 72U, 73U);
                auto *player = dynamic_cast<Player *>(world.GetEntityByID(
                    world.CreatePlayer(PlayerInitializationMode::FRESH_START)));
                if (!player) throw std::runtime_error("missing legacy fixture actor");
                player->GetPosition().SetPosition(2, 3);
                player->GetInventory() = Inventory{};
                if (!world.SavePlayerToFile(player->GetID(), legacyPath).IsSuccess())
                    throw std::runtime_error("could not save stranded fixture");
            }

            {
                World world(71U, 72U, 73U);
                const auto load = world.LoadOrCreatePlayerFromFile(legacyPath);
                auto *player = dynamic_cast<Player *>(world.GetEntityByID(load.GetPlayerEntityID()));
                if (!load.IsSuccess() || !load.WasLoadedFromFile() || !player)
                    throw std::runtime_error("could not load stranded fixture");
                AuthoritativeReplay replay{world, *player};
                const auto session = replay.Talk(1);
                replay.Submit(DialogueContinueCommand{player->GetID(), session});
                replay.Submit(DialogueContinueCommand{player->GetID(), session});
                replay.Submit(DialogueChooseCommand{player->GetID(), session,
                    DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS});
                if (player->GetInventory().GetItemAmount(ItemType::LOANED_AXE) != 1 ||
                    player->GetInventory().GetItemAmount(ItemType::LOANED_PICKAXE) != 1)
                    throw std::runtime_error("stranded save did not receive exactly one of each loaner");
                test.ExpectEqual(player->GetInventory().GetItemAmount(ItemType::COINS), 0,
                    "Loan grant does not create currency");
                if (!world.SavePlayerToFile(player->GetID(), loanPath).IsSuccess())
                    throw std::runtime_error("could not save issued loaners");
            }

            {
                World world(71U, 72U, 73U);
                const auto load = world.LoadOrCreatePlayerFromFile(loanPath);
                auto *player = dynamic_cast<Player *>(world.GetEntityByID(load.GetPlayerEntityID()));
                if (!load.IsSuccess() || !load.WasLoadedFromFile() || !player)
                    throw std::runtime_error("could not reload issued loaners");
                AuthoritativeReplay replay{world, *player};
                const auto groundCount = world.GetGroundItems().size();
                for (const auto item : {ItemType::LOANED_AXE, ItemType::LOANED_PICKAXE})
                {
                    const int slot = replay.Slot(item);
                    world.EnqueueCommand(DropInventoryItemCommand{player->GetID(), slot, 1});
                    replay.Step();
                    test.ExpectEqual(player->GetInventory().GetItemAmount(item), 1,
                        "Reloaded loaner cannot be dropped");
                }
                test.ExpectEqual(world.GetGroundItems().size(), groundCount,
                    "Rejected loaner drops create no ground items");

                const auto shop = replay.OpenShop(1);
                for (const auto item : {ItemType::LOANED_AXE, ItemType::LOANED_PICKAXE})
                {
                    world.EnqueueCommand(ShopSellCommand{player->GetID(), shop, item, 1});
                    replay.Step();
                    test.ExpectEqual(player->GetInventory().GetItemAmount(item), 1,
                        "Reloaded loaner cannot be sold");
                }
                test.ExpectEqual(player->GetInventory().GetItemAmount(ItemType::COINS), 0,
                    "Rejected loaner sales produce no currency");
                replay.Submit(ShopCloseCommand{player->GetID(), shop});

                const auto woodXP = player->GetSkills().GetSkill(SkillType::WOODCUTTING).GetXP();
                const auto mineXP = player->GetSkills().GetSkill(SkillType::MINING).GetXP();
                replay.Equip(ItemType::LOANED_AXE);
                replay.Gather(ResourceType::NORMAL_TREE, ItemType::LOG, 1);
                test.Expect(player->GetSkills().GetSkill(SkillType::WOODCUTTING).GetXP() > woodXP,
                    "Reloaded loaned axe earns actual gathering XP");
                replay.Equip(ItemType::LOANED_PICKAXE);
                replay.Gather(ResourceType::COPPER_ROCK, ItemType::COPPER_ORE, 1);
                test.Expect(player->GetSkills().GetSkill(SkillType::MINING).GetXP() > mineXP,
                    "Reloaded loaned pickaxe earns actual mining XP");
                test.ExpectEqual(player->GetInventory().GetItemAmount(ItemType::COINS), 0,
                    "Gathering with loaners creates no direct currency");
                if (!world.SavePlayerToFile(player->GetID(), gatheredPath).IsSuccess())
                    throw std::runtime_error("could not save recovered gathering progress");
            }

            World world(71U, 72U, 73U);
            const auto load = world.LoadOrCreatePlayerFromFile(gatheredPath);
            auto *player = dynamic_cast<Player *>(world.GetEntityByID(load.GetPlayerEntityID()));
            if (!load.IsSuccess() || !load.WasLoadedFromFile() || !player)
                throw std::runtime_error("could not reload recovered gathering progress");
            test.Expect(player->GetInventory().GetItemAmount(ItemType::LOG) >= 1 &&
                player->GetInventory().GetItemAmount(ItemType::COPPER_ORE) >= 1,
                "Gathered resources survive another reload");
            for (const auto item : {ItemType::LOANED_AXE, ItemType::LOANED_PICKAXE})
                test.ExpectEqual(player->GetInventory().GetItemAmount(item) +
                    (player->GetEquipment().IsEquipped(item) ? 1 : 0), 1,
                    "Loaner identity and quantity survive gathering and reload");
            test.ExpectEqual(player->GetInventory().GetItemAmount(ItemType::COINS), 0,
                "No loaner cash-out across save checkpoints");
        }
        catch (const std::exception &error)
        {
            test.Expect(false, std::string("Loaner recovery journey: ") + error.what());
        }
    }

    // Position and lethal damage are fixture controls; every grant is a command.
    void CheckLoanerReissueAfterExpiry(TestContext &test)
    {
        try
        {
            World world(71U, 72U, 73U);
            const int id = world.CreatePlayer(PlayerInitializationMode::FRESH_START);
            auto *player = dynamic_cast<Player *>(world.GetEntityByID(id));
            if (!player) throw std::runtime_error("missing reissue fixture actor");
            auto &bag = player->GetInventory();
            bag = Inventory{};
            player->GetTutorialState().Skip();
            AuthoritativeReplay replay{world, *player};

            const auto prompt = [&](bool expected)
            {
                player->GetPosition().SetPosition(2, 3);
                const auto session = replay.Talk(1);
                replay.Submit(DialogueContinueCommand{id, session});
                replay.Submit(DialogueContinueCommand{id, session});
                const auto &events = world.GetNpcTalkEvents();
                if (events.empty() || events.back().sessionId != session ||
                    events.back().nodeId != DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT)
                    throw std::runtime_error("missing emergency topic prompt");
                const auto &choices = events.back().choices;
                test.Expect(std::any_of(choices.begin(), choices.end(), [](const auto &choice)
                    { return choice.id == DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS; })
                    == expected, "Loaner option reflects current recovery ownership");
                return session;
            };
            const auto request = [&](DialogueSessionId session)
            {
                world.EnqueueCommand(DialogueChooseCommand{id, session,
                    DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS});
                world.Update();
            };
            const auto expectBag = [&](int count)
            {
                test.ExpectEqual(bag.GetItemAmount(ItemType::LOANED_AXE), count,
                    "Expected loaned axe quantity");
                test.ExpectEqual(bag.GetItemAmount(ItemType::LOANED_PICKAXE), count,
                    "Expected loaned pickaxe quantity");
                test.ExpectEqual(bag.GetItemAmount(ItemType::COINS), 0,
                    "Death and reissue do not create currency");
            };

            request(prompt(true));
            expectBag(1);
            for (int cycle = 0; cycle < 2; ++cycle)
            {
                // Both loaners remain bagged so ordinary post-tutorial loss applies.
                player->GetPosition().SetPosition(10, 10);
                player->ApplyDamage(100000);
                world.Update();
                expectBag(0);
                test.Expect(!player->IsAlive(), "Lethal fixture reaches death state");
                for (int tick = 0; tick < 4; ++tick) world.Update();
                if (!player->IsAlive()) throw std::runtime_error("fixture did not respawn");
                const auto *pile = world.GetPlayerRecoveryPile(id);
                if (!pile) throw std::runtime_error("missing loaner recovery pile");
                const int expiry = pile->expiryTick;
                const auto expectPile = [&]()
                {
                    const auto *current = world.GetPlayerRecoveryPile(id);
                    if (!current) throw std::runtime_error("loaner pile disappeared early");
                    int axes = 0, picks = 0;
                    for (const auto &entry : current->items)
                    {
                        if (entry.itemType == ItemType::LOANED_AXE) axes += entry.quantity;
                        if (entry.itemType == ItemType::LOANED_PICKAXE) picks += entry.quantity;
                    }
                    test.ExpectEqual(axes, 1, "Live pile holds exactly one loaned axe");
                    test.ExpectEqual(picks, 1, "Live pile holds exactly one loaned pickaxe");
                    test.ExpectEqual(current->expiryTick, expiry, "Request does not extend pile expiry");
                };
                expectPile();

                // Even a submitted choice ID while the topic is hidden cannot create a duplicate.
                request(prompt(false));
                expectBag(0);
                expectPile();
                if (world.GetCurrentTick() >= expiry)
                    throw std::runtime_error("fixture reached expiry before live-pile check");
                while (world.GetCurrentTick() < expiry) world.Update();
                test.Expect(world.GetPlayerRecoveryPile(id) == nullptr,
                    "Expired loaner pile is removed");
                expectBag(0);

                request(prompt(true));
                expectBag(1);
                request(prompt(false));
                expectBag(1);
                test.Expect(world.GetPlayerRecoveryPile(id) == nullptr,
                    "Replacement does not recreate the expired pile");
            }
        }
        catch (const std::exception &error)
        {
            test.Expect(false, std::string("Loaner expiry and reissue: ") + error.what());
        }
    }

}

int main()
{
    TestContext test;
    CheckLoanerRecoveryAcrossReload(test);
    CheckLoanerReissueAfterExpiry(test);
    const DialogueDefinition *authored = DialogueDefinitionDatabase::TryGet(
        DialogueId::DEVELOPMENT_GUIDE_INTRO);
    const DialogueNodeDefinition *prompt = DialogueDefinitionDatabase::TryGetNode(
        DialogueId::DEVELOPMENT_GUIDE_INTRO,
        DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT);
    test.Expect(authored != nullptr && prompt != nullptr, "Authored choice graph resolves");
    test.Expect(DialogueDefinitionDatabase::TryGetChoice(
                    DialogueId::DEVELOPMENT_GUIDE_INTRO,
                    DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT,
                    DialogueChoiceId::NONE) == nullptr,
                "NONE choice fails safely");
    test.Expect(DialogueDefinitionDatabase::TryGetChoice(
                    DialogueId::DEVELOPMENT_GUIDE_INTRO,
                    DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT,
                    static_cast<DialogueChoiceId>(999)) == nullptr,
                "Unknown choice fails safely");
    if (prompt != nullptr)
    {
        test.ExpectEqual(prompt->choices.size(), std::size_t{3}, "Prompt has three authored choices");
        test.Expect(prompt->choices[0].text == "Tell me about gathering." &&
                        prompt->choices[0].destinationNodeId ==
                            DialogueNodeId::DEVELOPMENT_GUIDE_GATHERING_RESPONSE,
                    "Gathering choice has exact content and destination");
        test.Expect(prompt->choices[1].text == "Tell me about combat." &&
                        prompt->choices[1].destinationNodeId ==
                            DialogueNodeId::DEVELOPMENT_GUIDE_COMBAT_RESPONSE,
                    "Combat choice has exact content and destination");
    }

    if (authored != nullptr)
    {
        DialogueDefinition duplicate = *authored;
        duplicate.nodes[2].choices[1].id = duplicate.nodes[2].choices[0].id;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(duplicate).IsValid(),
                    "Duplicate choice IDs are rejected");
        DialogueDefinition empty = *authored;
        empty.nodes[2].choices[0].text.clear();
        test.Expect(!ContentValidator::ValidateDialogueDefinition(empty).IsValid(),
                    "Empty choice text is rejected");
        DialogueDefinition missing = *authored;
        missing.nodes[2].choices[0].destinationNodeId = static_cast<DialogueNodeId>(999);
        test.Expect(!ContentValidator::ValidateDialogueDefinition(missing).IsValid(),
                    "Unknown choice destination is rejected");
        DialogueDefinition badContinue = *authored;
        badContinue.nodes[0].choices = prompt->choices;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(badContinue).IsValid(),
                    "Continue node with choices is rejected");
        DialogueDefinition shortChoice = *authored;
        shortChoice.nodes[2].choices.resize(1);
        test.Expect(!ContentValidator::ValidateDialogueDefinition(shortChoice).IsValid(),
                    "Choice node with fewer than two choices is rejected");
        DialogueDefinition badTerminal = *authored;
        badTerminal.nodes.back().choices = prompt->choices;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(badTerminal).IsValid(),
                    "Terminal node with choices is rejected");
        DialogueDefinition unknownKind = *authored;
        unknownKind.nodes[0].kind = static_cast<DialogueNodeKind>(999);
        test.Expect(!ContentValidator::ValidateDialogueDefinition(unknownKind).IsValid(),
                    "Unknown node kind is rejected");
        DialogueDefinition continueWithoutSuccessor = *authored;
        continueWithoutSuccessor.nodes[0].nextNodeId.reset();
        test.Expect(!ContentValidator::ValidateDialogueDefinition(
                        continueWithoutSuccessor).IsValid(),
                    "Continue node without successor is rejected");
        DialogueDefinition choiceWithSuccessor = *authored;
        choiceWithSuccessor.nodes[2].nextNodeId = DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(choiceWithSuccessor).IsValid(),
                    "Choice node with automatic successor is rejected");
        DialogueDefinition zeroChoices = *authored;
        zeroChoices.nodes[2].choices.clear();
        test.Expect(!ContentValidator::ValidateDialogueDefinition(zeroChoices).IsValid(),
                    "Choice node with zero choices is rejected");
        DialogueDefinition noneChoice = *authored;
        noneChoice.nodes[2].choices[0].id = DialogueChoiceId::NONE;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(noneChoice).IsValid(),
                    "NONE choice ID is rejected by validation");
        DialogueDefinition unknownChoice = *authored;
        unknownChoice.nodes[2].choices[0].id = static_cast<DialogueChoiceId>(999);
        test.Expect(!ContentValidator::ValidateDialogueDefinition(unknownChoice).IsValid(),
                    "Unknown choice ID is rejected by validation");
        DialogueDefinition terminalWithSuccessor = *authored;
        terminalWithSuccessor.nodes.back().nextNodeId =
            DialogueNodeId::DEVELOPMENT_GUIDE_WELCOME;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(
                        terminalWithSuccessor).IsValid(),
                    "Terminal node with successor is rejected");
        DialogueDefinition branchCycle = *authored;
        branchCycle.nodes[4].nextNodeId =
            DialogueNodeId::DEVELOPMENT_GUIDE_COMBAT_RESPONSE;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(branchCycle).IsValid(),
                    "Cycle in only the combat branch rejects the whole graph");
        DialogueDefinition unreachableBranch = *authored;
        unreachableBranch.nodes[2].choices[1].destinationNodeId =
            DialogueNodeId::DEVELOPMENT_GUIDE_GATHERING_RESPONSE;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(unreachableBranch).IsValid(),
                    "Unreachable authored branch node is rejected");
        DialogueDefinition cycleAfterReconvergence = *authored;
        cycleAfterReconvergence.nodes.back().kind = DialogueNodeKind::CONTINUE;
        cycleAfterReconvergence.nodes.back().nextNodeId =
            DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(
                        cycleAfterReconvergence).IsValid(),
                    "Cycle after branch reconvergence is rejected");
        DialogueDefinition brokenCombatPath = *authored;
        brokenCombatPath.nodes[4].nextNodeId.reset();
        test.Expect(!ContentValidator::ValidateDialogueDefinition(brokenCombatPath).IsValid(),
                    "One branch without a terminal path rejects the whole graph");
    }

    {
        World world;
        Player *stranded = CreateAdjacentPlayer(world);
        stranded->GetInventory() = Inventory{};
        const auto session = ReachPrompt(world, *stranded);
        test.Expect(world.GetNpcTalkEvents()[0].choices.size() == 3,
            "Stranded player sees emergency option");
        for (int i = 0; i < 2; ++i)
            world.EnqueueCommand(DialogueChooseCommand{stranded->GetID(), session,
                DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS});
        world.Update();
        test.ExpectEqual(stranded->GetInventory().GetItemAmount(ItemType::LOANED_AXE),
            1, "Exactly one loaned axe granted");
        test.ExpectEqual(stranded->GetInventory().GetItemAmount(ItemType::LOANED_PICKAXE),
            1, "Exactly one loaned pickaxe granted");
        const auto again = ReachPrompt(world, *stranded);
        world.EnqueueCommand(DialogueChooseCommand{stranded->GetID(), again,
            DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS});
        world.Update();
        test.ExpectEqual(stranded->GetInventory().GetItemAmount(ItemType::LOANED_AXE),
            1, "New session cannot duplicate owned loaner");
    }
    {
        World world;
        Player *funded = CreateAdjacentPlayer(world);
        funded->GetInventory() = Inventory{};
        funded->GetInventory().AddItem(ItemType::COINS, 25);
        const auto session = ReachPrompt(world, *funded);
        world.EnqueueCommand(DialogueChooseCommand{funded->GetID(), session,
            DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS});
        world.Update();
        test.ExpectEqual(funded->GetInventory().GetItemAmount(ItemType::LOANED_AXE),
            0, "Affordable Bronze alternative prevents loaner grant");
        test.ExpectEqual(funded->GetInventory().GetItemAmount(ItemType::COINS),
            25, "Denied request preserves funds");
    }

    World invalidThenValid;
    Player *player = CreateAdjacentPlayer(invalidThenValid);
    const DialogueSessionId session = ReachPrompt(invalidThenValid, *player);
    const NpcTalkEvent promptEvent = invalidThenValid.GetNpcTalkEvents()[0];
    test.Expect(promptEvent.nodeKind == DialogueNodeKind::CHOICE &&
                    promptEvent.choices.size() == 2 &&
                    promptEvent.choices[0].id == DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING &&
                    promptEvent.choices[1].id == DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT,
                "Prompt event exposes ordered value-only choices");
    invalidThenValid.EnqueueCommand(DialogueContinueCommand{player->GetID(), session});
    invalidThenValid.EnqueueCommand(DialogueChooseCommand{
        player->GetID(), session, DialogueChoiceId::NONE});
    invalidThenValid.EnqueueCommand(DialogueChooseCommand{
        player->GetID(), session, static_cast<DialogueChoiceId>(999)});
    invalidThenValid.EnqueueCommand(DialogueChooseCommand{
        player->GetID(), session, DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    invalidThenValid.EnqueueCommand(DialogueChooseCommand{
        player->GetID(), session, DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    invalidThenValid.Update();
    test.ExpectEqual(invalidThenValid.GetNpcTalkEvents().size(), std::size_t{1},
                     "Invalid commands do not consume same-update progression");
    test.Expect(invalidThenValid.GetNpcTalkEvents()[0].nodeId ==
                    DialogueNodeId::DEVELOPMENT_GUIDE_GATHERING_RESPONSE,
                "Valid gathering choice advances after invalid commands and wins queue order");
    test.Expect(promptEvent.text == "What would you like to hear about?" &&
                    promptEvent.choices.size() == 2 &&
                    promptEvent.choices[0].text == "Tell me about gathering." &&
                    promptEvent.choices[1].text == "Tell me about combat.",
                "Copied prompt event remains valid after session advancement and event clearing");

    World chooseOnContinue;
    Player *continuePlayer = CreateAdjacentPlayer(chooseOnContinue);
    chooseOnContinue.EnqueueCommand(NpcInteractionCommand{
        continuePlayer->GetID(), 1, NpcInteractionType::TALK});
    chooseOnContinue.Update();
    const DialogueSessionId continueSession =
        chooseOnContinue.GetNpcTalkEvents()[0].sessionId;
    chooseOnContinue.EnqueueCommand(DialogueChooseCommand{
        continuePlayer->GetID(), continueSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    chooseOnContinue.Update();
    test.Expect(chooseOnContinue.GetNpcTalkEvents().empty() &&
                    chooseOnContinue.GetActiveDialogueSession(continuePlayer->GetID()) != nullptr &&
                    chooseOnContinue.GetActiveDialogueSession(continuePlayer->GetID())->currentNodeId ==
                        DialogueNodeId::DEVELOPMENT_GUIDE_WELCOME,
                "CHOOSE on a continue node preserves the current session and node");

    World firstWins;
    Player *firstPlayer = CreateAdjacentPlayer(firstWins);
    const DialogueSessionId firstSession = ReachPrompt(firstWins, *firstPlayer);
    firstWins.EnqueueCommand(DialogueChooseCommand{firstPlayer->GetID(), firstSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    firstWins.EnqueueCommand(DialogueChooseCommand{firstPlayer->GetID(), firstSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    firstWins.EnqueueCommand(DialogueContinueCommand{firstPlayer->GetID(), firstSession});
    firstWins.Update();
    test.ExpectEqual(firstWins.GetNpcTalkEvents().size(), std::size_t{1},
                     "Choose then choose/continue advances only once");
    test.Expect(firstWins.GetNpcTalkEvents()[0].nodeId ==
                    DialogueNodeId::DEVELOPMENT_GUIDE_COMBAT_RESPONSE,
                "First valid queued choice wins");

    World closeThenChoose;
    Player *closeFirstPlayer = CreateAdjacentPlayer(closeThenChoose);
    const DialogueSessionId closeFirstSession = ReachPrompt(closeThenChoose, *closeFirstPlayer);
    closeThenChoose.EnqueueCommand(DialogueCloseCommand{
        closeFirstPlayer->GetID(), closeFirstSession});
    closeThenChoose.EnqueueCommand(DialogueChooseCommand{
        closeFirstPlayer->GetID(), closeFirstSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    closeThenChoose.Update();
    test.Expect(closeThenChoose.GetNpcTalkEvents().empty() &&
                    closeThenChoose.GetActiveDialogueSession(closeFirstPlayer->GetID()) == nullptr,
                "CLOSE then CHOOSE closes without publishing a branch");

    World chooseThenClose;
    Player *chooseFirstPlayer = CreateAdjacentPlayer(chooseThenClose);
    const DialogueSessionId chooseFirstSession = ReachPrompt(chooseThenClose, *chooseFirstPlayer);
    chooseThenClose.EnqueueCommand(DialogueChooseCommand{
        chooseFirstPlayer->GetID(), chooseFirstSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    chooseThenClose.EnqueueCommand(DialogueCloseCommand{
        chooseFirstPlayer->GetID(), chooseFirstSession});
    chooseThenClose.Update();
    test.Expect(chooseThenClose.GetNpcTalkEvents().size() == 1 &&
                    chooseThenClose.GetNpcTalkEvents()[0].nodeId ==
                        DialogueNodeId::DEVELOPMENT_GUIDE_GATHERING_RESPONSE &&
                    chooseThenClose.GetActiveDialogueSession(chooseFirstPlayer->GetID()) == nullptr,
                "CHOOSE then CLOSE retains the response event and closes the session");
    chooseThenClose.EnqueueCommand(DialogueContinueCommand{
        chooseFirstPlayer->GetID(), chooseFirstSession});
    chooseThenClose.Update();
    test.Expect(chooseThenClose.GetNpcTalkEvents().empty(),
                "Cancellation after branch response prevents terminal publication");

    World promptMovement;
    Player *movingPlayer = CreateAdjacentPlayer(promptMovement);
    const DialogueSessionId movingSession = ReachPrompt(promptMovement, *movingPlayer);
    promptMovement.EnqueueCommand(MoveCommand{movingPlayer->GetID(), Position{1, 3}});
    promptMovement.Update();
    promptMovement.EnqueueCommand(DialogueChooseCommand{
        movingPlayer->GetID(), movingSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    promptMovement.Update();
    test.Expect(promptMovement.GetActiveDialogueSession(movingPlayer->GetID()) == nullptr &&
                    promptMovement.GetNpcTalkEvents().empty(),
                "Movement cancellation at prompt prevents delayed branch selection");

    World adjacentCombat;
    Player *adjacentCombatPlayer = CreateAdjacentPlayer(adjacentCombat);
    const DialogueSessionId adjacentCombatSession =
        ReachPrompt(adjacentCombat, *adjacentCombatPlayer);
    adjacentCombat.EnqueueCommand(DialogueChooseCommand{
        adjacentCombatPlayer->GetID(), adjacentCombatSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    adjacentCombat.Update();
    test.Expect(adjacentCombat.GetCurrentTick() == 4 &&
                    adjacentCombat.GetNpcTalkEvents().size() == 1 &&
                    adjacentCombat.GetNpcTalkEvents()[0].nodeId ==
                        DialogueNodeId::DEVELOPMENT_GUIDE_COMBAT_RESPONSE &&
                    adjacentCombat.GetNpcTalkEvents()[0].text ==
                        "Mosslings are passive. Ashfangs attack on sight, and the Cinder Warden is tougher. Equip your gear and carry food before seeking a fight." &&
                    adjacentCombat.GetNpcTalkEvents()[0].choices.empty() &&
                    !adjacentCombat.GetNpcTalkEvents()[0].isTerminal,
                "Adjacent combat branch publishes exact response on tick four");
    adjacentCombat.EnqueueCommand(DialogueContinueCommand{
        adjacentCombatPlayer->GetID(), adjacentCombatSession});
    adjacentCombat.Update();
    test.Expect(adjacentCombat.GetCurrentTick() == 5 &&
                    adjacentCombat.GetNpcTalkEvents().size() == 1 &&
                    adjacentCombat.GetNpcTalkEvents()[0].nodeId ==
                        DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE &&
                    adjacentCombat.GetNpcTalkEvents()[0].choices.empty() &&
                    adjacentCombat.GetNpcTalkEvents()[0].isTerminal &&
                    adjacentCombat.GetActiveDialogueSession(
                        adjacentCombatPlayer->GetID()) == nullptr,
                "Adjacent combat branch reconverges and closes on tick five");
    adjacentCombat.EnqueueCommand(DialogueChooseCommand{
        adjacentCombatPlayer->GetID(), adjacentCombatSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    adjacentCombat.EnqueueCommand(DialogueContinueCommand{
        adjacentCombatPlayer->GetID(), adjacentCombatSession});
    adjacentCombat.Update();
    test.Expect(adjacentCombat.GetCurrentTick() == 6 &&
                    adjacentCombat.GetNpcTalkEvents().empty(),
                "Adjacent stale branch commands publish nothing on tick six");

    World stale;
    Player *stalePlayer = CreateAdjacentPlayer(stale);
    const DialogueSessionId oldSession = ReachPrompt(stale, *stalePlayer);
    stale.EnqueueCommand(NpcInteractionCommand{stalePlayer->GetID(), 1, NpcInteractionType::TALK});
    stale.Update();
    const DialogueSessionId replacement = stale.GetNpcTalkEvents()[0].sessionId;
    stale.EnqueueCommand(DialogueChooseCommand{stalePlayer->GetID(), oldSession,
        DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    stale.Update();
    test.Expect(stale.GetNpcTalkEvents().empty() &&
                    stale.GetActiveDialogueSession(stalePlayer->GetID())->sessionId == replacement,
                "Stale choice preserves replacement session");

    World multiple;
    Player *actorA = CreateAdjacentPlayer(multiple);
    Player *actorB = CreateAdjacentPlayer(multiple);
    const DialogueSessionId sessionA = ReachPrompt(multiple, *actorA);
    const DialogueSessionId sessionB = ReachPrompt(multiple, *actorB);
    multiple.EnqueueCommand(DialogueChooseCommand{actorA->GetID(), sessionB,
        DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    multiple.EnqueueCommand(DialogueChooseCommand{actorB->GetID(), sessionB,
        DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT});
    multiple.EnqueueCommand(DialogueChooseCommand{actorA->GetID(), sessionA,
        DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING});
    multiple.Update();
    test.Expect(sessionA != sessionB && multiple.GetNpcTalkEvents().size() == 2,
                "Multiple actors have distinct sessions and advance independently");
    test.Expect(multiple.GetNpcTalkEvents()[0].actorEntityID == actorB->GetID() &&
                    multiple.GetNpcTalkEvents()[0].nodeId ==
                        DialogueNodeId::DEVELOPMENT_GUIDE_COMBAT_RESPONSE &&
                    multiple.GetNpcTalkEvents()[1].actorEntityID == actorA->GetID() &&
                    multiple.GetNpcTalkEvents()[1].nodeId ==
                        DialogueNodeId::DEVELOPMENT_GUIDE_GATHERING_RESPONSE,
                "Multiple actor branch events follow reversed command order, not entity ID");
    multiple.EnqueueCommand(DialogueContinueCommand{actorB->GetID(), sessionB});
    multiple.EnqueueCommand(DialogueContinueCommand{actorA->GetID(), sessionA});
    multiple.Update();
    test.Expect(multiple.GetNpcTalkEvents().size() == 2 &&
                    multiple.GetNpcTalkEvents()[0].nodeId == DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE &&
                    multiple.GetNpcTalkEvents()[1].nodeId == DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE &&
                    multiple.GetActiveDialogueSession(actorA->GetID()) == nullptr &&
                    multiple.GetActiveDialogueSession(actorB->GetID()) == nullptr,
                "Independent actors reconverge on the same terminal in command order");

    return test.Finish();
}
