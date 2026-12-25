#include "ContentValidator.h"
#include <algorithm>

#include "../Equipment/EquipmentSlotType.h"
#include "../Item/ItemDatabase.h"
#include "../Item/ItemTagDatabase.h"
#include "../Item/ToolType.h"
#include "../Recipe/RecipeDatabase.h"
#include "../Recipe/CraftingRecipeMatcher.h"
#include "../Recipe/RecipeIngredient.h"
#include "../Requirement/RequirementEvaluator.h"
#include "../Reward/RewardTableRegistry.h"
#include "../NPC/NpcDefinitionDatabase.h"
#include "../NPC/NpcSpawnDatabase.h"
#include "../Dialogue/DialogueDefinitionDatabase.h"
#include "../Shop/ShopDefinitionDatabase.h"
#include "../Economy/EconomyBalanceModel.h"
#include "../Quest/QuestDefinitionDatabase.h"
#include "../Skills/SkillType.h"
#include "../Stats/StatType.h"
#include "../World/Map.h"
#include "../World/Object/Resource/DepletedVisualType.h"
#include "../World/Object/Resource/ResourceDatabase.h"
#include "../World/Object/Station/StationType.h"

#include <limits>
#include <map>
#include <set>
#include <string>
#include <tuple>

namespace
{
    using GridPosition = std::pair<int, int>;

    bool IsKnownSkillType(SkillType skillType)
    {
        return skillType != SkillType::NONE &&
               RequirementSystem::GetSkillName(skillType).has_value();
    }

    bool IsValidEquipmentSlot(EquipmentSlotType equipmentSlotType)
    {
        switch (equipmentSlotType)
        {
        case EquipmentSlotType::HEAD:
        case EquipmentSlotType::BODY:
        case EquipmentSlotType::LEGS:
        case EquipmentSlotType::WEAPON:
        case EquipmentSlotType::SHIELD:
            return true;

        case EquipmentSlotType::NONE:
        case EquipmentSlotType::COUNT:
        default:
            return false;
        }
    }

    bool IsValidToolType(ToolType toolType)
    {
        switch (toolType)
        {
        case ToolType::AXE:
        case ToolType::PICKAXE:
            return true;

        case ToolType::NONE:
        default:
            return false;
        }
    }

    bool IsValidStationType(StationType stationType)
    {
        return stationType == StationType::FURNACE ||
               stationType == StationType::CRAFTING_TABLE ||
               stationType == StationType::BANK;
    }

    bool IsValidCraftingPatternType(
        CraftingPatternType patternType)
    {
        return patternType == CraftingPatternType::NONE ||
               patternType == CraftingPatternType::SHAPELESS ||
               patternType == CraftingPatternType::SHAPED;
    }

    bool IsValidDepletedVisualType(DepletedVisualType visualType)
    {
        return visualType == DepletedVisualType::STUMP ||
               visualType == DepletedVisualType::ROCK_RUBBLE;
    }

    bool IsValidItemType(ItemType itemType)
    {
        if (itemType == ItemType::NONE)
        {
            return false;
        }

        return ItemDatabase::Get(itemType).GetItemType() == itemType;
    }

    std::string ItemTypeToString(ItemType itemType)
    {
        switch (itemType)
        {
        case ItemType::NONE:
            return "NONE";
        case ItemType::LOG:
            return "LOG";
        case ItemType::OAK_LOG:
            return "OAK_LOG";
        case ItemType::WILLOW_LOG:
            return "WILLOW_LOG";
        case ItemType::COPPER_ORE:
            return "COPPER_ORE";
        case ItemType::TIN_ORE:
            return "TIN_ORE";
        case ItemType::IRON_ORE:
            return "IRON_ORE";
        case ItemType::COAL:
            return "COAL";
        case ItemType::BRONZE_BAR:
            return "BRONZE_BAR";
        case ItemType::IRON_BAR:
            return "IRON_BAR";
        case ItemType::STEEL_BAR:
            return "STEEL_BAR";
        case ItemType::COINS:
            return "COINS";
        case ItemType::COOKED_MEAT:
            return "COOKED_MEAT";
        case ItemType::BRONZE_AXE:
            return "BRONZE_AXE";
        case ItemType::IRON_AXE:
            return "IRON_AXE";
        case ItemType::STEEL_AXE:
            return "STEEL_AXE";
        case ItemType::BRONZE_PICKAXE:
            return "BRONZE_PICKAXE";
        case ItemType::IRON_PICKAXE:
            return "IRON_PICKAXE";
        case ItemType::STEEL_PICKAXE:
            return "STEEL_PICKAXE";
        case ItemType::BRONZE_SWORD:
            return "BRONZE_SWORD";
        case ItemType::DEVELOPER_GODSWORD:
            return "DEVELOPER_GODSWORD";
        case ItemType::WOODEN_SHIELD:
            return "WOODEN_SHIELD";
        case ItemType::WOODEN_PLANKS:
            return "WOODEN_PLANKS";
        case ItemType::HEALING_TONIC:
            return "HEALING_TONIC";
        case ItemType::LOANED_AXE:
            return "LOANED_AXE";
        case ItemType::LOANED_PICKAXE:
            return "LOANED_PICKAXE";
        }

        return "UNKNOWN_ITEM";
    }

    std::string ResourceTypeToString(ResourceType resourceType)
    {
        switch (resourceType)
        {
        case ResourceType::NORMAL_TREE:
            return "NORMAL_TREE";
        case ResourceType::OAK_TREE:
            return "OAK_TREE";
        case ResourceType::WILLOW_TREE:
            return "WILLOW_TREE";
        case ResourceType::COPPER_ROCK:
            return "COPPER_ROCK";
        case ResourceType::TIN_ROCK:
            return "TIN_ROCK";
        case ResourceType::IRON_ROCK:
            return "IRON_ROCK";
        case ResourceType::COAL_ROCK:
            return "COAL_ROCK";
        }

        return "UNKNOWN_RESOURCE";
    }

    std::string RecipeTypeToString(RecipeType recipeType)
    {
        switch (recipeType)
        {
        case RecipeType::NONE:
            return "NONE";
        case RecipeType::BRONZE_BAR:
            return "BRONZE_BAR";
        case RecipeType::IRON_BAR:
            return "IRON_BAR";
        case RecipeType::STEEL_BAR:
            return "STEEL_BAR";
        case RecipeType::WOODEN_PLANKS:
            return "WOODEN_PLANKS";
        case RecipeType::WOODEN_SHIELD:
            return "WOODEN_SHIELD";
        case RecipeType::BRONZE_AXE: return "BRONZE_AXE";
        case RecipeType::IRON_AXE: return "IRON_AXE";
        case RecipeType::STEEL_AXE: return "STEEL_AXE";
        case RecipeType::BRONZE_PICKAXE: return "BRONZE_PICKAXE";
        case RecipeType::IRON_PICKAXE: return "IRON_PICKAXE";
        case RecipeType::STEEL_PICKAXE: return "STEEL_PICKAXE";
        case RecipeType::BRONZE_SWORD: return "BRONZE_SWORD";
        case RecipeType::OAK_PLANKS: return "OAK_PLANKS";
        case RecipeType::WILLOW_PLANKS: return "WILLOW_PLANKS";
        }

        return "UNKNOWN_RECIPE";
    }

    std::string RewardTableTypeToString(RewardTableType rewardTableType)
    {
        switch (rewardTableType)
        {
        case RewardTableType::NONE:
            return "NONE";
        case RewardTableType::DEVELOPMENT_MONSTER:
            return "DEVELOPMENT_MONSTER";
        case RewardTableType::AGGRESSIVE_MONSTER:
            return "AGGRESSIVE_MONSTER";
        case RewardTableType::DURABLE_MONSTER:
            return "DURABLE_MONSTER";
        case RewardTableType::ELITE_MONSTER:
            return "ELITE_MONSTER";
        }

        return "UNKNOWN_REWARD_TABLE";
    }

    std::string PositionToString(int x, int y)
    {
        return "(" + std::to_string(x) + "," + std::to_string(y) + ")";
    }

