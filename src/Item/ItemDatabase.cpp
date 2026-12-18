#include "ItemDatabase.h"

const std::vector<ItemType> &
ItemDatabase::GetAllItemTypes()
{
    static const std::vector<ItemType> itemTypes{
        ItemType::LOG,
        ItemType::OAK_LOG,
        ItemType::WILLOW_LOG,
        ItemType::COPPER_ORE,
        ItemType::TIN_ORE,
        ItemType::IRON_ORE,
        ItemType::COAL,
        ItemType::BRONZE_BAR,
        ItemType::IRON_BAR,
        ItemType::STEEL_BAR,
        ItemType::COINS,
        ItemType::COOKED_MEAT,
        ItemType::BRONZE_AXE,
        ItemType::IRON_AXE,
        ItemType::STEEL_AXE,
        ItemType::BRONZE_PICKAXE,
        ItemType::IRON_PICKAXE,
        ItemType::STEEL_PICKAXE,
        ItemType::BRONZE_SWORD,
        ItemType::DEVELOPER_GODSWORD,
        ItemType::WOODEN_SHIELD,
        ItemType::WOODEN_PLANKS,
        ItemType::HEALING_TONIC,
        ItemType::LOANED_AXE,
        ItemType::LOANED_PICKAXE};

    return itemTypes;
}

const ItemDefinition &ItemDatabase::Get(
    ItemType itemType)
{
    static const ItemDefinition none{
        ItemType::NONE,
        "None",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition log{
        ItemType::LOG,
        "Log",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition oakLog{
        ItemType::OAK_LOG,
        "Oak log",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition willowLog{
        ItemType::WILLOW_LOG,
        "Willow log",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition copperOre{
        ItemType::COPPER_ORE,
        "Copper ore",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition tinOre{
        ItemType::TIN_ORE,
        "Tin ore",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition ironOre{
        ItemType::IRON_ORE,
        "Iron ore",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition coal{
        ItemType::COAL,
        "Coal",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition bronzeBar{
        ItemType::BRONZE_BAR,
        "Bronze bar",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition ironBar{
        ItemType::IRON_BAR,
        "Iron bar",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition steelBar{
        ItemType::STEEL_BAR,
        "Steel bar",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition coins{
        ItemType::COINS,
        "Coins",
        true,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition cookedMeat{
        ItemType::COOKED_MEAT,
        "Cooked meat",
        false,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0,
        StatBlock(),
        FoodDefinition{5}};

    static const ItemDefinition bronzeAxe{
        ItemType::BRONZE_AXE,
        "Bronze axe",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::AXE,
        SkillType::WOODCUTTING,
        1,
        5};

    static const ItemDefinition ironAxe{
        ItemType::IRON_AXE,
        "Iron axe",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::AXE,
        SkillType::WOODCUTTING,
        5,
        4};

    static const ItemDefinition steelAxe{
        ItemType::STEEL_AXE,
        "Steel axe",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::AXE,
        SkillType::WOODCUTTING,
        10,
        3};

    static const ItemDefinition bronzePickaxe{
        ItemType::BRONZE_PICKAXE,
        "Bronze pickaxe",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::PICKAXE,
        SkillType::MINING,
        1,
        5};

    static const ItemDefinition ironPickaxe{
        ItemType::IRON_PICKAXE,
        "Iron pickaxe",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::PICKAXE,
        SkillType::MINING,
        5,
        4};

    static const ItemDefinition steelPickaxe{
        ItemType::STEEL_PICKAXE,
        "Steel pickaxe",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::PICKAXE,
        SkillType::MINING,
        10,
        3};

    static const ItemDefinition bronzeSword{
        ItemType::BRONZE_SWORD,
        "Bronze sword",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0,
        []
        {
            StatBlock bonuses;
            bonuses.Set(
                StatType::ATTACK_ACCURACY,
                3);
            bonuses.Set(
                StatType::MELEE_STRENGTH,
                4);
            return bonuses;
        }()};

    static const ItemDefinition developerGodsword{
        ItemType::DEVELOPER_GODSWORD,
        "Developer Godsword",
        false,
        EquipmentSlotType::WEAPON,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0,
        []
        {
            StatBlock bonuses;
            bonuses.Set(
                StatType::ATTACK_ACCURACY,
                150);
            bonuses.Set(
                StatType::MELEE_STRENGTH,
                140);
            return bonuses;
        }()};

    static const ItemDefinition woodenShield{
        ItemType::WOODEN_SHIELD,
        "Wooden shield",
        false,
        EquipmentSlotType::SHIELD,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0,
        []
        {
            StatBlock bonuses;
            bonuses.Set(
                StatType::DEFENCE,
                3);
            bonuses.Set(
                StatType::MAX_HEALTH,
                5);
            return bonuses;
        }()};

    static const ItemDefinition woodenPlanks{
        ItemType::WOODEN_PLANKS,
        "Wooden planks",
        true,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0};

    static const ItemDefinition healingTonic{
        ItemType::HEALING_TONIC,
        "Healing tonic",
        true,
        EquipmentSlotType::NONE,
        ToolType::NONE,
        SkillType::NONE,
        0,
        0,
        StatBlock(),
        FoodDefinition{12}};

    // Recovery-only equipment: slower than ordinary Bronze.
    static const ItemDefinition loanedAxe{
        ItemType::LOANED_AXE, "Loaned axe", false,
        EquipmentSlotType::WEAPON, ToolType::AXE,
        SkillType::WOODCUTTING, 1, 6};
    static const ItemDefinition loanedPickaxe{
        ItemType::LOANED_PICKAXE, "Loaned pickaxe", false,
        EquipmentSlotType::WEAPON, ToolType::PICKAXE,
        SkillType::MINING, 1, 6};

    switch (itemType)
    {
    case ItemType::LOG:
        return log;

    case ItemType::OAK_LOG:
        return oakLog;

    case ItemType::WILLOW_LOG:
        return willowLog;

    case ItemType::COPPER_ORE:
        return copperOre;

    case ItemType::TIN_ORE:
        return tinOre;

    case ItemType::IRON_ORE:
        return ironOre;

    case ItemType::COAL:
        return coal;

    case ItemType::BRONZE_BAR:
        return bronzeBar;

    case ItemType::IRON_BAR:
        return ironBar;

    case ItemType::STEEL_BAR:
        return steelBar;

    case ItemType::COINS:
        return coins;

    case ItemType::COOKED_MEAT:
        return cookedMeat;

    case ItemType::BRONZE_AXE:
        return bronzeAxe;

    case ItemType::IRON_AXE:
        return ironAxe;

    case ItemType::STEEL_AXE:
        return steelAxe;

    case ItemType::BRONZE_PICKAXE:
        return bronzePickaxe;

    case ItemType::IRON_PICKAXE:
        return ironPickaxe;

    case ItemType::STEEL_PICKAXE:
        return steelPickaxe;

    case ItemType::BRONZE_SWORD:
        return bronzeSword;

    case ItemType::DEVELOPER_GODSWORD:
        return developerGodsword;

    case ItemType::WOODEN_SHIELD:
        return woodenShield;

    case ItemType::WOODEN_PLANKS:
        return woodenPlanks;

    case ItemType::HEALING_TONIC:
        return healingTonic;

    case ItemType::LOANED_AXE:
        return loanedAxe;
    case ItemType::LOANED_PICKAXE:
        return loanedPickaxe;
    case ItemType::NONE:
    default:
        return none;
    }
}
