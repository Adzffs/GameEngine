#include "TestSupport.h"

#include "../src/Item/ItemDatabase.h"
#include "../src/Persistence/PersistenceTokenCodec.h"
#include "../src/Persistence/PlayerSaveState.h"
#include "../src/Persistence/PlayerSaveTextCodec.h"
#include "../src/Player/Player.h"
#include "../src/StatusEffect/StatusEffectDefinition.h"

#include <algorithm>
#include <array>
#include <climits>
#include <set>
#include <string>
#include <vector>

namespace
{
    PlayerSaveData ValidSave()
    {
        Player player(7, PlayerInitializationMode::EMPTY);
        PlayerSaveData save = PlayerSaveState::Capture(player);
        save.positionX = 3;
        save.positionY = 2;
        save.currentHealth = 87;
        save.inventorySlots[0] = {ItemType::BRONZE_AXE, 1};
        save.inventorySlots[1] = {ItemType::COINS, 150};
        save.skills[2].xp = 1200;
        save.skills[3].xp = 500;
        save.skills[4].xp = 300;
        save.equipment[3].itemType = ItemType::BRONZE_SWORD;
        save.equipment[4].itemType = ItemType::WOODEN_SHIELD;
        return save;
    }

    std::string Encode(const PlayerSaveData &save)
    {
        std::string text;
        PlayerSaveValidationReport report;
        if (!PlayerSaveTextCodec::TryEncode(save, text, report)) return {};
        return text;
    }

    std::string Replace(std::string text, std::string_view from, std::string_view to)
    {
        const auto position = text.find(from);
        if (position != std::string::npos) text.replace(position, from.size(), to);
        return text;
    }

    void Rejects(TestContext &test, const std::string &text, PlayerSaveTextIssueCode code, const std::string &name)
    {
        try
        {
            const auto result = PlayerSaveTextCodec::Decode(text);
            test.Expect(!result.IsSuccess(), name + " rejects");
            test.Expect(result.Contains(code), name + " reports expected issue");
            test.Expect(!result.GetSaveData().has_value(), name + " exposes no save data");
        }
        catch (...)
        {
            test.Expect(false, name + " does not throw");
        }
    }

    void EncodeRejectsUnchanged(TestContext &test, const PlayerSaveData &save, const std::string &name)
    {
        std::string output = "existing-output";
        PlayerSaveValidationReport report;
        test.Expect(!PlayerSaveTextCodec::TryEncode(save, output, report), name + " fails encoding");
        test.ExpectEqual(output, std::string("existing-output"), name + " preserves caller output");
        test.Expect(!report.IsValid(), name + " retains validation failure");
    }
}