    void ValidateDefinitionRequirements(
        const std::string &category,
        const std::string &contentID,
        const std::vector<RequirementSystem::Requirement> &requirements,
        ContentValidationReport &report)
    {
        for (int index = 0;
             index < static_cast<int>(requirements.size());
             ++index)
        {
            RequirementSystem::RequirementResult requirementResult =
                RequirementSystem::RequirementEvaluator::ValidateDefinition(
                    requirements[index]);

            if (!requirementResult.satisfied)
            {
                report.AddError(
                    category,
                    contentID,
                    "definition requirement[" + std::to_string(index) + "] is invalid");
            }
        }
    }
}

ContentValidationReport ContentValidator::ValidateAll()
{
    ContentValidationReport report;

    ValidateAllItems(report);
    ValidateAllResources(report);
    ValidateAllRecipes(report);
    ValidateAllRewardTables(report);
    std::set<ShopId> registeredShopIds;
    for (ShopId shopId : ShopDefinitionDatabase::GetAllShopIds())
    {
        if (!registeredShopIds.insert(shopId).second)
        {
            report.AddError("ShopDefinition", "duplicate", "registered shop ID must be unique");
            continue;
        }
        const ShopDefinition *shop = ShopDefinitionDatabase::TryGet(shopId);
        if (shop == nullptr)
            report.AddError("ShopDefinition", "missing", "registered shop must resolve");
        else
            AppendShopDefinitionValidation(shopId, *shop, report);
    }
    std::vector<std::pair<DialogueId, const DialogueDefinition *>> dialogueRegistrations;
    for (DialogueId dialogueId : DialogueDefinitionDatabase::GetAllDialogueIds())
        dialogueRegistrations.emplace_back(dialogueId, DialogueDefinitionDatabase::TryGet(dialogueId));
    const ContentValidationReport dialogueReport = ValidateDialogueRegistrations(dialogueRegistrations);
    for (const ContentValidationIssue &issue : dialogueReport.GetIssues())
        report.AddError(issue.category, issue.contentID, issue.message);
    ContentValidationReport questReport =
        ValidateQuestDefinitions(QuestDefinitionDatabase::GetAll());
    for (const ContentValidationIssue &issue : questReport.GetIssues())
        report.AddError(issue.category, issue.contentID, issue.message);
    ValidateStarterWorldContent(report);

    return report;
}

ContentValidationReport ContentValidator::ValidateQuestDefinition(
    const QuestDefinition &definition)
{
    ContentValidationReport report;
    AppendQuestDefinitionValidation(definition, report);
    return report;
}

ContentValidationReport ContentValidator::ValidateQuestDefinitions(
    const std::vector<QuestDefinition> &definitions)
{
    ContentValidationReport report;
    if (!QuestDefinitionDatabase::IsValidCatalogue(definitions))
        report.AddError("QuestDefinition", "catalogue",
            "quest catalogue must be non-empty, unique, valid and ordered");
    for (const QuestDefinition &definition : definitions)
        AppendQuestDefinitionValidation(definition, report);
    return report;
}

void ContentValidator::AppendQuestDefinitionValidation(
    const QuestDefinition &definition,
    ContentValidationReport &report)
{
    const std::string contentID = std::to_string(static_cast<int>(definition.id));
    if (!QuestDefinitionDatabase::IsValidDefinition(definition))
        report.AddError("QuestDefinition", contentID,
            "quest definition fields are invalid");
    const auto isTalkable = [](const NpcDefinition *npc)
    {
        return npc != nullptr && npc->kind == NpcKind::FRIENDLY &&
            std::find(npc->interactions.begin(), npc->interactions.end(),
                NpcInteractionType::TALK) != npc->interactions.end() &&
            DialogueDefinitionDatabase::TryGet(npc->dialogueId) != nullptr;
    };
    const auto validateRecipient = [&](NpcType type, DialogueId dialogueId,
        DialogueNodeId nodeId, const std::string &role)
    {
        const NpcDefinition *npc = NpcDefinitionDatabase::TryGet(type);
        if (!isTalkable(npc))
            report.AddError("QuestDefinition", contentID,
                role + " must be a known friendly NPC with dialogue");
        if (npc != nullptr && npc->dialogueId != dialogueId)
            report.AddError("QuestDefinition", contentID,
                role + " dialogue must match the NPC's registered dialogue");
        if (DialogueDefinitionDatabase::TryGet(dialogueId) == nullptr ||
            DialogueDefinitionDatabase::TryGetNode(dialogueId, nodeId) == nullptr)
            report.AddError("QuestDefinition", contentID,
                role + " dialogue node must resolve");
    };
    validateRecipient(definition.giver.npcType, definition.giver.dialogueId,
        definition.giver.interactionNodeId, "quest giver");
    const auto &alternate = definition.alternateCompletion;
    if (alternate.npcType != NpcType::NONE)
        validateRecipient(alternate.npcType, alternate.dialogueId,
            alternate.interactionNodeId, "alternate quest recipient");
    if (definition.objectiveType == QuestObjectiveType::TALK_TO_CHARACTER &&
        !isTalkable(NpcDefinitionDatabase::TryGet(definition.objectiveNpc)))
        report.AddError("QuestDefinition", contentID,
            "talk objective must target a known friendly NPC with dialogue");
}

ContentValidationReport ContentValidator::ValidateItemDefinition(
    ItemType registryItemType,
    const ItemDefinition &definition)
{
    ContentValidationReport report;
    AppendItemValidation(
        registryItemType,
        definition,
        report);
    return report;
}

ContentValidationReport ContentValidator::ValidateResourceDefinition(
    ResourceType registryResourceType,
    const ResourceDefinition &definition)
{
    ContentValidationReport report;
    AppendResourceValidation(
        registryResourceType,
        definition,
        report);
    return report;
}

ContentValidationReport ContentValidator::ValidateRecipeDefinition(
    RecipeType registryRecipeType,
    const RecipeDefinition &definition)
{
    ContentValidationReport report;
    AppendRecipeValidation(
        registryRecipeType,
        definition,
        report);
    return report;
}

ContentValidationReport ContentValidator::ValidateRewardTable(
    RewardTableType rewardTableType,
    const RewardTable &rewardTable)
{
    return ValidateRewardTableEntries(
        rewardTableType,
        rewardTable.GetGuaranteedEntries(),
        rewardTable.GetWeightedEntries(),
        rewardTable.GetTotalWeight());
}

ContentValidationReport ContentValidator::ValidateRewardTableEntries(
    RewardTableType rewardTableType,
    const std::vector<GuaranteedRewardEntry> &guaranteedEntries,
    const std::vector<WeightedRewardEntry> &weightedEntries,
    int storedTotalWeight)
{
    ContentValidationReport report;

    const std::string contentID =
        RewardTableTypeToString(rewardTableType);

    if (rewardTableType == RewardTableType::NONE)
    {
        report.AddError(
            "RewardTable",
            contentID,
            "reward-table type must be real content");
    }

    for (const GuaranteedRewardEntry &entry :
         guaranteedEntries)
    {
        if (!IsValidItemType(entry.itemType))
        {
            report.AddError(
                "RewardTable",
                contentID,
                "guaranteed reward item is invalid");
        }

        if (entry.minimumQuantity < 1 ||
            entry.maximumQuantity < entry.minimumQuantity)
        {
            report.AddError(
                "RewardTable",
                contentID,
                "guaranteed reward quantity range is invalid");
        }
    }

    long long totalWeight = 0;

    for (const WeightedRewardEntry &entry :
         weightedEntries)
    {
        if (!IsValidItemType(entry.itemType))
        {
            report.AddError(
                "RewardTable",
                contentID,
                "weighted reward item is invalid");
        }

        if (entry.minimumQuantity < 1 ||
            entry.maximumQuantity < entry.minimumQuantity)
        {
            report.AddError(
                "RewardTable",
                contentID,
                "weighted reward quantity range is invalid");
        }

        if (entry.weight <= 0)
        {
            report.AddError(
                "RewardTable",
                contentID,
                "weighted reward entry must have positive weight");
        }

        totalWeight += static_cast<long long>(entry.weight);
    }

    if (!weightedEntries.empty() &&
        totalWeight <= 0)
    {
        report.AddError(
            "RewardTable",
            contentID,
            "total weight must be positive when weighted entries exist");
    }

    if (totalWeight > static_cast<long long>(std::numeric_limits<int>::max()))
    {
        report.AddError(
            "RewardTable",
            contentID,
            "total weight overflow is unsafe");
    }
    else if (storedTotalWeight !=
             static_cast<int>(totalWeight))
    {
        report.AddError(
            "RewardTable",
            contentID,
            "stored total weight must match weighted entries");
    }

    if (rewardTableType != RewardTableType::NONE)
    {
        if (guaranteedEntries.empty() &&
            weightedEntries.empty())
        {
            report.AddError(
                "RewardTable",
                contentID,
                "development monster reward table must contain at least one reward");
        }
    }

    return report;
}

