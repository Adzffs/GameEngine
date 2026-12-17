#pragma once

#include "../Equipment/EquipmentSlotType.h"
#include "../Inventory/Inventory.h"
#include "../Inventory/ItemType.h"
#include "../Skills/SkillType.h"
#include "../Quest/QuestState.h"
#include "../Quest/QuestId.h"
#include "../Tutorial/IntroductoryEncounterState.h"
#include "../Combat/CombatStyle.h"
#include "../Recipe/RecipeType.h"

#include <array>
#include <vector>

inline constexpr int CURRENT_PLAYER_SAVE_VERSION = 14;

struct SavedInventorySlot
{
    ItemType itemType = ItemType::NONE;
    int quantity = 0;
};

struct SavedSkillXP
{
    SkillType skillType = SkillType::NONE;
    int xp = 0;
};

struct SavedEquipmentSlot
{
    EquipmentSlotType slotType = EquipmentSlotType::NONE;
    ItemType itemType = ItemType::NONE;
};

struct SavedQuestRecord
{
    QuestId id = QuestId::NONE;
    QuestState state = QuestState::UNAVAILABLE;
    int progress = 0;
};

struct SavedBankEntry
{
    ItemType itemType = ItemType::NONE;
    int quantity = 0;
};

struct SavedRecoveryPile
{
    bool active = false;
    int positionX = 0;
    int positionY = 0;
    int remainingTicks = 0;
    std::vector<SavedBankEntry> items;
};

struct PlayerSaveData
{
    int version = CURRENT_PLAYER_SAVE_VERSION;
    int positionX = 0;
    int positionY = 0;
    int currentHealth = 1;
    std::array<SavedInventorySlot, Inventory::SlotCount> inventorySlots{};
    std::vector<SavedSkillXP> skills;
    std::vector<SavedEquipmentSlot> equipment;
    std::vector<SavedQuestRecord> quests;
    std::vector<SavedBankEntry> bank;
    TutorialStep tutorialStep = TutorialStep::MEET_GUIDE;
    bool tutorialSkipped = false;
    CombatStyle combatStyle = CombatStyle::ACCURATE;
    std::vector<RecipeType> knownRecipes;
    SavedRecoveryPile recoveryPile;
    int introductoryEncounterHealth = IntroductoryEncounterState::MaximumHealth;
};