int main()
{
    TestContext test;
    const std::array<std::pair<ItemType, std::string_view>, 26> itemTokens{{
        {ItemType::LOANED_AXE,"LOANED_AXE"},{ItemType::LOANED_PICKAXE,"LOANED_PICKAXE"},
        {ItemType::NONE,"NONE"},{ItemType::LOG,"LOG"},{ItemType::OAK_LOG,"OAK_LOG"},
        {ItemType::WILLOW_LOG,"WILLOW_LOG"},{ItemType::COPPER_ORE,"COPPER_ORE"},
        {ItemType::TIN_ORE,"TIN_ORE"},{ItemType::IRON_ORE,"IRON_ORE"},{ItemType::COAL,"COAL"},
        {ItemType::BRONZE_BAR,"BRONZE_BAR"},{ItemType::IRON_BAR,"IRON_BAR"},{ItemType::STEEL_BAR,"STEEL_BAR"},
        {ItemType::COINS,"COINS"},{ItemType::COOKED_MEAT,"COOKED_MEAT"},{ItemType::BRONZE_AXE,"BRONZE_AXE"},
        {ItemType::IRON_AXE,"IRON_AXE"},{ItemType::STEEL_AXE,"STEEL_AXE"},{ItemType::BRONZE_PICKAXE,"BRONZE_PICKAXE"},
        {ItemType::IRON_PICKAXE,"IRON_PICKAXE"},{ItemType::STEEL_PICKAXE,"STEEL_PICKAXE"},
        {ItemType::BRONZE_SWORD,"BRONZE_SWORD"},{ItemType::DEVELOPER_GODSWORD,"DEVELOPER_GODSWORD"},
        {ItemType::WOODEN_SHIELD,"WOODEN_SHIELD"},
        {ItemType::WOODEN_PLANKS,"WOODEN_PLANKS"},
        {ItemType::HEALING_TONIC,"HEALING_TONIC"}}};
    std::set<std::string_view> uniqueItems;
    std::set<ItemType> mappedItems;
    for (const auto &[type, expected] : itemTokens)
    {
        const auto token = PersistenceTokenCodec::TryGetItemToken(type);
        test.Expect(token && *token == expected, "item has explicit stable token");
        test.Expect(PersistenceTokenCodec::TryParseItemToken(expected) == type, "item token round-trips");
        uniqueItems.insert(expected);
        if (type != ItemType::NONE) mappedItems.insert(type);
    }
    test.ExpectEqual(uniqueItems.size(), itemTokens.size(), "item tokens are unique");
    test.ExpectEqual(ItemDatabase::GetAllItemTypes().size() + 1, itemTokens.size(), "all registered items plus NONE mapped");
    const std::set<ItemType> registeredItems(
        ItemDatabase::GetAllItemTypes().begin(), ItemDatabase::GetAllItemTypes().end());
    test.Expect(mappedItems == registeredItems, "explicit mapped item set exactly equals ItemDatabase registrations");
    test.Expect(!PersistenceTokenCodec::TryGetItemToken(static_cast<ItemType>(999)), "unknown item cast rejects");
    test.Expect(!PersistenceTokenCodec::TryParseItemToken("coins"), "lowercase item rejects");
    test.Expect(!PersistenceTokenCodec::TryParseItemToken("COINS "), "spaced item rejects");

    const std::array<std::pair<SkillType,std::string_view>,5> skills{{
        {SkillType::ATTACK,"ATTACK"},{SkillType::DEFENCE,"DEFENCE"},{SkillType::WOODCUTTING,"WOODCUTTING"},
        {SkillType::MINING,"MINING"},{SkillType::SMITHING,"SMITHING"}}};
    for (const auto &[type, token] : skills)
    { test.Expect(PersistenceTokenCodec::TryGetSkillToken(type) == token, "skill explicit token"); test.Expect(PersistenceTokenCodec::TryParseSkillToken(token) == type, "skill round-trip"); }
    test.Expect(!PersistenceTokenCodec::TryGetSkillToken(SkillType::NONE), "skill NONE rejects");
    test.Expect(!PersistenceTokenCodec::TryGetSkillToken(static_cast<SkillType>(999)), "unknown skill cast rejects");
    test.Expect(!PersistenceTokenCodec::TryParseSkillToken("attack"), "wrong-case skill rejects");
    test.Expect(!PersistenceTokenCodec::TryParseSkillToken("ATTACK ") &&
                !PersistenceTokenCodec::TryParseSkillToken(" ATTACK"), "skill whitespace rejects");

    const std::array<std::pair<EquipmentSlotType,std::string_view>,5> slots{{
        {EquipmentSlotType::HEAD,"HEAD"},{EquipmentSlotType::BODY,"BODY"},{EquipmentSlotType::LEGS,"LEGS"},
        {EquipmentSlotType::WEAPON,"WEAPON"},{EquipmentSlotType::SHIELD,"SHIELD"}}};
    for (const auto &[type, token] : slots)
    { test.Expect(PersistenceTokenCodec::TryGetEquipmentSlotToken(type) == token, "slot explicit token"); test.Expect(PersistenceTokenCodec::TryParseEquipmentSlotToken(token) == type, "slot round-trip"); }
    test.Expect(!PersistenceTokenCodec::TryGetEquipmentSlotToken(EquipmentSlotType::NONE), "slot NONE rejects");
    test.Expect(!PersistenceTokenCodec::TryGetEquipmentSlotToken(EquipmentSlotType::COUNT), "slot COUNT rejects");
    test.Expect(!PersistenceTokenCodec::TryParseEquipmentSlotToken("weapon"), "wrong-case slot rejects");
    test.Expect(!PersistenceTokenCodec::TryGetEquipmentSlotToken(static_cast<EquipmentSlotType>(999)), "unknown slot cast rejects");
    test.Expect(!PersistenceTokenCodec::TryParseEquipmentSlotToken("WEAPON ") &&
                !PersistenceTokenCodec::TryParseEquipmentSlotToken(" WEAPON"), "slot whitespace rejects");

    PlayerSaveData save = ValidSave();
    const std::string canonical = Encode(save);
    std::string golden = "GAMEENGINE_PLAYER_SAVE\nversion=13\nposition_x=3\nposition_y=2\ncurrent_health=87\ntutorial_step=0\ntutorial_skipped=0\ncombat_style=0\nrecipe_mask=4722\nrecovery_active=0\nrecovery_x=0\nrecovery_y=0\nrecovery_ticks=0\nrecovery_count=0\ninventory_count=28\n";
    golden += "inventory.0=BRONZE_AXE,1\ninventory.1=COINS,150\n";
    for (int i = 2; i < 28; ++i) golden += "inventory." + std::to_string(i) + "=NONE,0\n";
    golden += "bank_count=0\nskill_count=5\nskill.ATTACK=0\nskill.DEFENCE=0\nskill.WOODCUTTING=1200\nskill.MINING=500\nskill.SMITHING=300\n";
    golden += "equipment_count=5\nequipment.HEAD=NONE\nequipment.BODY=NONE\nequipment.LEGS=NONE\nequipment.WEAPON=BRONZE_SWORD\nequipment.SHIELD=WOODEN_SHIELD\nquest_count=6\nquest.GATHERING_BASICS=AVAILABLE,0\nquest.MINING_BASICS=AVAILABLE,0\nquest.TRACKS_IN_THE_ASH=AVAILABLE,0\nquest.SHIELD_OR_SHELTER=UNAVAILABLE,0\nquest.FANGS_AT_THE_GATE=UNAVAILABLE,0\nquest.HEART_OF_THE_ASH=UNAVAILABLE,0\nEND_GAMEENGINE_PLAYER_SAVE\n";
    const std::string historicalV13 = golden; // Retain the prior wire fixture.
    golden = Replace(golden, "version=13", "version=14");
    golden = Replace(golden, "tutorial_skipped=0\n",
        "tutorial_skipped=0\nintroductory_encounter_health=10\n");
    test.ExpectEqual(canonical, golden, "complete canonical golden output");
    test.Expect(!canonical.empty() && canonical.back() == '\n', "canonical output has final LF");
    test.Expect(canonical.find('\r') == std::string::npos, "canonical output uses LF only");
    test.Expect(canonical.find("entity") == std::string::npos, "runtime entity ID excluded");
    test.ExpectEqual(Encode(save), canonical, "repeated encoding byte-identical");
    std::reverse(save.skills.begin(), save.skills.end()); std::reverse(save.equipment.begin(), save.equipment.end());
    test.ExpectEqual(Encode(save), canonical, "reordered vectors encode identically");
    save.currentHealth = 0; std::string unchanged = "sentinel"; PlayerSaveValidationReport invalidReport;
    test.Expect(!PlayerSaveTextCodec::TryEncode(save, unchanged, invalidReport), "invalid save fails encoding");
    test.ExpectEqual(unchanged, std::string("sentinel"), "failed encoding leaves output unchanged");
    PlayerSaveData invalid = ValidSave(); invalid.version = 1; EncodeRejectsUnchanged(test, invalid, "legacy version encoding");
    invalid = ValidSave(); invalid.version = CURRENT_PLAYER_SAVE_VERSION + 1; EncodeRejectsUnchanged(test, invalid, "future version encoding");
    invalid = ValidSave(); invalid.inventorySlots[0] = {ItemType::NONE, 1}; EncodeRejectsUnchanged(test, invalid, "invalid inventory");
    invalid = ValidSave(); invalid.skills.pop_back(); EncodeRejectsUnchanged(test, invalid, "missing skill");
    invalid = ValidSave(); invalid.skills[1].skillType = SkillType::ATTACK; EncodeRejectsUnchanged(test, invalid, "duplicate skill");
    invalid = ValidSave(); invalid.equipment[0].itemType = ItemType::BRONZE_SWORD; EncodeRejectsUnchanged(test, invalid, "invalid equipment slot");

    auto decoded = PlayerSaveTextCodec::Decode(canonical);
    test.Expect(decoded.IsSuccess() && decoded.GetIssues().empty(), "canonical text decodes with no issues");
    test.Expect(decoded.GetSaveData() && decoded.GetSaveData()->positionX == 3 && decoded.GetSaveData()->inventorySlots[1].quantity == 150, "decoded values exact");
    bool exactInventory = decoded.GetSaveData().has_value();
    for (std::size_t i = 0; exactInventory && i < Inventory::SlotCount; ++i)
    {
        const SavedInventorySlot &slot = decoded.GetSaveData()->inventorySlots[i];
        exactInventory = i == 0 ? slot.itemType == ItemType::BRONZE_AXE && slot.quantity == 1 :
            i == 1 ? slot.itemType == ItemType::COINS && slot.quantity == 150 :
            slot.itemType == ItemType::NONE && slot.quantity == 0;
    }
    test.Expect(exactInventory, "all 28 decoded inventory indexes remain exact");
    test.ExpectEqual(Encode(*decoded.GetSaveData()), canonical, "encode decode encode byte-identical");
    Player discoveredPlayer(91, PlayerInitializationMode::EMPTY);
    discoveredPlayer.GetRecipeBook().Discover(RecipeType::IRON_BAR);
    discoveredPlayer.GetRecipeBook().Discover(RecipeType::WILLOW_PLANKS);
    const std::string discoveredText = Encode(
        PlayerSaveState::Capture(discoveredPlayer));
    const auto decodedDiscoveries = PlayerSaveTextCodec::Decode(discoveredText);
    test.Expect(decodedDiscoveries.IsSuccess() &&
            decodedDiscoveries.GetSaveData()->knownRecipes.size() == 8 &&
            std::find(decodedDiscoveries.GetSaveData()->knownRecipes.begin(),
                decodedDiscoveries.GetSaveData()->knownRecipes.end(),
                RecipeType::IRON_BAR) !=
                decodedDiscoveries.GetSaveData()->knownRecipes.end() &&
            std::find(decodedDiscoveries.GetSaveData()->knownRecipes.begin(),
                decodedDiscoveries.GetSaveData()->knownRecipes.end(),
                RecipeType::WILLOW_PLANKS) !=
                decodedDiscoveries.GetSaveData()->knownRecipes.end(),
        "Version 9 recipe discoveries survive text round-trip");
    auto loan = ValidSave();
    loan.inventorySlots[0] = {ItemType::LOANED_AXE, 1};
    loan.inventorySlots[1] = {ItemType::LOANED_PICKAXE, 1};
    const auto restoredLoan = PlayerSaveTextCodec::Decode(Encode(loan));
    test.Expect(restoredLoan.IsSuccess() && restoredLoan.GetSaveData() &&
                    restoredLoan.GetSaveData()->inventorySlots[0].itemType == ItemType::LOANED_AXE &&
                    restoredLoan.GetSaveData()->inventorySlots[1].itemType == ItemType::LOANED_PICKAXE,
                "Both emergency tools survive a save round-trip");
    PlayerSaveData plankSave = ValidSave();
    plankSave.inventorySlots[1] = {ItemType::WOODEN_PLANKS, 4};
    const std::string plankText = Encode(plankSave);
    const auto decodedPlanks = PlayerSaveTextCodec::Decode(plankText);
    test.Expect(decodedPlanks.IsSuccess() && decodedPlanks.GetSaveData() &&
                    decodedPlanks.GetSaveData()->inventorySlots[1].itemType ==
                        ItemType::WOODEN_PLANKS &&
                    decodedPlanks.GetSaveData()->inventorySlots[1].quantity == 4,
                "crafted Wooden planks survive canonical save round-trip");
    PlayerSaveData recoverySave = ValidSave();
    recoverySave.recoveryPile.active = true;
    recoverySave.recoveryPile.positionX = 17;
    recoverySave.recoveryPile.positionY = 9;
    recoverySave.recoveryPile.remainingTicks = 412;
    recoverySave.recoveryPile.items = {
        {ItemType::COAL, 7}, {ItemType::BRONZE_AXE, 1}};
    const std::string recoveryText = Encode(recoverySave);
    const auto decodedRecovery = PlayerSaveTextCodec::Decode(recoveryText);
    test.Expect(decodedRecovery.IsSuccess() && decodedRecovery.GetSaveData() &&
            decodedRecovery.GetSaveData()->recoveryPile.active &&
            decodedRecovery.GetSaveData()->recoveryPile.positionX == 17 &&
            decodedRecovery.GetSaveData()->recoveryPile.positionY == 9 &&
            decodedRecovery.GetSaveData()->recoveryPile.remainingTicks == 412 &&
            decodedRecovery.GetSaveData()->recoveryPile.items.size() == 2 &&
            decodedRecovery.GetSaveData()->recoveryPile.items[0].itemType ==
                ItemType::COAL &&
            decodedRecovery.GetSaveData()->recoveryPile.items[0].quantity == 7,
        "protected recovery pile survives canonical save round-trip");
    std::string legacy = Replace(historicalV13, "version=13", "version=1");
    legacy = Replace(legacy, "recipe_mask=4722\n", "");
    legacy = Replace(legacy, "tutorial_step=0\n", "");
    legacy = Replace(legacy, "tutorial_skipped=0\n", "");
    legacy = Replace(legacy, "combat_style=0\n", "");
    legacy = Replace(legacy, "recovery_active=0\nrecovery_x=0\nrecovery_y=0\nrecovery_ticks=0\nrecovery_count=0\n", "");
    legacy = Replace(legacy, "bank_count=0\n", "");
    legacy = Replace(legacy, "quest_count=6\n", "");
    legacy = Replace(legacy, "quest.GATHERING_BASICS=AVAILABLE,0\n", "");
    legacy = Replace(legacy, "quest.MINING_BASICS=AVAILABLE,0\n", "");
    legacy = Replace(legacy, "quest.TRACKS_IN_THE_ASH=AVAILABLE,0\n", "");
    legacy = Replace(legacy, "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0\n", "");
    legacy = Replace(legacy, "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0\n", "");
    legacy = Replace(legacy, "quest.HEART_OF_THE_ASH=UNAVAILABLE,0\n", "");
    const auto migratedLegacy = PlayerSaveTextCodec::Decode(legacy);
    test.Expect(migratedLegacy.IsSuccess() && migratedLegacy.GetSaveData() &&
                    migratedLegacy.GetSaveData()->version == CURRENT_PLAYER_SAVE_VERSION &&
                    migratedLegacy.GetSaveData()->quests.size() == 6 &&
                    migratedLegacy.GetSaveData()->quests.front().state == QuestState::AVAILABLE &&
                    migratedLegacy.GetSaveData()->quests.front().progress == 0,
                "genuine version-1 text migrates to canonical in-memory quest defaults");
    std::string historicalTwoQuest = Replace(historicalV13, "quest_count=6", "quest_count=2");
    historicalTwoQuest = Replace(historicalTwoQuest,
        "quest.TRACKS_IN_THE_ASH=AVAILABLE,0\n", "");
    historicalTwoQuest = Replace(historicalTwoQuest,
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0\n", "");
    historicalTwoQuest = Replace(historicalTwoQuest,
        "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0\n", "");
    historicalTwoQuest = Replace(historicalTwoQuest,
        "quest.HEART_OF_THE_ASH=UNAVAILABLE,0\n", "");
    std::string versionFour = Replace(
        historicalTwoQuest, "version=13", "version=4");
    versionFour = Replace(versionFour, "recipe_mask=4722\n", "");
    versionFour = Replace(versionFour, "tutorial_step=0\n", "");
    versionFour = Replace(versionFour, "tutorial_skipped=0\n", "");
    versionFour = Replace(versionFour, "combat_style=0\n", "");
    versionFour = Replace(versionFour,
        "recovery_active=0\nrecovery_x=0\nrecovery_y=0\nrecovery_ticks=0\nrecovery_count=0\n",
        "");
    versionFour = Replace(versionFour, "bank_count=0\n", "");
    const auto migratedVersionFour = PlayerSaveTextCodec::Decode(versionFour);
    test.Expect(migratedVersionFour.IsSuccess() &&
            migratedVersionFour.GetSaveData()->tutorialStep ==
                TutorialStep::COMPLETE &&
            migratedVersionFour.GetSaveData()->tutorialSkipped &&
            migratedVersionFour.GetSaveData()->bank.empty(),
        "version 4 saves migrate with safe defaults for later systems");
    std::string versionFive = Replace(historicalTwoQuest, "version=13", "version=5");
    versionFive = Replace(versionFive, "recipe_mask=4722\n", "");
    versionFive = Replace(versionFive, "tutorial_step=0\n", "");
    versionFive = Replace(versionFive, "tutorial_skipped=0\n", "");
    versionFive = Replace(versionFive, "combat_style=0\n", "");
    versionFive = Replace(versionFive, "recovery_active=0\nrecovery_x=0\nrecovery_y=0\nrecovery_ticks=0\nrecovery_count=0\n", "");
    const auto migratedVersionFive = PlayerSaveTextCodec::Decode(versionFive);
    test.Expect(migratedVersionFive.IsSuccess() &&
            migratedVersionFive.GetSaveData()->tutorialStep == TutorialStep::COMPLETE &&
            migratedVersionFive.GetSaveData()->tutorialSkipped,
        "version 5 saves migrate without forcing existing players through onboarding");
    std::string versionSix = Replace(historicalTwoQuest, "version=13", "version=6");
    versionSix = Replace(versionSix, "recipe_mask=4722\n", "");
    versionSix = Replace(versionSix, "combat_style=0\n", "");
    versionSix = Replace(versionSix, "recovery_active=0\nrecovery_x=0\nrecovery_y=0\nrecovery_ticks=0\nrecovery_count=0\n", "");
    const auto migratedVersionSix = PlayerSaveTextCodec::Decode(versionSix);
    test.Expect(migratedVersionSix.IsSuccess() &&
            migratedVersionSix.GetSaveData()->combatStyle == CombatStyle::ACCURATE,
        "version 6 saves migrate to the safe Accurate combat style");
    std::string versionSeven = Replace(historicalTwoQuest, "version=13", "version=7");
    versionSeven = Replace(versionSeven, "recipe_mask=4722\n", "");
    versionSeven = Replace(versionSeven, "recovery_active=0\nrecovery_x=0\nrecovery_y=0\nrecovery_ticks=0\nrecovery_count=0\n", "");
    const auto migratedVersionSeven = PlayerSaveTextCodec::Decode(versionSeven);
    test.Expect(migratedVersionSeven.IsSuccess() &&
            !migratedVersionSeven.GetSaveData()->recoveryPile.active,
        "version 7 saves migrate with no recovery pile");
    std::string versionEight = Replace(historicalTwoQuest, "version=13", "version=8");
    versionEight = Replace(versionEight, "recipe_mask=4722\n", "");
    const auto migratedVersionEight = PlayerSaveTextCodec::Decode(versionEight);
    test.Expect(migratedVersionEight.IsSuccess() &&
            migratedVersionEight.GetSaveData()->knownRecipes ==
                RecipeBook::GetStarterRecipes(),
        "version 8 saves migrate with canonical starter recipe knowledge");
    const std::string versionNine = Replace(
        historicalTwoQuest, "version=13", "version=9");
    const auto migratedVersionNine = PlayerSaveTextCodec::Decode(versionNine);
    test.Expect(migratedVersionNine.IsSuccess() &&
            migratedVersionNine.GetSaveData()->quests.size() == 6 &&
            migratedVersionNine.GetSaveData()->quests[2].id ==
                QuestId::TRACKS_IN_THE_ASH &&
            migratedVersionNine.GetSaveData()->quests[2].state ==
                QuestState::AVAILABLE,
        "version 9 saves gain the investigation without losing prior progress");
    std::string historicalThreeQuest = Replace(
        historicalV13, "quest_count=6", "quest_count=3");
    historicalThreeQuest = Replace(historicalThreeQuest,
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0\n", "");
    historicalThreeQuest = Replace(historicalThreeQuest,
        "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0\n", "");
    historicalThreeQuest = Replace(historicalThreeQuest,
        "quest.HEART_OF_THE_ASH=UNAVAILABLE,0\n", "");
    historicalThreeQuest = Replace(
        historicalThreeQuest, "version=13", "version=10");
    const auto migratedVersionTen =
        PlayerSaveTextCodec::Decode(historicalThreeQuest);
    test.Expect(migratedVersionTen.IsSuccess() &&
            migratedVersionTen.GetSaveData()->quests.size() == 6 &&
            migratedVersionTen.GetSaveData()->quests[3].id ==
                QuestId::SHIELD_OR_SHELTER,
        "version 10 saves gain the crafting dilemma");
    std::string historicalFourQuest = Replace(
        historicalV13, "quest_count=6", "quest_count=4");
    historicalFourQuest = Replace(historicalFourQuest,
        "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0\n", "");
    historicalFourQuest = Replace(historicalFourQuest,
        "quest.HEART_OF_THE_ASH=UNAVAILABLE,0\n", "");
    historicalFourQuest = Replace(
        historicalFourQuest, "version=13", "version=11");
    const auto migratedVersionEleven =
        PlayerSaveTextCodec::Decode(historicalFourQuest);
    test.Expect(migratedVersionEleven.IsSuccess() &&
            migratedVersionEleven.GetSaveData()->quests.size() == 6 &&
            migratedVersionEleven.GetSaveData()->quests[4].id ==
                QuestId::FANGS_AT_THE_GATE,
        "version 11 saves gain the combat escalation");
    std::string historicalFiveQuest = Replace(
        historicalV13, "quest_count=6", "quest_count=5");
    historicalFiveQuest = Replace(historicalFiveQuest,
        "quest.HEART_OF_THE_ASH=UNAVAILABLE,0\n", "");
    historicalFiveQuest = Replace(
        historicalFiveQuest, "version=13", "version=12");
    const auto migratedVersionTwelve =
        PlayerSaveTextCodec::Decode(historicalFiveQuest);
    test.Expect(migratedVersionTwelve.IsSuccess() &&
            migratedVersionTwelve.GetSaveData()->quests.size() == 6 &&
            migratedVersionTwelve.GetSaveData()->quests[5].id ==
                QuestId::HEART_OF_THE_ASH &&
            migratedVersionTwelve.GetSaveData()->quests[5].state ==
                QuestState::UNAVAILABLE,
        "version 12 saves gain the starter-region conclusion");
    // Historical versions may already have completed the last quest in their
    // catalogue. Its new successor must not remain permanently unavailable.
    const auto checkEarnedUnlock = [&](const std::string &input,
        const std::string &expected, const std::string &label)
    {
        const auto decoded = PlayerSaveTextCodec::Decode(input);
        test.Expect(decoded.IsSuccess() && decoded.GetSaveData() &&
                Encode(*decoded.GetSaveData()) == expected,
            label + " unlocks only the earned successor and preserves other bytes");
        const auto reloaded = PlayerSaveTextCodec::Decode(expected);
        test.Expect(reloaded.IsSuccess() && reloaded.GetSaveData() &&
                Encode(*reloaded.GetSaveData()) == expected,
            label + " canonical reload is idempotent");
    };
    const std::string tracksDone = Replace(canonical,
        "quest.TRACKS_IN_THE_ASH=AVAILABLE,0", "quest.TRACKS_IN_THE_ASH=COMPLETED,1");
    const std::string shieldDone = Replace(tracksDone,
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0", "quest.SHIELD_OR_SHELTER=COMPLETED,1");
    const std::string fangsDone = Replace(shieldDone,
        "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0", "quest.FANGS_AT_THE_GATE=COMPLETED,3");
    const std::string shieldUnlocked = Replace(tracksDone,
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0", "quest.SHIELD_OR_SHELTER=AVAILABLE,0");
    const std::string fangsUnlocked = Replace(shieldDone,
        "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0", "quest.FANGS_AT_THE_GATE=AVAILABLE,0");
    const std::string heartUnlocked = Replace(fangsDone,
        "quest.HEART_OF_THE_ASH=UNAVAILABLE,0", "quest.HEART_OF_THE_ASH=AVAILABLE,0");

    checkEarnedUnlock(Replace(historicalThreeQuest,
        "quest.TRACKS_IN_THE_ASH=AVAILABLE,0", "quest.TRACKS_IN_THE_ASH=COMPLETED,1"),
        shieldUnlocked, "version 10 completed investigation");
    checkEarnedUnlock(Replace(Replace(historicalFourQuest,
        "quest.TRACKS_IN_THE_ASH=AVAILABLE,0", "quest.TRACKS_IN_THE_ASH=COMPLETED,1"),
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0", "quest.SHIELD_OR_SHELTER=COMPLETED,1"),
        fangsUnlocked, "version 11 completed crafting dilemma");
    checkEarnedUnlock(Replace(Replace(Replace(historicalFiveQuest,
        "quest.TRACKS_IN_THE_ASH=AVAILABLE,0", "quest.TRACKS_IN_THE_ASH=COMPLETED,1"),
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0", "quest.SHIELD_OR_SHELTER=COMPLETED,1"),
        "quest.FANGS_AT_THE_GATE=UNAVAILABLE,0", "quest.FANGS_AT_THE_GATE=COMPLETED,3"),
        heartUnlocked, "version 12 completed combat escalation");
    checkEarnedUnlock(tracksDone, shieldUnlocked, "version 13 stale crafting lock");
    checkEarnedUnlock(shieldDone, fangsUnlocked, "version 13 stale combat lock");
    checkEarnedUnlock(fangsDone, heartUnlocked, "version 13 stale finale lock");
    const std::string readyTracks = Replace(canonical,
        "quest.TRACKS_IN_THE_ASH=AVAILABLE,0", "quest.TRACKS_IN_THE_ASH=READY_TO_COMPLETE,1");
    checkEarnedUnlock(readyTracks, readyTracks, "unclaimed prerequisite");
    const std::string activeFangs = Replace(fangsUnlocked,
        "quest.FANGS_AT_THE_GATE=AVAILABLE,0", "quest.FANGS_AT_THE_GATE=ACTIVE,2");
    checkEarnedUnlock(activeFangs, activeFangs, "existing partial quest progress");
    Rejects(test, Replace(tracksDone, "quest.SHIELD_OR_SHELTER=UNAVAILABLE,0",
        "quest.SHIELD_OR_SHELTER=UNAVAILABLE,1"),
        PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED,
        "invalid locked progress is not repaired");

    const auto expectHistoricalStatePreserved =
        [&](const PlayerSaveTextDecodeResult &migration,
            const std::string &versionName)
        {
            const PlayerSaveData *migrated = migration.GetSaveData()
                ? &*migration.GetSaveData()
                : nullptr;
            test.Expect(migration.IsSuccess() && migrated != nullptr,
                versionName + " migration succeeds");
            if (migrated == nullptr) return;

            test.Expect(migrated->version == CURRENT_PLAYER_SAVE_VERSION,
                versionName + " promotes to the current schema");
            test.Expect(migrated->positionX == 3 &&
                    migrated->positionY == 2 &&
                    migrated->currentHealth == 87,
                versionName + " preserves position and health");
            test.Expect(migrated->inventorySlots[0].itemType ==
                        ItemType::BRONZE_AXE &&
                    migrated->inventorySlots[0].quantity == 1 &&
                    migrated->inventorySlots[1].itemType == ItemType::COINS &&
                    migrated->inventorySlots[1].quantity == 150,
                versionName + " preserves inventory");
            test.Expect(migrated->skills.size() == 5 &&
                    migrated->skills[2].xp == 1200 &&
                    migrated->skills[3].xp == 500 &&
                    migrated->skills[4].xp == 300,
                versionName + " preserves skill experience");
            test.Expect(migrated->equipment.size() == 5 &&
                    migrated->equipment[3].itemType ==
                        ItemType::BRONZE_SWORD &&
                    migrated->equipment[4].itemType ==
                        ItemType::WOODEN_SHIELD,
                versionName + " preserves equipment");
            test.Expect(migrated->quests.size() == 6 &&
                    migrated->quests[0].id == QuestId::GATHERING_BASICS &&
                    migrated->quests[0].state == QuestState::AVAILABLE &&
                    migrated->quests[0].progress == 0 &&
                    migrated->quests[1].id == QuestId::MINING_BASICS &&
                    migrated->quests[1].state == QuestState::AVAILABLE &&
                    migrated->quests[1].progress == 0,
                versionName + " preserves historical quest state");
            test.Expect(!Encode(*migrated).empty(),
                versionName + " re-encodes as a canonical current save");
        };

    expectHistoricalStatePreserved(migratedVersionFour, "version 4");
    expectHistoricalStatePreserved(migratedVersionFive, "version 5");
    expectHistoricalStatePreserved(migratedVersionSix, "version 6");
    expectHistoricalStatePreserved(migratedVersionSeven, "version 7");
    expectHistoricalStatePreserved(migratedVersionEight, "version 8");
    expectHistoricalStatePreserved(migratedVersionNine, "version 9");
    expectHistoricalStatePreserved(migratedVersionTen, "version 10");
    expectHistoricalStatePreserved(migratedVersionEleven, "version 11");
    expectHistoricalStatePreserved(migratedVersionTwelve, "version 12");
    Rejects(test, Replace(canonical, "combat_style=0", "combat_style=99"),
        PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED,
        "unknown combat style rejects");
    Rejects(test, Replace(canonical, "recipe_mask=4722", "recipe_mask=1"),
        PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED,
        "recipe mask rejects the reserved NONE bit");
    Rejects(test, Replace(canonical, "recipe_mask=4722\n", ""),
        PlayerSaveTextIssueCode::MISSING_FIELD,
        "version 9 requires recipe knowledge");
    std::string crlf; for (char c : canonical) { if (c == '\n') crlf.push_back('\r'); crlf.push_back(c); }
    test.Expect(PlayerSaveTextCodec::Decode(crlf).IsSuccess(), "CRLF decodes");
    test.Expect(PlayerSaveTextCodec::Decode(canonical.substr(0, canonical.size()-1)).IsSuccess(), "missing final newline decodes");
    std::string mixedNewlines = canonical;
    mixedNewlines.replace(mixedNewlines.find('\n'), 1, "\r\n");
    test.Expect(PlayerSaveTextCodec::Decode(mixedNewlines).IsSuccess(), "per-line LF and CRLF styles may be mixed deterministically");
    std::string reordered = Replace(canonical,
        "skill.ATTACK=0\nskill.DEFENCE=0\nskill.WOODCUTTING=1200\nskill.MINING=500\nskill.SMITHING=300\n",
        "skill.SMITHING=300\nskill.MINING=500\nskill.WOODCUTTING=1200\nskill.DEFENCE=0\nskill.ATTACK=0\n");
    auto reorderResult = PlayerSaveTextCodec::Decode(reordered);
    test.Expect(reorderResult.IsSuccess(), "noncanonical middle ordering decodes");
    test.Expect(reorderResult.IsSuccess() && Encode(*reorderResult.GetSaveData()) == canonical, "re-encoding canonicalizes order");
    std::vector<std::string> canonicalLines;
    for (std::size_t start = 0; start < canonical.size();)
    {
        const std::size_t end = canonical.find('\n', start);
        if (end == std::string::npos) break;
        canonicalLines.push_back(canonical.substr(start, end - start));
        start = end + 1;
    }
    std::reverse(canonicalLines.begin() + 1, canonicalLines.end() - 1);
    std::string fullyReorderedCrlf;
    for (std::size_t i = 0; i < canonicalLines.size(); ++i)
    {
        if (i != 0) fullyReorderedCrlf += "\r\n";
        fullyReorderedCrlf += canonicalLines[i];
    }
    const auto fullCanonicalization = PlayerSaveTextCodec::Decode(fullyReorderedCrlf);
    test.Expect(!fullCanonicalization.IsSuccess(),
                "Version 4 rejects globally reordered quest records");
    test.Expect(fullCanonicalization.Contains(PlayerSaveTextIssueCode::INVALID_COUNT) ||
                    fullCanonicalization.Contains(PlayerSaveTextIssueCode::MISSING_FIELD),
                "Incorrect quest order reports a schema issue");
    const auto secondCanonicalization = PlayerSaveTextCodec::Decode(canonical);
    test.Expect(secondCanonicalization.IsSuccess() && Encode(*secondCanonicalization.GetSaveData()) == canonical,
                "canonical decode encode remains byte-identical");

    Rejects(test, "", PlayerSaveTextIssueCode::EMPTY_INPUT, "empty input");
    Rejects(test, "\xEF\xBB\xBF" + canonical, PlayerSaveTextIssueCode::INVALID_HEADER, "BOM");
    Rejects(test, Replace(canonical,"GAMEENGINE_PLAYER_SAVE","gameengine_player_save"), PlayerSaveTextIssueCode::INVALID_HEADER, "wrong header case");
    Rejects(test, Replace(canonical,"END_GAMEENGINE_PLAYER_SAVE\n",""), PlayerSaveTextIssueCode::INVALID_END_MARKER, "missing end");
    Rejects(test, Replace(canonical,"END_GAMEENGINE_PLAYER_SAVE","end_gameengine_player_save"), PlayerSaveTextIssueCode::INVALID_END_MARKER, "wrong end-marker case");
    Rejects(test, Replace(canonical,"END_GAMEENGINE_PLAYER_SAVE","END_GAMEENGINE_PLAYER_SAVE "), PlayerSaveTextIssueCode::INVALID_END_MARKER, "spaced end marker");
    Rejects(test, canonical + "x\n", PlayerSaveTextIssueCode::DATA_AFTER_END_MARKER, "data after end");
    Rejects(test, Replace(canonical,"position_x=3\n","GAMEENGINE_PLAYER_SAVE\nposition_x=3\n"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "repeated middle header");
    Rejects(test, Replace(canonical,"position_x=3\n","END_GAMEENGINE_PLAYER_SAVE\nposition_x=3\n"), PlayerSaveTextIssueCode::DATA_AFTER_END_MARKER, "early end marker");
    Rejects(test, Replace(canonical,"position_x=3\n","END_GAMEENGINE_PLAYER_SAVE\nEND_GAMEENGINE_PLAYER_SAVE\nposition_x=3\n"), PlayerSaveTextIssueCode::DATA_AFTER_END_MARKER, "multiple end markers");
    Rejects(test, "\n" + canonical, PlayerSaveTextIssueCode::INVALID_HEADER, "blank before header");
    Rejects(test, Replace(canonical,"position_x=3\n","position_x=3\n\n"), PlayerSaveTextIssueCode::EMPTY_LINE, "blank data line");
    Rejects(test, canonical + "\n", PlayerSaveTextIssueCode::DATA_AFTER_END_MARKER, "blank after end");
    Rejects(test, canonical.substr(0,3) + std::string(1,'\0') + canonical.substr(4), PlayerSaveTextIssueCode::EMBEDDED_NULL, "embedded NUL");
    Rejects(test, Replace(canonical,"position_x=3\n","position_x=3\rposition_y=2\n"), PlayerSaveTextIssueCode::INVALID_LINE_ENDING, "bare CR");
    Rejects(test, Replace(canonical,"position_x=3\n","position_x=3\r\r\n"), PlayerSaveTextIssueCode::INVALID_LINE_ENDING, "double CR");
    Rejects(test, std::string(MAX_PLAYER_SAVE_TEXT_BYTES + 1, 'x'), PlayerSaveTextIssueCode::INPUT_TOO_LARGE, "oversized input");
    auto exactBytes = PlayerSaveTextCodec::Decode(std::string(MAX_PLAYER_SAVE_TEXT_BYTES, 'x'));
    test.Expect(!exactBytes.Contains(PlayerSaveTextIssueCode::INPUT_TOO_LARGE), "exact byte limit passes byte-size gate");
    Rejects(test, "GAMEENGINE_PLAYER_SAVE\n" + std::string(MAX_PLAYER_SAVE_TEXT_LINE_LENGTH+1,'x') + "\nEND_GAMEENGINE_PLAYER_SAVE", PlayerSaveTextIssueCode::LINE_TOO_LONG, "long line");
    auto exactLine = PlayerSaveTextCodec::Decode("GAMEENGINE_PLAYER_SAVE\n" + std::string(MAX_PLAYER_SAVE_TEXT_LINE_LENGTH,'x') + "\nEND_GAMEENGINE_PLAYER_SAVE");
    test.Expect(!exactLine.Contains(PlayerSaveTextIssueCode::LINE_TOO_LONG), "exact line-length limit passes line-size gate");
    std::string many = "GAMEENGINE_PLAYER_SAVE\n"; for (std::size_t i=0;i<MAX_PLAYER_SAVE_TEXT_LINES;++i) many += "x\n";
    Rejects(test, many, PlayerSaveTextIssueCode::TOO_MANY_LINES, "too many lines");
    std::string exactLines = "GAMEENGINE_PLAYER_SAVE\n";
    for (std::size_t i=0;i<MAX_PLAYER_SAVE_TEXT_LINES-2;++i) exactLines += "x\n";
    exactLines += "END_GAMEENGINE_PLAYER_SAVE";
    test.Expect(!PlayerSaveTextCodec::Decode(exactLines).Contains(PlayerSaveTextIssueCode::TOO_MANY_LINES), "exact line-count limit passes line gate");

    Rejects(test, Replace(canonical,"position_x=3","position_x"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "missing equals");
    Rejects(test, Replace(canonical,"position_x=3","position_x==3"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "extra equals");
    Rejects(test, Replace(canonical,"version=14","version==14"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "malformed version extra equals");
    Rejects(test, Replace(canonical,"version=14","version=14=15"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "malformed version value separator");
    Rejects(test, Replace(canonical,"version=14","version="), PlayerSaveTextIssueCode::MALFORMED_RECORD, "empty version value");
    Rejects(test, Replace(canonical,"version=14","=14"), PlayerSaveTextIssueCode::MISSING_FIELD, "empty version key");
    Rejects(test, Replace(canonical,"position_x=3"," position_x=3"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "leading space");
    Rejects(test, Replace(canonical,"position_x=3","position_x=3 "), PlayerSaveTextIssueCode::MALFORMED_RECORD, "trailing space");
    Rejects(test, Replace(canonical,"position_x=3","mystery=3"), PlayerSaveTextIssueCode::UNKNOWN_FIELD, "unknown field");
    Rejects(test, Replace(canonical,"position_x=3","Position_x=3"), PlayerSaveTextIssueCode::UNKNOWN_FIELD, "wrong-case scalar");
    Rejects(test, Replace(canonical,"position_x=3","position_x_extra=3"), PlayerSaveTextIssueCode::UNKNOWN_FIELD, "similar-prefix scalar");
    Rejects(test, Replace(canonical,"position_x=3\n","position_x=3\nposition_x=4\n"), PlayerSaveTextIssueCode::DUPLICATE_FIELD, "duplicate scalar");
    Rejects(test, Replace(canonical,"current_health=87\n",""), PlayerSaveTextIssueCode::MISSING_FIELD, "missing scalar");
    Rejects(test, Replace(canonical,"position_x=3","position_x=\"3\""), PlayerSaveTextIssueCode::INVALID_INTEGER, "quoted integer");
    Rejects(test, Replace(canonical,"position_x=3","position_x=+3"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER, "leading plus");
    Rejects(test, Replace(canonical,"position_x=3","position_x=03"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER, "leading zero");
    Rejects(test, Replace(canonical,"position_x=3","position_x=-0"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER, "negative zero");
    Rejects(test, Replace(canonical,"position_x=3","position_x=-01"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER, "negative leading zero");
    Rejects(test, Replace(canonical,"position_x=3","position_x=1.0"), PlayerSaveTextIssueCode::INVALID_INTEGER, "decimal integer");
    Rejects(test, Replace(canonical,"position_x=3","position_x=1e3"), PlayerSaveTextIssueCode::INVALID_INTEGER, "exponent integer");
    Rejects(test, Replace(canonical,"position_x=3","position_x=0x10"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER, "hex integer");
    Rejects(test, Replace(canonical,"position_x=3","position_x=2147483648"), PlayerSaveTextIssueCode::INTEGER_OUT_OF_RANGE, "integer overflow");
    test.Expect(PlayerSaveTextCodec::Decode(Replace(canonical,"position_x=3","position_x=-2147483648")).IsSuccess(), "INT_MIN position decodes");
    test.Expect(PlayerSaveTextCodec::Decode(Replace(canonical,"position_x=3","position_x=2147483647")).IsSuccess(), "INT_MAX position decodes");
    Rejects(test, Replace(canonical,"version=14","version=15"), PlayerSaveTextIssueCode::UNSUPPORTED_VERSION, "unsupported version");
    Rejects(test, Replace(canonical,"version=14","version=0"), PlayerSaveTextIssueCode::UNSUPPORTED_VERSION, "zero version");
    Rejects(test, Replace(canonical,"version=14","version=-1"), PlayerSaveTextIssueCode::UNSUPPORTED_VERSION, "negative version");
    Rejects(test, Replace(canonical,"version=14","version=2147483647"), PlayerSaveTextIssueCode::UNSUPPORTED_VERSION, "future INT_MAX version");
    Rejects(test, Replace(canonical,"inventory_count=28","inventory_count=999999999"), PlayerSaveTextIssueCode::INVALID_COUNT, "attacker count");
    Rejects(test, Replace(canonical,"skill_count=5","skill_count=05"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER, "noncanonical count");
    Rejects(test, Replace(canonical,"equipment_count=5\n",""), PlayerSaveTextIssueCode::MISSING_FIELD, "missing count");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.00=BRONZE_AXE,1"), PlayerSaveTextIssueCode::INVALID_INVENTORY_INDEX, "noncanonical index");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.28=BRONZE_AXE,1"), PlayerSaveTextIssueCode::INVALID_INVENTORY_INDEX, "out of range index");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.-1=BRONZE_AXE,1"), PlayerSaveTextIssueCode::INVALID_INVENTORY_INDEX, "negative inventory index");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.+1=BRONZE_AXE,1"), PlayerSaveTextIssueCode::INVALID_INVENTORY_INDEX, "plus inventory index");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.=BRONZE_AXE,1"), PlayerSaveTextIssueCode::INVALID_INVENTORY_INDEX, "empty inventory index");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.1.extra=BRONZE_AXE,1"), PlayerSaveTextIssueCode::INVALID_INVENTORY_INDEX, "inventory index suffix");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.0=UNKNOWN,1"), PlayerSaveTextIssueCode::UNKNOWN_ITEM_TOKEN, "unknown inventory item");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1\n","inventory.0=BRONZE_AXE,1\ninventory.0=BRONZE_AXE,1\n"), PlayerSaveTextIssueCode::DUPLICATE_INVENTORY_INDEX, "duplicate inventory index");
    Rejects(test, Replace(canonical,"inventory.27=NONE,0\n",""), PlayerSaveTextIssueCode::MISSING_INVENTORY_INDEX, "missing inventory index");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.0=BRONZE_AXE"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "missing inventory comma");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.0=BRONZE_AXE,1,2"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "extra inventory comma");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.0=,1"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "empty inventory item");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.0=BRONZE_AXE,"), PlayerSaveTextIssueCode::MALFORMED_RECORD, "empty inventory quantity");
    Rejects(test, Replace(canonical,"inventory.2=NONE,0","inventory.2=NONE,1"), PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED, "noncanonical empty inventory");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1","inventory.0=BRONZE_AXE,2"), PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED, "nonstackable quantity");
    Rejects(test, Replace(canonical,"inventory.2=NONE,0","inventory.2=COINS,1"), PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED, "duplicate stackable item");
    Rejects(test, Replace(canonical,"skill.ATTACK=0","skill.attack=0"), PlayerSaveTextIssueCode::UNKNOWN_SKILL_TOKEN, "lowercase skill");
    Rejects(test, Replace(canonical,"skill.ATTACK=0","skill.NONE=0"), PlayerSaveTextIssueCode::UNKNOWN_SKILL_TOKEN, "skill NONE");
    Rejects(test, Replace(canonical,"skill.ATTACK=0\n","skill.ATTACK=0\nskill.ATTACK=0\n"), PlayerSaveTextIssueCode::DUPLICATE_SKILL_RECORD, "duplicate skill record");
    for (const auto &[type, token] : skills)
    {
        const std::string record = "skill." + std::string(token) + "=" +
            (type == SkillType::WOODCUTTING ? "1200" : type == SkillType::MINING ? "500" : type == SkillType::SMITHING ? "300" : "0") + "\n";
        Rejects(test, Replace(canonical, record, ""), PlayerSaveTextIssueCode::MISSING_SKILL_RECORD,
                "missing skill " + std::string(token));
    }
    auto negativeXP = PlayerSaveTextCodec::Decode(Replace(canonical,"skill.ATTACK=0","skill.ATTACK=-1"));
    test.Expect(negativeXP.Contains(PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED) && negativeXP.GetValidationReport().Contains(PlayerSaveValidationCode::NEGATIVE_SKILL_XP), "semantic skill failure retains validation report");
    Rejects(test, Replace(canonical,"equipment.WEAPON=BRONZE_SWORD","equipment.weapon=BRONZE_SWORD"), PlayerSaveTextIssueCode::UNKNOWN_EQUIPMENT_SLOT_TOKEN, "lowercase equipment slot");
    Rejects(test, Replace(canonical,"equipment.HEAD=NONE","equipment.NONE=NONE"), PlayerSaveTextIssueCode::UNKNOWN_EQUIPMENT_SLOT_TOKEN, "equipment NONE slot");
    Rejects(test, Replace(canonical,"equipment.HEAD=NONE","equipment.COUNT=NONE"), PlayerSaveTextIssueCode::UNKNOWN_EQUIPMENT_SLOT_TOKEN, "equipment COUNT slot");
    Rejects(test, Replace(canonical,"equipment.HEAD=NONE\n","equipment.HEAD=NONE\nequipment.HEAD=NONE\n"), PlayerSaveTextIssueCode::DUPLICATE_EQUIPMENT_SLOT_RECORD, "duplicate equipment record");
    for (const auto &[type, token] : slots)
    {
        const std::string item = type == EquipmentSlotType::WEAPON ? "BRONZE_SWORD" :
            type == EquipmentSlotType::SHIELD ? "WOODEN_SHIELD" : "NONE";
        Rejects(test, Replace(canonical, "equipment." + std::string(token) + "=" + item + "\n", ""),
                PlayerSaveTextIssueCode::MISSING_EQUIPMENT_SLOT_RECORD, "missing equipment " + std::string(token));
    }
    Rejects(test, Replace(canonical,"equipment.HEAD=NONE","equipment.HEAD=BRONZE_SWORD"), PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED, "wrong-slot equipment");
    std::string unmetRequirement = Replace(canonical,"equipment.WEAPON=BRONZE_SWORD","equipment.WEAPON=STEEL_AXE");
    unmetRequirement = Replace(unmetRequirement, "skill.WOODCUTTING=1200", "skill.WOODCUTTING=0");
    Rejects(test, unmetRequirement, PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED, "unmet equipment requirement");
    test.Expect(PlayerSaveTextCodec::Decode(Replace(canonical,"skill.ATTACK=0","skill.ATTACK=2147483647")).IsSuccess(), "INT_MAX XP decodes exactly");
    test.Expect(PlayerSaveTextCodec::Decode(Replace(canonical,"inventory.1=COINS,150","inventory.1=COINS,2147483647")).IsSuccess(), "INT_MAX stack quantity decodes exactly");

    std::string nonAsciiHeader = canonical; nonAsciiHeader[0] = static_cast<char>(0xC3);
    Rejects(test, nonAsciiHeader, PlayerSaveTextIssueCode::INVALID_HEADER, "non-ASCII header");
    Rejects(test, Replace(canonical,"position_x=3",std::string("position_") + static_cast<char>(0xFF) + "=3"), PlayerSaveTextIssueCode::UNKNOWN_FIELD, "non-ASCII key");
    Rejects(test, Replace(canonical,"inventory.0=BRONZE_AXE,1",std::string("inventory.0=BRONZE_") + static_cast<char>(0xFF) + ",1"), PlayerSaveTextIssueCode::UNKNOWN_ITEM_TOKEN, "non-ASCII token");
    Rejects(test, Replace(canonical,"position_x=3",std::string("position_x=") + static_cast<char>(0xFF)), PlayerSaveTextIssueCode::INVALID_INTEGER, "non-ASCII integer");

    const auto badLine = PlayerSaveTextCodec::Decode(Replace(canonical,"position_x=3","position_x=+3"));
    test.Expect(!badLine.GetIssues().empty() && badLine.GetIssues().front().lineNumber == 3, "syntax issue reports one-based source line");

    Player original(40, PlayerInitializationMode::EMPTY);
    original.GetPosition().SetPosition(9, -4);
    auto originalSlots = original.GetInventory().GetSlots();
    originalSlots[0].SetItem(ItemType::COINS, 77);
    original.GetInventory().TryReplaceSlotsAtomically(originalSlots);
    PlayerSaveData captured = PlayerSaveState::Capture(original);
    const std::string first = Encode(captured);
    auto roundTrip = PlayerSaveTextCodec::Decode(first);
    PlayerSaveValidationReport restoreReport;
    auto restored = PlayerSaveState::TryCreatePlayer(999, *roundTrip.GetSaveData(), restoreReport);
    test.Expect(restored && restored->GetID() == 999, "decoded save reconstructs with separate runtime ID");
    test.Expect(restored && Encode(PlayerSaveState::Capture(*restored)) == first, "full Player round-trip is byte-identical");
    test.Expect(restored && restored->GetStatusEffectManager().GetActiveEffects().empty(), "status effects remain excluded");

    Player boosted(41, PlayerInitializationMode::EMPTY);
    const StatusEffectDefinition healthBoost{
        StatusEffectType::MAX_HEALTH_BOOST, 10, StatusEffectModifiers{0, 0, 0, 50}};
    test.Expect(boosted.GetStatusEffectManager().Apply(healthBoost, 0), "temporary health fixture applies effect");
    boosted.RefreshDerivedState();
    boosted.Heal(50);
    const PlayerSaveData boostedCapture = PlayerSaveState::Capture(boosted);
    const std::string boostedText = Encode(boostedCapture);
    const auto boostedDecode = PlayerSaveTextCodec::Decode(boostedText);
    test.Expect(boostedDecode.IsSuccess() && boostedDecode.GetSaveData()->currentHealth == 150,
                "codec preserves positive temporary over-base health exactly");
    PlayerSaveValidationReport boostedRestoreReport;
    auto normalizedPlayer = PlayerSaveState::TryCreatePlayer(1000, *boostedDecode.GetSaveData(), boostedRestoreReport);
    test.Expect(normalizedPlayer && normalizedPlayer->GetCurrentHealth() == 100,
                "reconstruction normalizes temporary over-maximum health");
    test.Expect(normalizedPlayer && Encode(PlayerSaveState::Capture(*normalizedPlayer)) != boostedText,
                "temporary-health normalization intentionally changes reconstructed encoding");

    const auto v13 = PlayerSaveTextCodec::Decode(historicalV13);
    test.Expect(v13.IsSuccess() && v13.GetSaveData()->introductoryEncounterHealth == 10 &&
        Encode(*v13.GetSaveData()) == canonical, "frozen v13 migrates to v14");
    const auto v13Safe = PlayerSaveTextCodec::Decode(Replace(historicalV13,
        "tutorial_step=0", "tutorial_step=7"));
    test.Expect(v13Safe.IsSuccess() && v13Safe.GetSaveData()->introductoryEncounterHealth == 10,
        "legacy combat checkpoint starts with full practice health");
    Rejects(test, Replace(canonical, "version=14", "version=13"),
        PlayerSaveTextIssueCode::UNKNOWN_FIELD, "v13 rejects v14-only field");
    Rejects(test, Replace(canonical, "introductory_encounter_health=10\n", ""),
        PlayerSaveTextIssueCode::MISSING_FIELD, "v14 requires encounter health");
    Rejects(test, Replace(canonical, "introductory_encounter_health=10\n",
        "introductory_encounter_health=10\nintroductory_encounter_health=10\n"),
        PlayerSaveTextIssueCode::DUPLICATE_FIELD, "duplicate encounter health");
    for (const auto *invalidHealth : {"0", "-1", "11", "2147483647"})
        Rejects(test, Replace(canonical, "introductory_encounter_health=10",
            std::string("introductory_encounter_health=") + invalidHealth),
            PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED, "out of range encounter health");
    Rejects(test, Replace(canonical, "introductory_encounter_health=10",
        "introductory_encounter_health=01"), PlayerSaveTextIssueCode::NON_CANONICAL_INTEGER,
        "noncanonical encounter integer");
    Rejects(test, Replace(canonical, "introductory_encounter_health=10",
        "introductory_encounter_health=9"), PlayerSaveTextIssueCode::SAVE_DATA_VALIDATION_FAILED,
        "partial encounter before safe combat");
    for (int hp = 1; hp <= 10; ++hp)
    {
        PlayerSaveData encounterSave = ValidSave();
        encounterSave.tutorialStep = TutorialStep::SAFE_COMBAT;
        encounterSave.introductoryEncounterHealth = hp;
        const auto bytes = Encode(encounterSave);
        const auto decodedEncounter = PlayerSaveTextCodec::Decode(bytes);
        test.Expect(decodedEncounter.IsSuccess(), "safe combat accepts canonical remaining health");
        if (!decodedEncounter.IsSuccess()) continue;
        PlayerSaveValidationReport encounterReport;
        auto character = PlayerSaveState::TryCreatePlayer(700, *decodedEncounter.GetSaveData(),
            encounterReport);
        test.Expect(character && character->GetIntroductoryEncounter().GetRemainingHealth() == hp,
            "reload restores exact damage budget");
        if (!character) continue;
        test.Expect(Encode(PlayerSaveState::Capture(*character)) == bytes,
            "encounter recapture is byte-identical");
        auto &encounter = character->GetIntroductoryEncounter();
        test.Expect(!encounter.CanAttack(TutorialStep::SAFE_COMBAT, 700, 701, hp, 10),
            "save does not restore transient binding");
        test.Expect(encounter.TryBind(TutorialStep::SAFE_COMBAT, 700, 701, hp, 10),
            "restored encounter binds fresh target");
        test.Expect(encounter.RecordCommittedDamage(TutorialStep::SAFE_COMBAT,
            700, 701, hp, 0, 10, hp) == IntroductoryEncounterState::DamageCommit::DEFEATED,
            "restored budget can be exhausted once");
        EncodeRejectsUnchanged(test, PlayerSaveState::Capture(*character),
            "half-committed defeat");
        test.Expect(encounter.TryUnbind(700, 701) && character->GetTutorialState().Advance(),
            "defeat retirement and tutorial advancement");
        const auto completed = PlayerSaveTextCodec::Decode(Encode(PlayerSaveState::Capture(*character)));
        test.Expect(completed.IsSuccess() && completed.GetSaveData()->introductoryEncounterHealth == 10 &&
            completed.GetSaveData()->tutorialStep == TutorialStep::LOOT_AND_BANK,
            "committed defeat saves canonical next checkpoint");
    }

    return test.Finish();
}