ContentValidationReport ContentValidator::ValidateRewardTableRegistration(
    RewardTableType rewardTableType,
    const RewardTable *rewardTable)
{
    ContentValidationReport report;

    if (rewardTableType == RewardTableType::NONE)
    {
        report.AddError(
            "RewardTable",
            RewardTableTypeToString(rewardTableType),
            "reward-table type must be real content");

        return report;
    }

    if (rewardTable == nullptr)
    {
        report.AddError(
            "RewardTable",
            RewardTableTypeToString(rewardTableType),
            "registry mapping is missing");
        return report;
    }

    return ValidateRewardTable(
        rewardTableType,
        *rewardTable);
}

ContentValidationReport ContentValidator::ValidateNpcDefinition(
    const NpcDefinition &definition)
{
    ContentValidationReport report;
    AppendNpcDefinitionValidation(definition, report);
    return report;
}

ContentValidationReport ContentValidator::ValidateShopDefinition(
    ShopId registryShopId, const ShopDefinition &definition)
{
    ContentValidationReport report;
    AppendShopDefinitionValidation(registryShopId, definition, report);
    return report;
}

ContentValidationReport ContentValidator::ValidateShopDefinitions(
    const std::vector<ShopDefinition> &definitions)
{
    ContentValidationReport report;
    std::set<ShopId> ids;
    for (const ShopDefinition &definition : definitions)
    {
        if (!ids.insert(definition.id).second)
            report.AddError("ShopDefinition", std::to_string(static_cast<int>(definition.id)),
                            "shop ID must be unique");
        AppendShopDefinitionValidation(definition.id, definition, report);
    }
    return report;
}

ContentValidationReport ContentValidator::ValidateNpcDefinitions(
    const std::vector<NpcDefinition> &definitions)
{
    ContentValidationReport report;
    std::set<NpcType> types;

    for (const NpcDefinition &definition : definitions)
    {
        if (!types.insert(definition.type).second)
        {
            report.AddError(
                "NpcDefinition",
                std::to_string(static_cast<int>(definition.type)),
                "definition ID must be unique");
        }
        AppendNpcDefinitionValidation(definition, report);
    }

    return report;
}

ContentValidationReport ContentValidator::ValidateDialogueDefinition(
    const DialogueDefinition &definition)
{
    ContentValidationReport report;
    AppendDialogueDefinitionValidation(definition, report);
    return report;
}

ContentValidationReport ContentValidator::ValidateDialogueDefinitions(
    const std::vector<DialogueDefinition> &definitions)
{
    ContentValidationReport report;
    std::set<DialogueId> ids;
    std::set<DialogueChoiceId> choiceIds;
    for (const DialogueDefinition &definition : definitions)
    {
        if (!ids.insert(definition.id).second)
            report.AddError("DialogueDefinition", "duplicate", "dialogue ID must be unique");
        AppendDialogueDefinitionValidation(definition, report);
        for (const DialogueNodeDefinition &node : definition.nodes)
            for (const DialogueChoiceDefinition &choice : node.choices)
                if (IsValidDialogueChoiceId(choice.id) &&
                    !choiceIds.insert(choice.id).second)
                    report.AddError("DialogueDefinition", "duplicate",
                                    "choice IDs must be globally unique across dialogues");
    }
    return report;
}

ContentValidationReport ContentValidator::ValidateDialogueRegistrations(
    const std::vector<std::pair<DialogueId, const DialogueDefinition *>> &registrations)
{
    ContentValidationReport report;
    std::set<DialogueId> registeredIds;
    std::vector<DialogueDefinition> definitions;
    definitions.reserve(registrations.size());
    for (const auto &[id, definition] : registrations)
    {
        const std::string contentID = std::to_string(static_cast<int>(id));
        if (!registeredIds.insert(id).second)
        {
            report.AddError("DialogueDefinition", contentID, "registered dialogue ID must be unique");
            continue;
        }
        if (definition == nullptr)
        {
            report.AddError("DialogueDefinition", contentID, "registered dialogue must resolve");
            continue;
        }
        if (definition->id != id)
            report.AddError("DialogueDefinition", contentID, "registered dialogue ID must match definition ID");
        definitions.push_back(*definition);
    }
    const ContentValidationReport catalogueReport = ValidateDialogueDefinitions(definitions);
    for (const ContentValidationIssue &issue : catalogueReport.GetIssues())
        report.AddError(issue.category, issue.contentID, issue.message);
    return report;
}

ContentValidationReport ContentValidator::ValidateNpcSpawnDefinition(
    const NpcSpawnDefinition &definition,
    int mapWidth,
    int mapHeight,
    bool spawnTileBlockedByObject)
{
    ContentValidationReport report;

    AppendNpcSpawnValidation(
        definition,
        mapWidth,
        mapHeight,
        spawnTileBlockedByObject,
        report);

    return report;
}

ContentValidationReport ContentValidator::ValidateNpcSpawnDefinitions(
    const std::vector<NpcSpawnDefinition> &definitions,
    int mapWidth,
    int mapHeight)
{
    ContentValidationReport report;
    std::set<NpcSpawnId> spawnIds;
    std::set<std::tuple<NpcSpawnId, NpcType, int, int, int, int, int, bool>> records;

    for (const NpcSpawnDefinition &definition : definitions)
    {
        AppendNpcSpawnValidation(
            definition,
            mapWidth,
            mapHeight,
            false,
            report);

        if (!spawnIds.insert(definition.spawnId).second)
            report.AddError("StarterMonsterSpawn", std::to_string(static_cast<int>(definition.spawnId)),
                            "spawn ID must be unique");

        const auto record = std::make_tuple(
            definition.spawnId,
            definition.npcType,
            definition.spawnPosition.GetX(),
            definition.spawnPosition.GetY(),
            definition.wanderRadius,
            definition.wanderIntervalTicks,
            definition.maximumActiveCount,
            definition.respawns);
        if (!records.insert(record).second)
        {
            report.AddError(
                "StarterMonsterSpawn",
                PositionToString(
                    definition.spawnPosition.GetX(),
                    definition.spawnPosition.GetY()),
                "duplicate monster spawn definition");
        }
    }

    return report;
}

ContentValidationReport ContentValidator::ValidateResourceRequirementConsistency(
    const std::string &contentID,
    SkillType requiredSkill,
    int requiredLevel,
    const std::vector<RequirementSystem::Requirement> &requirements)
{
    ContentValidationReport report;

    int matchingSkillRequirements = 0;

    for (const RequirementSystem::Requirement &requirement :
         requirements)
    {
        const RequirementSystem::SkillLevelRequirement *skillRequirement =
            std::get_if<RequirementSystem::SkillLevelRequirement>(
                &requirement.data);

        if (skillRequirement == nullptr)
        {
            continue;
        }

        if (skillRequirement->skillType == requiredSkill &&
            skillRequirement->requiredLevel == requiredLevel)
        {
            matchingSkillRequirements++;
        }
        else
        {
            report.AddError(
                "Resource",
                contentID,
                "definition skill requirement does not match legacy required-skill fields");
        }
    }

    if (matchingSkillRequirements != 1)
    {
        report.AddError(
            "Resource",
            contentID,
            "definition must contain exactly one matching skill requirement");
    }

    return report;
}

ContentValidationReport ContentValidator::ValidateRecipeRequirementConsistency(
    const std::string &contentID,
    SkillType requiredSkill,
    int requiredLevel,
    const std::vector<RecipeIngredient> &ingredients,
    const std::vector<RequirementSystem::Requirement> &requirements)
{
    ContentValidationReport report;

    int matchingSkillRequirements = 0;
    std::set<std::pair<ItemType, int>> expectedHeldItemRequirements;
    std::set<std::pair<ItemType, int>> actualHeldItemRequirements;

    for (const RecipeIngredient &ingredient :
         ingredients)
    {
        expectedHeldItemRequirements.insert(
            std::pair<ItemType, int>{
                ingredient.itemType,
                ingredient.amount});
    }

    for (const RequirementSystem::Requirement &requirement :
         requirements)
    {
        if (const RequirementSystem::SkillLevelRequirement *skillRequirement =
                std::get_if<RequirementSystem::SkillLevelRequirement>(
                    &requirement.data);
            skillRequirement != nullptr)
        {
            if (skillRequirement->skillType == requiredSkill &&
                skillRequirement->requiredLevel == requiredLevel)
            {
                matchingSkillRequirements++;
            }
            else
            {
                report.AddError(
                    "Recipe",
                    contentID,
                    "definition skill requirement does not match legacy required-skill fields");
            }

            continue;
        }

        if (const RequirementSystem::HeldItemRequirement *heldRequirement =
                std::get_if<RequirementSystem::HeldItemRequirement>(
                    &requirement.data);
            heldRequirement != nullptr)
        {
            actualHeldItemRequirements.insert(
                std::pair<ItemType, int>{
                    heldRequirement->itemType,
                    heldRequirement->quantity});
        }
    }

    const int expectedSkillRequirements =
        requiredSkill == SkillType::NONE && requiredLevel == 0
            ? 0
            : 1;

    if (matchingSkillRequirements != expectedSkillRequirements)
    {
        report.AddError(
            "Recipe",
            contentID,
            "definition must contain the expected matching skill requirement");
    }

    if (expectedHeldItemRequirements !=
        actualHeldItemRequirements)
    {
        report.AddError(
            "Recipe",
            contentID,
            "held-item requirements must exactly match ingredient list");
    }

    return report;
}

void ContentValidator::ValidateAllItems(
    ContentValidationReport &report)
{
    for (ItemType itemType :
         ItemDatabase::GetAllItemTypes())
    {
        const ItemDefinition &definition =
            ItemDatabase::Get(itemType);

        AppendItemValidation(
            itemType,
            definition,
            report);
    }
}

void ContentValidator::ValidateAllResources(
    ContentValidationReport &report)
{
    for (ResourceType resourceType :
         ResourceDatabase::GetAllResourceTypes())
    {
        const ResourceDefinition &definition =
            ResourceDatabase::Get(resourceType);

        AppendResourceValidation(
            resourceType,
            definition,
            report);
    }
}

void ContentValidator::ValidateAllRecipes(
    ContentValidationReport &report)
{
    for (RecipeType recipeType :
         RecipeDatabase::GetAllRecipeTypes())
    {
        const RecipeDefinition &definition =
            RecipeDatabase::Get(recipeType);

        AppendRecipeValidation(
            recipeType,
            definition,
            report);
    }
}

void ContentValidator::ValidateAllRewardTables(
    ContentValidationReport &report)
{
    for (RewardTableType rewardTableType :
         RewardTableRegistry::GetAllRewardTableTypes())
    {
        const RewardTable *rewardTable =
            RewardTableRegistry::TryGetRewardTable(
                rewardTableType);

        ContentValidationReport registrationReport =
            ValidateRewardTableRegistration(
                rewardTableType,
                rewardTable);

        for (const ContentValidationIssue &issue :
             registrationReport.GetIssues())
        {
            if (issue.severity ==
                ContentValidationSeverity::ERROR)
            {
                report.AddError(
                    issue.category,
                    issue.contentID,
                    issue.message);
            }
            else
            {
                report.AddWarning(
                    issue.category,
                    issue.contentID,
                    issue.message);
            }
        }
    }
}

void ContentValidator::ValidateStarterWorldContent(
    ContentValidationReport &report)
{
    if (DevelopmentWorldContent::MapWidth <= 0 ||
        DevelopmentWorldContent::MapHeight <= 0)
    {
        report.AddError(
            "StarterWorld",
            "MAP",
            "map dimensions must be positive");

        return;
    }

    Map map(
        DevelopmentWorldContent::MapWidth,
        DevelopmentWorldContent::MapHeight);

    std::set<GridPosition> blockedObjectPositions;

    for (const DevelopmentResourcePlacementDefinition &resourcePlacement :
         DevelopmentWorldContent::GetStarterResourcePlacements())
    {
        const std::string contentID =
            ResourceTypeToString(resourcePlacement.resourceType) + "@" +
            PositionToString(resourcePlacement.x, resourcePlacement.y);

        const ResourceDefinition &resourceDefinition =
            ResourceDatabase::Get(resourcePlacement.resourceType);

        if (resourceDefinition.GetResourceType() !=
            resourcePlacement.resourceType)
        {
            report.AddError(
                "StarterResourcePlacement",
                contentID,
                "resource type is not registered");
        }

        if (!map.IsValidPosition(
                resourcePlacement.x,
                resourcePlacement.y))
        {
            report.AddError(
                "StarterResourcePlacement",
                contentID,
                "resource placement must be on a valid walkable tile");
            continue;
        }

        if (!blockedObjectPositions.insert(
                                       GridPosition{
                                           resourcePlacement.x,
                                           resourcePlacement.y})
                 .second)
        {
            report.AddError(
                "StarterResourcePlacement",
                contentID,
                "resource placement overlaps another blocked object placement");
        }
    }

    for (const DevelopmentStationPlacementDefinition &stationPlacement :
         DevelopmentWorldContent::GetStarterStationPlacements())
    {
        const std::string contentID =
            PositionToString(
                stationPlacement.x,
                stationPlacement.y);

        if (!IsValidStationType(stationPlacement.stationType))
        {
            report.AddError(
                "StarterStationPlacement",
                contentID,
                "station type is invalid");
        }

        if (!map.IsValidPosition(
                stationPlacement.x,
                stationPlacement.y))
        {
            report.AddError(
                "StarterStationPlacement",
                contentID,
                "station placement must be on a valid walkable tile");
            continue;
        }

        if (!blockedObjectPositions.insert(
                                       GridPosition{
                                           stationPlacement.x,
                                           stationPlacement.y})
                 .second)
        {
            report.AddError(
                "StarterStationPlacement",
                contentID,
                "station placement overlaps another blocked object placement");
        }
    }

    std::set<GridPosition> occupiedEntitySpawnPositions;

    std::set<NpcType> registeredNpcTypes;
    for (NpcType npcType : NpcDefinitionDatabase::GetAllNpcTypes())
    {
        if (!registeredNpcTypes.insert(npcType).second)
        {
            report.AddError("NpcDefinition", "duplicate", "definition ID must be unique");
            continue;
        }

        const NpcDefinition *definition = NpcDefinitionDatabase::TryGet(npcType);
        if (definition == nullptr)
        {
            report.AddError("NpcDefinition", "missing", "registered definition must resolve");
            continue;
        }
        AppendNpcDefinitionValidation(*definition, report);
    }

    std::set<std::pair<int, int>> monsterSpawnPositions;
    std::set<NpcSpawnId> registeredNpcSpawnIds;
    for (const NpcSpawnDefinition &monsterSpawn : NpcSpawnDatabase::GetStarterSpawns())
    {
        const GridPosition spawnPosition{
            monsterSpawn.spawnPosition.GetX(),
            monsterSpawn.spawnPosition.GetY()};

        const bool blockedByObject =
            blockedObjectPositions.find(spawnPosition) !=
            blockedObjectPositions.end();

        AppendNpcSpawnValidation(
            monsterSpawn,
            DevelopmentWorldContent::MapWidth,
            DevelopmentWorldContent::MapHeight,
            blockedByObject,
            report);

        if (!registeredNpcSpawnIds.insert(monsterSpawn.spawnId).second)
        {
            report.AddError(
                "StarterMonsterSpawn",
                std::to_string(static_cast<int>(monsterSpawn.spawnId)),
                "spawn ID must be unique");
        }

        if (!occupiedEntitySpawnPositions.insert(spawnPosition)
                 .second)
        {
            report.AddError(
                "StarterMonsterSpawn",
                PositionToString(
                    monsterSpawn.spawnPosition.GetX(),
                    monsterSpawn.spawnPosition.GetY()),
                "multiple starter entities cannot share one spawn tile");
        }

        const std::pair<int, int> spawnKey{
            monsterSpawn.spawnPosition.GetX(),
            monsterSpawn.spawnPosition.GetY()};
        if (!monsterSpawnPositions.insert(spawnKey).second)
        {
            report.AddError("StarterMonsterSpawn", PositionToString(spawnKey.first, spawnKey.second), "duplicate monster spawn definition");
        }
    }
}

void ContentValidator::AppendItemValidation(
    ItemType registryItemType,
    const ItemDefinition &definition,
    ContentValidationReport &report)
{
    const std::string contentID =
        ItemTypeToString(registryItemType);

    if (registryItemType == ItemType::NONE)
    {
        report.AddError(
            "Item",
            contentID,
            "registry item ID must be real content");
    }

    if (definition.GetItemType() == ItemType::NONE)
    {
        report.AddError(
            "Item",
            contentID,
            "definition item ID must be real content");
    }

    if (definition.GetItemType() != registryItemType)
    {
        report.AddError(
            "Item",
            contentID,
            "definition item ID must match registry key");
    }

    if (definition.GetName().empty())
    {
        report.AddError(
            "Item",
            contentID,
            "name must be non-empty");
    }

    EquipmentSlotType equipmentSlot =
        definition.GetEquipmentSlot();

    if (equipmentSlot != EquipmentSlotType::NONE &&
        !IsValidEquipmentSlot(equipmentSlot))
    {
        report.AddError(
            "Item",
            contentID,
            "equipment slot is invalid");
    }

    if (definition.IsEquippable() &&
        !IsValidEquipmentSlot(equipmentSlot))
    {
        report.AddError(
            "Item",
            contentID,
            "equippable item must use a real equipment slot");
    }

    if (!definition.IsEquippable() &&
        equipmentSlot != EquipmentSlotType::NONE)
    {
        report.AddError(
            "Item",
            contentID,
            "non-equippable item must use EquipmentSlotType::NONE");
    }

    ToolType toolType =
        definition.GetToolType();

    if (toolType != ToolType::NONE &&
        equipmentSlot == EquipmentSlotType::NONE)
    {
        report.AddError(
            "Item",
            contentID,
            "tool items must use a real equipment slot");
    }

    if (toolType != ToolType::NONE &&
        !IsValidToolType(toolType))
    {
        report.AddError(
            "Item",
            contentID,
            "tool type is invalid");
    }

    const int actionDurationTicks =
        definition.GetActionDurationTicks();

    if (actionDurationTicks < 0)
    {
        report.AddError(
            "Item",
            contentID,
            "action duration must be non-negative");
    }

    if ((toolType == ToolType::AXE ||
         toolType == ToolType::PICKAXE) &&
        actionDurationTicks <= 0)
    {
        report.AddError(
            "Item",
            contentID,
            "gathering tool duration must be positive");
    }

    if (definition.IsEquippable() &&
        definition.IsStackable())
    {
        report.AddError(
            "Item",
            contentID,
            "equippable items must not be stackable");
    }

    const StatBlock &bonuses =
        definition.GetEquipmentStatBonuses();

    for (int rawStatType = 0;
         rawStatType < static_cast<int>(StatType::COUNT);
         ++rawStatType)
    {
        StatType statType =
            static_cast<StatType>(rawStatType);

        if (bonuses.Get(statType) < 0)
        {
            report.AddError(
                "Item",
                contentID,
                "equipment stat bonuses must not be negative");
            break;
        }
    }

    if (definition.IsFood())
    {
        const FoodDefinition *foodDefinition =
            definition.GetFoodDefinition();

        if (foodDefinition == nullptr)
        {
            report.AddError(
                "Item",
                contentID,
                "food items must have a valid food definition");
        }
        else if (foodDefinition->healAmount <= 0)
        {
            report.AddError(
                "Item",
                contentID,
                "food healing amount must be positive");
        }

        if (definition.IsEquippable())
        {
            report.AddError(
                "Item",
                contentID,
                "food items must not be equippable");
        }

        if (definition.GetEquipmentSlot() !=
            EquipmentSlotType::NONE)
        {
            report.AddError(
                "Item",
                contentID,
                "food items must use EquipmentSlotType::NONE");
        }

        if (definition.GetToolType() !=
            ToolType::NONE)
        {
            report.AddError(
                "Item",
                contentID,
                "food items must not be gathering tools");
        }

        for (int rawStatType = 0;
             rawStatType < static_cast<int>(StatType::COUNT);
             ++rawStatType)
        {
            StatType statType =
                static_cast<StatType>(rawStatType);

            if (bonuses.Get(statType) != 0)
            {
                report.AddError(
                    "Item",
                    contentID,
                    "food items must not have equipment stat bonuses");
                break;
            }
        }
    }

    ValidateDefinitionRequirements(
        "Item",
        contentID,
        definition.GetRequirements(),
        report);
}

void ContentValidator::AppendResourceValidation(
    ResourceType registryResourceType,
    const ResourceDefinition &definition,
    ContentValidationReport &report)
{
    const std::string contentID =
        ResourceTypeToString(registryResourceType);

    if (definition.GetResourceType() !=
        registryResourceType)
    {
        report.AddError(
            "Resource",
            contentID,
            "definition resource type must match registry key");
    }

    if (definition.GetName().empty())
    {
        report.AddError(
            "Resource",
            contentID,
            "name must be non-empty");
    }

    if (!IsKnownSkillType(
            definition.GetRequiredSkill()))
    {
        report.AddError(
            "Resource",
            contentID,
            "required skill is invalid");
    }

    if (definition.GetRequiredSkillLevel() <= 0)
    {
        report.AddError(
            "Resource",
            contentID,
            "required level must be positive");
    }

    ToolType requiredTool =
        definition.GetRequiredToolType();

    if (requiredTool == ToolType::NONE ||
        !IsValidToolType(requiredTool))
    {
        report.AddError(
            "Resource",
            contentID,
            "required tool type is invalid");
    }

    ItemType rewardItem =
        definition.GetItemReward();

    if (!IsValidItemType(rewardItem))
    {
        report.AddError(
            "Resource",
            contentID,
            "reward item is invalid");
    }

    if (definition.GetItemAmount() <= 0)
    {
        report.AddError(
            "Resource",
            contentID,
            "reward amount must be positive");
    }

    if (definition.GetXPReward() < 0)
    {
        report.AddError(
            "Resource",
            contentID,
            "XP reward must be non-negative");
    }

    if (definition.GetBaseSuccessChance() < 1 ||
        definition.GetBaseSuccessChance() > 100)
    {
        report.AddError(
            "Resource",
            contentID,
            "base success chance must be within 1..100");
    }

    if (definition.GetMaxUses() <= 0)
    {
        report.AddError(
            "Resource",
            contentID,
            "maximum uses must be positive");
    }

    if (definition.GetRespawnTicks() <= 0)
    {
        report.AddError(
            "Resource",
            contentID,
            "respawn ticks must be positive");
    }

    if (!IsValidDepletedVisualType(
            definition.GetDepletedVisualType()))
    {
        report.AddError(
            "Resource",
            contentID,
            "depleted visual type is invalid");
    }

    ValidateDefinitionRequirements(
        "Resource",
        contentID,
        definition.GetRequirements(),
        report);

    ContentValidationReport consistencyReport =
        ValidateResourceRequirementConsistency(
            contentID,
            definition.GetRequiredSkill(),
            definition.GetRequiredSkillLevel(),
            definition.GetRequirements());

    for (const ContentValidationIssue &issue :
         consistencyReport.GetIssues())
    {
        report.AddError(
            issue.category,
            issue.contentID,
            issue.message);
    }
}

void ContentValidator::AppendRecipeValidation(
    RecipeType registryRecipeType,
    const RecipeDefinition &definition,
    ContentValidationReport &report)
{
    const std::string contentID =
        RecipeTypeToString(registryRecipeType);

    if (registryRecipeType == RecipeType::NONE)
    {
        report.AddError(
            "Recipe",
            contentID,
            "registry recipe type must be real content");
    }

    if (definition.GetRecipeType() == RecipeType::NONE)
    {
        report.AddError(
            "Recipe",
            contentID,
            "definition recipe type must be real content");
    }

    if (definition.GetRecipeType() != registryRecipeType)
    {
        report.AddError(
            "Recipe",
            contentID,
            "definition recipe type must match registry key");
    }

    if (definition.GetName().empty())
    {
        report.AddError(
            "Recipe",
            contentID,
            "name must be non-empty");
    }

    const bool skilllessRecipe =
        definition.GetRequiredSkill() == SkillType::NONE &&
        definition.GetRequiredLevel() == 0 &&
        definition.GetXPReward() == 0;

    if (!skilllessRecipe &&
        !IsKnownSkillType(
            definition.GetRequiredSkill()))
    {
        report.AddError(
            "Recipe",
            contentID,
            "required skill is invalid");
    }

    if (!skilllessRecipe &&
        definition.GetRequiredLevel() <= 0)
    {
        report.AddError(
            "Recipe",
            contentID,
            "required level must be positive");
    }

    if (definition.GetActionDurationTicks() <= 0)
    {
        report.AddError(
            "Recipe",
            contentID,
            "action duration must be positive");
    }

    if (!IsValidStationType(
            definition.GetRequiredStationType()))
    {
        report.AddError(
            "Recipe",
            contentID,
            "required station is invalid");
    }

    const std::vector<RecipeIngredient> &ingredients =
        definition.GetIngredients();

    const CraftingPattern &pattern =
        definition.GetCraftingPattern();

    if (!IsValidCraftingPatternType(pattern.type))
    {
        report.AddError(
            "Recipe",
            contentID,
            "crafting pattern type is invalid");
    }

    if (definition.GetRequiredStationType() ==
            StationType::CRAFTING_TABLE &&
        pattern.type == CraftingPatternType::NONE)
    {
        report.AddError(
            "Recipe",
            contentID,
            "crafting-table recipe must define a grid pattern");
    }

    if (definition.GetRequiredStationType() !=
            StationType::CRAFTING_TABLE &&
        pattern.type != CraftingPatternType::NONE)
    {
        report.AddError(
            "Recipe",
            contentID,
            "non-crafting-table recipe cannot define a grid pattern");
    }

    if (ingredients.empty())
    {
        report.AddError(
            "Recipe",
            contentID,
            "ingredient list must be non-empty");
    }

    std::set<ItemType> seenIngredientTypes;

    for (const RecipeIngredient &ingredient :
         ingredients)
    {
        if (!IsValidItemType(ingredient.itemType))
        {
            report.AddError(
                "Recipe",
                contentID,
                "ingredient item is invalid");
        }

        if (ingredient.amount <= 0)
        {
            report.AddError(
                "Recipe",
                contentID,
                "ingredient quantity must be positive");
        }

        if (!seenIngredientTypes.insert(ingredient.itemType).second)
        {
            report.AddError(
                "Recipe",
                contentID,
                "duplicate ingredient entries are not allowed");
        }
    }

    if (pattern.type != CraftingPatternType::NONE)
    {
        std::map<ItemType, int> patternCounts;
        std::map<ItemType, int> ingredientCounts;

        bool containsTag = false;
        for (const CraftingIngredient &slot : pattern.slots)
        {
            if (slot.type == CraftingIngredientType::EMPTY)
            {
                continue;
            }

            if (slot.type == CraftingIngredientType::TAG)
            {
                containsTag = true;
                if (!ItemTagDatabase::IsValid(slot.itemTag))
                {
                    report.AddError(
                        "Recipe", contentID,
                        "crafting pattern contains an invalid item tag");
                }
                continue;
            }

            if (slot.type != CraftingIngredientType::ITEM ||
                !IsValidItemType(slot.itemType))
            {
                report.AddError(
                    "Recipe",
                    contentID,
                    "crafting pattern contains an invalid item");
                continue;
            }

            patternCounts[slot.itemType]++;
        }

        std::size_t remaining = pattern.slots.size();
        bool quantitiesFitGrid = true;
        for (const RecipeIngredient &ingredient : ingredients)
        {
            if (ingredient.amount <= 0 ||
                static_cast<std::size_t>(ingredient.amount) > remaining)
            {
                quantitiesFitGrid = false;
                break;
            }
            remaining -= static_cast<std::size_t>(ingredient.amount);
            ingredientCounts[ingredient.itemType] += ingredient.amount;
        }

        if (!quantitiesFitGrid)
        {
            report.AddError(
                "Recipe", contentID,
                "crafting ingredient quantities must fit the grid");
        }
        else if (containsTag)
        {
            CraftingPattern ingredientSetPattern = pattern;
            ingredientSetPattern.type = CraftingPatternType::SHAPELESS;
            CraftingRecipeMatcher::Grid declaredIngredients{};
            std::size_t index = 0;
            bool tooManyIngredients = false;
            for (const RecipeIngredient &ingredient : ingredients)
            {
                for (int amount = 0; amount < ingredient.amount; ++amount)
                {
                    if (index < declaredIngredients.size())
                    {
                        declaredIngredients[index++] = ingredient.itemType;
                    }
                    else
                    {
                        tooManyIngredients = true;
                    }
                }
            }
            if (tooManyIngredients ||
                !CraftingRecipeMatcher::Matches(
                    ingredientSetPattern, declaredIngredients))
            {
                report.AddError(
                    "Recipe", contentID,
                    "crafting tags must match declared ingredient quantities");
            }
        }

        if (quantitiesFitGrid && !containsTag &&
            (patternCounts.empty() || patternCounts != ingredientCounts))
        {
            report.AddError(
                "Recipe",
                contentID,
                "crafting pattern must exactly match ingredient quantities");
        }
    }

    if (!IsValidItemType(
            definition.GetOutputItem()))
    {
        report.AddError(
            "Recipe",
            contentID,
            "output item is invalid");
    }

    if (definition.GetOutputAmount() <= 0)
    {
        report.AddError(
            "Recipe",
            contentID,
            "output quantity must be positive");
    }

    if (definition.GetXPReward() < 0)
    {
        report.AddError(
            "Recipe",
            contentID,
            "XP reward must be non-negative");
    }

    ValidateDefinitionRequirements(
        "Recipe",
        contentID,
        definition.GetRequirements(),
        report);

    ContentValidationReport consistencyReport =
        ValidateRecipeRequirementConsistency(
            contentID,
            definition.GetRequiredSkill(),
            definition.GetRequiredLevel(),
            ingredients,
            definition.GetRequirements());

    for (const ContentValidationIssue &issue :
         consistencyReport.GetIssues())
    {
        report.AddError(
            issue.category,
            issue.contentID,
            issue.message);
    }
}

void ContentValidator::AppendRewardTableValidation(
    RewardTableType rewardTableType,
    const RewardTable &rewardTable,
    ContentValidationReport &report)
{
    ContentValidationReport rewardReport =
        ValidateRewardTable(
            rewardTableType,
            rewardTable);

    for (const ContentValidationIssue &issue :
         rewardReport.GetIssues())
    {
        if (issue.severity == ContentValidationSeverity::ERROR)
        {
            report.AddError(
                issue.category,
                issue.contentID,
                issue.message);
        }
        else
        {
            report.AddWarning(
                issue.category,
                issue.contentID,
                issue.message);
        }
    }
}

void ContentValidator::AppendNpcDefinitionValidation(
    const NpcDefinition &definition,
    ContentValidationReport &report)
{
    const std::string contentID = std::to_string(static_cast<int>(definition.type));
    if (definition.type == NpcType::NONE ||
        NpcDefinitionDatabase::TryGet(definition.type) == nullptr)
        report.AddError("NpcDefinition", contentID, "definition ID must be real content");
    if (definition.name.empty())
        report.AddError("NpcDefinition", contentID, "name must not be empty");
    if (definition.kind != NpcKind::FRIENDLY && definition.kind != NpcKind::MONSTER)
        report.AddError("NpcDefinition", contentID, "NPC kind is unknown");
    if (definition.kind == NpcKind::FRIENDLY && definition.combat.has_value())
        report.AddError("NpcDefinition", contentID, "friendly definition must not contain combat data");
    if (definition.kind == NpcKind::FRIENDLY &&
        (definition.role.empty() || definition.motivation.empty() ||
         definition.speechStyle.empty() || definition.relationship.empty() ||
         definition.examineText.empty()))
        report.AddError("NpcDefinition", contentID,
            "friendly characters require role, motivation, voice, relationship and examine text");
    if (definition.kind == NpcKind::MONSTER && !definition.combat.has_value())
        report.AddError("NpcDefinition", contentID, "monster definition must contain combat data");
    if (definition.kind == NpcKind::MONSTER && !definition.interactions.empty())
        report.AddError("NpcDefinition", contentID, "monster advertises an unsupported NPC interaction");
    if (definition.kind == NpcKind::MONSTER && definition.shopId != ShopId::NONE)
        report.AddError("NpcDefinition", contentID, "monster must not reference a shop");
    std::set<NpcInteractionType> interactions;
    for (NpcInteractionType interaction : definition.interactions)
    {
        if (!IsValidNpcInteractionType(interaction))
            report.AddError("NpcDefinition", contentID, "interaction option is unknown");
        if (!interactions.insert(interaction).second)
            report.AddError("NpcDefinition", contentID, "interaction options must be unique");
        if (interaction == NpcInteractionType::TALK &&
            DialogueDefinitionDatabase::TryGet(definition.dialogueId) == nullptr)
            report.AddError("NpcDefinition", contentID, "TALK requires a valid dialogue");
        if (interaction == NpcInteractionType::TRADE &&
            ShopDefinitionDatabase::TryGet(definition.shopId) == nullptr)
            report.AddError("NpcDefinition", contentID, "TRADE requires a valid shop");
    }
    if (definition.dialogueId != DialogueId::NONE &&
        std::find(definition.interactions.begin(), definition.interactions.end(), NpcInteractionType::TALK) == definition.interactions.end())
        report.AddError("NpcDefinition", contentID, "dialogue reference requires a TALK interaction");
    const bool hasTrade = std::find(definition.interactions.begin(),
        definition.interactions.end(), NpcInteractionType::TRADE) != definition.interactions.end();
    if (definition.shopId != ShopId::NONE && !hasTrade)
        report.AddError("NpcDefinition", contentID, "shop reference requires a TRADE interaction");
    if (!definition.combat.has_value()) return;
    const NpcCombatDefinition &combat = *definition.combat;
    if (combat.ratings.attackAccuracy < 0 ||
        combat.ratings.meleeStrength < 0 || combat.ratings.defence < 0)
        report.AddError("NpcDefinition", contentID, "combat ratings must not be negative");
    if (combat.ratings.maximumHealth <= 0)
        report.AddError("NpcDefinition", contentID, "maximum health must be positive");
    if (combat.attackDurationTicks <= 0)
        report.AddError("NpcDefinition", contentID, "attack duration must be positive");
    if (combat.respawnDelayTicks < 0)
        report.AddError("NpcDefinition", contentID, "respawn delay must not be negative");
    if (RewardTableRegistry::TryGetRewardTable(combat.rewardTableType) == nullptr)
        report.AddError("NpcDefinition", contentID, "reward-table reference is invalid");
    if (combat.aggression.has_value())
    {
        const MonsterAggressionDefinition &aggression = combat.aggression.value();
        if (aggression.detectionRadius <= 0)
            report.AddError("NpcDefinition", contentID, "aggression detection radius must be positive");
        if (aggression.leashRadius <= 0)
            report.AddError("NpcDefinition", contentID, "aggression leash radius must be positive");
        if (aggression.leashRadius < aggression.detectionRadius)
            report.AddError("NpcDefinition", contentID, "aggression leash radius must be at least detection radius");
    }
}

void ContentValidator::AppendShopDefinitionValidation(
    ShopId registryShopId, const ShopDefinition &definition,
    ContentValidationReport &report)
{
    const int errorsBefore = report.GetErrorCount();
    const std::string contentID = std::to_string(static_cast<int>(definition.id));
    if (registryShopId == ShopId::NONE || definition.id == ShopId::NONE ||
        registryShopId != definition.id || ShopDefinitionDatabase::TryGet(registryShopId) == nullptr)
        report.AddError("ShopDefinition", contentID, "shop ID must be known, matching and non-NONE");
    if (definition.name.empty())
        report.AddError("ShopDefinition", contentID, "name must not be empty");
    const ItemDefinition &currency = ItemDatabase::Get(definition.currencyItemType);
    if (definition.currencyItemType == ItemType::NONE ||
        currency.GetItemType() != definition.currencyItemType)
        report.AddError("ShopDefinition", contentID, "currency item must resolve");
    else if (!currency.IsStackable())
        report.AddError("ShopDefinition", contentID, "currency item must be stackable");
    if (definition.entries.empty())
        report.AddError("ShopDefinition", contentID, "shop must contain an entry");
    std::set<ItemType> itemTypes;
    for (const ShopEntryDefinition &entry : definition.entries)
    {
        const ItemDefinition &item = ItemDatabase::Get(entry.itemType);
        if (entry.itemType == ItemType::NONE || item.GetItemType() != entry.itemType)
            report.AddError("ShopDefinition", contentID, "entry item must resolve");
        if (entry.itemType == definition.currencyItemType)
            report.AddError("ShopDefinition", contentID, "currency cannot be listed as stock");
        if (!itemTypes.insert(entry.itemType).second)
            report.AddError("ShopDefinition", contentID, "entry items must be unique");
        if (!entry.buyPrice.has_value() && !entry.sellPrice.has_value())
            report.AddError("ShopDefinition", contentID, "entry must support BUY or SELL");
        if (entry.buyPrice.has_value() && *entry.buyPrice <= 0)
            report.AddError("ShopDefinition", contentID, "buy price must be positive");
        if (entry.sellPrice.has_value() && *entry.sellPrice <= 0)
            report.AddError("ShopDefinition", contentID, "sell price must be positive");
        if (entry.buyPrice.has_value() && entry.sellPrice.has_value() &&
            *entry.sellPrice > *entry.buyPrice)
            report.AddError("ShopDefinition", contentID, "sell price must not exceed buy price");
    }
    if (report.GetErrorCount() != errorsBefore) return;
    const auto productionCosts = EconomyBalanceModel::GetProductionCosts(definition);
    if (!productionCosts.converged)
    {
        report.AddError("ShopDefinition", contentID,
            "shop-funded recipe costs do not converge; review the production cycle");
        return;
    }
    for (const auto type : RecipeDatabase::GetAllRecipeTypes())
    {
        const auto &recipe = RecipeDatabase::Get(type);
        const auto margin = EconomyBalanceModel::GetProductionMargin(recipe, definition, productionCosts);
        if (margin && *margin >= -EconomyBalanceModel::PriceTolerance)
            report.AddError("ShopDefinition", contentID,
                "shop-funded production must sell below total material cost: " + recipe.GetName());
    }
}

void ContentValidator::AppendDialogueDefinitionValidation(
    const DialogueDefinition &definition,
    ContentValidationReport &report)
{
    const std::string contentID = std::to_string(static_cast<int>(definition.id));
    if (!IsValidDialogueId(definition.id))
        report.AddError("DialogueDefinition", contentID, "dialogue ID must be known and non-NONE");
    if (!IsValidDialogueNodeId(definition.startNodeId))
        report.AddError("DialogueDefinition", contentID, "start node ID must be known and non-NONE");

    std::map<DialogueNodeId, const DialogueNodeDefinition *> nodes;
    std::set<DialogueChoiceId> globalChoiceIds;
    for (const DialogueNodeDefinition &node : definition.nodes)
    {
        if (!IsValidDialogueNodeId(node.id))
            report.AddError("DialogueDefinition", contentID, "node ID must be known and non-NONE");
        if (!nodes.emplace(node.id, &node).second)
            report.AddError("DialogueDefinition", contentID, "node IDs must be unique");
        if (node.text.empty())
            report.AddError("DialogueDefinition", contentID, "node text must not be empty");
        if (!IsValidDialogueNodeKind(node.kind))
            report.AddError("DialogueDefinition", contentID, "node kind must be known");
        if (node.nextNodeId.has_value() && !IsValidDialogueNodeId(*node.nextNodeId))
            report.AddError("DialogueDefinition", contentID, "next node ID must be known");
        if (node.kind == DialogueNodeKind::CONTINUE && !node.nextNodeId.has_value())
            report.AddError("DialogueDefinition", contentID, "continue node must have one successor");
        if (node.kind == DialogueNodeKind::CONTINUE && !node.choices.empty())
            report.AddError("DialogueDefinition", contentID, "continue node must have no choices");
        if (node.kind == DialogueNodeKind::CHOICE && node.nextNodeId.has_value())
            report.AddError("DialogueDefinition", contentID, "choice node must have no automatic successor");
        if (node.kind == DialogueNodeKind::CHOICE && node.choices.size() < 2)
            report.AddError("DialogueDefinition", contentID, "choice node must have at least two choices");
        if (node.kind == DialogueNodeKind::TERMINAL && node.nextNodeId.has_value())
            report.AddError("DialogueDefinition", contentID, "terminal node must have no successor");
        if (node.kind == DialogueNodeKind::TERMINAL && !node.choices.empty())
            report.AddError("DialogueDefinition", contentID, "terminal node must have no choices");

        std::set<DialogueChoiceId> nodeChoiceIds;
        for (const DialogueChoiceDefinition &choice : node.choices)
        {
            if (!IsValidDialogueChoiceId(choice.id))
                report.AddError("DialogueDefinition", contentID, "choice ID must be known and non-NONE");
            if (!nodeChoiceIds.insert(choice.id).second)
                report.AddError("DialogueDefinition", contentID, "choice IDs must be unique within a node");
            if (!globalChoiceIds.insert(choice.id).second)
                report.AddError("DialogueDefinition", contentID, "choice IDs must be globally unique");
            if (choice.text.empty())
                report.AddError("DialogueDefinition", contentID, "choice text must not be empty");
            if (!IsValidDialogueNodeId(choice.destinationNodeId))
                report.AddError("DialogueDefinition", contentID, "choice destination must be known");
        }
    }
    if (!nodes.contains(definition.startNodeId))
        report.AddError("DialogueDefinition", contentID, "start node must resolve");
    for (const DialogueNodeDefinition &node : definition.nodes)
    {
        if (node.nextNodeId.has_value() && !nodes.contains(*node.nextNodeId))
            report.AddError("DialogueDefinition", contentID, "next node reference must resolve");
        for (const DialogueChoiceDefinition &choice : node.choices)
            if (!nodes.contains(choice.destinationNodeId))
                report.AddError("DialogueDefinition", contentID, "choice destination must resolve");
    }

    std::map<DialogueNodeId, bool> terminalReachability;
    std::set<DialogueNodeId> visiting;
    bool hasCycle = false;
    bool missingTerminalPath = false;
    const auto visit = [&](const auto &self, DialogueNodeId id) -> bool {
        if (!nodes.contains(id))
            return false;
        if (visiting.contains(id))
        {
            hasCycle = true;
            return false;
        }
        if (terminalReachability.contains(id))
            return terminalReachability.at(id);
        visiting.insert(id);
        const DialogueNodeDefinition &node = *nodes.at(id);
        bool reachesTerminal = node.kind == DialogueNodeKind::TERMINAL;
        if (node.kind == DialogueNodeKind::CONTINUE && node.nextNodeId.has_value())
            reachesTerminal = self(self, *node.nextNodeId);
        else if (node.kind == DialogueNodeKind::CHOICE)
        {
            reachesTerminal = !node.choices.empty();
            for (const DialogueChoiceDefinition &choice : node.choices)
                reachesTerminal = self(self, choice.destinationNodeId) && reachesTerminal;
        }
        visiting.erase(id);
        terminalReachability.emplace(id, reachesTerminal);
        if (!reachesTerminal)
            missingTerminalPath = true;
        return reachesTerminal;
    };
    visit(visit, definition.startNodeId);
    if (hasCycle)
        report.AddError("DialogueDefinition", contentID, "dialogue graph must not contain a cycle");
    if (missingTerminalPath)
        report.AddError("DialogueDefinition", contentID, "every branch must reach a terminal node");
    if (terminalReachability.size() != nodes.size())
        report.AddError("DialogueDefinition", contentID, "every node must be reachable from the start");
}

void ContentValidator::AppendNpcSpawnValidation(
    const NpcSpawnDefinition &definition,
    int mapWidth,
    int mapHeight,
    bool spawnTileBlockedByObject,
    ContentValidationReport &report)
{
    const std::string contentID =
        PositionToString(
            definition.spawnPosition.GetX(),
            definition.spawnPosition.GetY());

    if (!IsValidNpcSpawnId(definition.spawnId))
        report.AddError("StarterMonsterSpawn", contentID, "spawn ID must be real content");

    if (mapWidth <= 0 ||
        mapHeight <= 0)
    {
        report.AddError(
            "StarterMonsterSpawn",
            contentID,
            "map dimensions must be positive");
        return;
    }

    if (!Map::IsInitialPositionWalkable(
            mapWidth, mapHeight,
            definition.spawnPosition.GetX(),
            definition.spawnPosition.GetY()))
    {
        report.AddError(
            "StarterMonsterSpawn",
            contentID,
            "monster spawn must be in bounds on a walkable tile");
    }

    if (spawnTileBlockedByObject)
    {
        report.AddError(
            "StarterMonsterSpawn",
            contentID,
            "monster spawn cannot overlap blocked starter object placement");
    }

    const NpcDefinition *npcDefinition =
        NpcDefinitionDatabase::TryGet(definition.npcType);
    const NpcSpawnDefinition *authoredSpawn =
        NpcSpawnDatabase::TryGet(definition.spawnId);
    if (npcDefinition == nullptr)
    {
        report.AddError(
            "StarterMonsterSpawn",
            contentID,
            "NPC definition reference is invalid");
    }
    if (authoredSpawn != nullptr && authoredSpawn->npcType != definition.npcType)
        report.AddError("StarterMonsterSpawn", contentID, "spawn ID and NPC type must match authored content");
    if (definition.wanderRadius < 0)
    {
        report.AddError("StarterMonsterSpawn", contentID, "wander radius must not be negative");
    }
    if (definition.wanderRadius > 0 && definition.wanderIntervalTicks <= 0)
        report.AddError("StarterMonsterSpawn", contentID, "wander interval must be positive when wandering is enabled");
    if (definition.wanderRadius == 0 && definition.wanderIntervalTicks != 0)
        report.AddError("StarterMonsterSpawn", contentID, "disabled wandering must use a zero interval");
    if (definition.maximumActiveCount <= 0)
        report.AddError("StarterMonsterSpawn", contentID, "maximum active count must be positive");
    if (definition.respawnDelayTicks < 0 || (!definition.respawns && definition.respawnDelayTicks != 0))
        report.AddError("StarterMonsterSpawn", contentID, "respawn delay must be non-negative and zero when respawning is disabled");
    if (definition.respawns && npcDefinition != nullptr &&
        (!npcDefinition->combat.has_value() ||
         (definition.respawnDelayTicks == 0 && npcDefinition->combat->respawnDelayTicks <= 0)))
    {
        report.AddError(
            "StarterMonsterSpawn",
            contentID,
            "spawn or referenced definition must have a positive respawn delay when respawn is enabled");
    }
}
