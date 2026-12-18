#include "World.h"
#include "LegacyRecoveryClaim.h"
#include "../AI/MonsterAISystem.h"
#include <iostream>
#include "Distance.h"
#include "Object/Resource/ResourceNode.h"
#include "../Core/Logger.h"
#include "../Action/Action.h"
#include "../Movement/Movement.h"
#include "../Pathfinding/Pathfinder.h"
#include <cstdlib>
#include "../Player/Player.h"
#include "../Tutorial/StarterJourney.h"
#include "../Entity/Monster/Monster.h"
#include "../Inventory/ItemType.h"
#include "../Inventory/ItemAmount.h"
#include "../Inventory/InventoryStackOperations.h"
#include "../Skills/SkillType.h"
#include "../Equipment/EquipmentSlotType.h"
#include "../Item/ItemDatabase.h"
#include "../Item/ToolType.h"
#include <string>
#include "Object/Resource/ResourceDatabase.h"
#include "Development/DevelopmentWorldContent.h"
#include "../NPC/NpcDefinition.h"
#include "../NPC/NpcDefinitionDatabase.h"
#include "../NPC/NPC.h"
#include "../NPC/NpcSpawnDefinition.h"
#include "../NPC/NpcSpawnDatabase.h"
#include "../Dialogue/DialogueDefinitionDatabase.h"
#include "../Shop/ShopDefinitionDatabase.h"
#include "../Reward/RewardTableRegistry.h"
#include "../Core/SeededRandom.h"
#include "../Recipe/RecipeSystem.h"
#include "../Recipe/RecipeDatabase.h"
#include "../Recipe/RecipeProductionPacing.h"
#include "../Recipe/CraftingRecipeMatcher.h"
#include "../Reward/RewardTableRegistry.h"
#include "../Combat/Combatant.h"
#include "../Combat/MeleeCombatFeedback.h"
#include "../Combat/IntroductoryCombatAuthorization.h"
#include "../Tutorial/IntroductoryMosslingPlacement.h"
#include "../Requirement/RequirementEvaluator.h"
#include "../StatusEffect/StatusEffectValidation.h"
#include <array>
#include <limits>
#include <stdexcept>
#include <utility>
#include <set>
#include <algorithm>
#include <random>
#include <type_traits>
#include <map>
#include "../Persistence/PlayerSaveFileStore.h"
#include "../Persistence/PlayerSaveState.h"
#include "../Quest/QuestSystem.h"
#include "../Quest/QuestDefinitionDatabase.h"
#include "../Content/Import/StarterWorldRuntimeInput.h"

namespace
{
    constexpr std::array<std::pair<int, int>, 8>
        MeleeAdjacentOffsets{{{0, -1},
                              {1, 0},
                              {0, 1},
                              {-1, 0},
                              {1, -1},
                              {1, 1},
                              {-1, 1},
                              {-1, -1}}};

    struct DeathInventoryPlan
    {
        std::array<InventorySlot, Inventory::SlotCount> retainedSlots{};
        std::vector<ItemAmount> recoveryItems;
    };

    DeathInventoryPlan PlanDeathInventory(const Player &player,
                                         const PlayerRecoveryPile *existingPile)
    {
        DeathInventoryPlan plan;
        const bool protect = !player.GetTutorialState().IsCompleted();
        std::set<ToolType> securedFamilies;
        // The save format stores one positive int quantity per item type.
        // Bound new losses against the entire outstanding pile, not each slot.
        constexpr int maximum = std::numeric_limits<int>::max();
        std::map<ItemType, int> used;
        if (existingPile != nullptr)
            for (const auto &entry : existingPile->items)
            {
                int &total = used[entry.itemType];
                total += std::min(std::max(0, entry.quantity), maximum - total);
            }
        // Claims are all-or-nothing into a 28-slot bag. Repeated deaths
        // must not create a new pile that even an empty bag cannot hold.
        int remainingSlots = Inventory::SlotCount;
        for (const auto &[item, quantity] : used)
        {
            const int slotsNeeded = ItemDatabase::Get(item).IsStackable()
                ? (quantity > 0 ? 1 : 0) : quantity;
            remainingSlots -= std::min(remainingSlots, slotsNeeded);
        }
        const auto usable = [&](ItemType item)
        {
            const auto &definition = ItemDatabase::Get(item);
            const auto family = definition.GetToolType();
            return (family == ToolType::AXE || family == ToolType::PICKAXE) &&
                RequirementSystem::RequirementEvaluator::EvaluateAll(
                    player, definition.GetRequirements()).satisfied;
        };

        // The bank and equipped items survive death. A locked upgrade is not
        // a substitute for the last usable tool of its family.
        if (protect)
            for (const auto item : ItemDatabase::GetAllItemTypes())
                if (usable(item) && (player.GetBank().GetItemAmount(item) > 0 ||
                        player.GetEquipment().IsEquipped(item)))
                    securedFamilies.insert(ItemDatabase::Get(item).GetToolType());

        // Select against the entire loss, not each original slot independently:
        // two bagged axes must not each justify losing the other.
        const auto &slots = player.GetInventory().GetSlots();
        for (int index = 0; index < Inventory::SlotCount; ++index)
        {
            const auto &slot = slots[index];
            if (slot.IsEmpty()) continue;
            const auto item = slot.GetItemType();
            const int quantity = slot.GetAmount();
            const int protectedQuantity = protect && usable(item) &&
                securedFamilies.insert(ItemDatabase::Get(item).GetToolType()).second ? 1 : 0;
            int &total = used[item];
            int lost = std::min(quantity - protectedQuantity, maximum - total);
            const bool stackable = ItemDatabase::Get(item).IsStackable();
            if (stackable)
            {
                if (total == 0 && lost > 0)
                {
                    if (remainingSlots == 0) lost = 0;
                    else --remainingSlots;
                }
            }
            else
            {
                lost = std::min(lost, remainingSlots);
                remainingSlots -= lost;
            }
            total += lost;
            const int retained = quantity - lost;
            if (retained > 0) plan.retainedSlots[index].SetItem(item, retained);
            if (lost > 0) plan.recoveryItems.push_back({item, lost});
        }
        return plan;
    }

    Combatant *TryGetCombatant(Entity *entity)
    {
        if (entity == nullptr)
        {
            return nullptr;
        }

        return dynamic_cast<Combatant *>(entity);
    }

    bool IsValidEquipmentSlot(EquipmentSlotType equipmentSlot)
    {
        switch (equipmentSlot)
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

    std::unique_ptr<RandomSource>
    CreateProductionRandomSource()
    {
        return std::make_unique<SeededRandom>(
            std::random_device{}());
    }

    void AddSessionTotals(
        std::map<ItemType, long long> &totals,
        const CraftingSessionSnapshot &session)
    {
        if (!session.cursor.IsEmpty())
            totals[session.cursor.GetItemType()] += session.cursor.GetAmount();
        for (const InventorySlot &slot : session.inputSlots)
            if (!slot.IsEmpty())
                totals[slot.GetItemType()] += slot.GetAmount();
    }
}

World::World()
    : World(
          CreateProductionRandomSource(),
          CreateProductionRandomSource(),
          CreateProductionRandomSource())
{
}

World::World(const StarterWorldExport::Snapshot &snapshot)
    : World(std::optional<StarterWorldExport::Snapshot>{snapshot})
{
}

World::World(const std::optional<StarterWorldExport::Snapshot> &snapshot)
    : World(snapshot,
          CreateProductionRandomSource(),
          CreateProductionRandomSource(),
          CreateProductionRandomSource())
{
}

World::World(
    const StarterWorldExport::Snapshot &snapshot,
    unsigned int combatSeed,
    unsigned int rewardSeed,
    unsigned int gatheringSeed)
    : World(std::optional<StarterWorldExport::Snapshot>{snapshot},
          std::make_unique<SeededRandom>(combatSeed),
          std::make_unique<SeededRandom>(rewardSeed),
          std::make_unique<SeededRandom>(gatheringSeed))
{
}

World::World(
    unsigned int combatSeed,
    unsigned int rewardSeed,
    unsigned int gatheringSeed)
    : World(
          std::make_unique<SeededRandom>(combatSeed),
          std::make_unique<SeededRandom>(rewardSeed),
          std::make_unique<SeededRandom>(gatheringSeed))
{
}

World::World(std::unique_ptr<RandomSource> combatRandomSource)
    : World(
          std::move(combatRandomSource),
          CreateProductionRandomSource(),
          CreateProductionRandomSource())
{
}

World::World(
    std::unique_ptr<RandomSource> combatRandomSource,
    std::unique_ptr<RandomSource> rewardRandomSource)
    : World(
          std::move(combatRandomSource),
          std::move(rewardRandomSource),
          CreateProductionRandomSource())
{
}

World::World(
    std::unique_ptr<RandomSource> combatRandomSource,
    std::unique_ptr<RandomSource> rewardRandomSource,
    std::unique_ptr<RandomSource> gatheringRandomSource)
    : World(std::nullopt,
          std::move(combatRandomSource),
          std::move(rewardRandomSource),
          std::move(gatheringRandomSource))
{
}

World::World(
    const std::optional<StarterWorldExport::Snapshot> &snapshot,
    std::unique_ptr<RandomSource> combatRandomSource,
    std::unique_ptr<RandomSource> rewardRandomSource,
    std::unique_ptr<RandomSource> gatheringRandomSource)
    : importedStarterSnapshot(snapshot.has_value()
          ? std::optional<StarterWorldExport::Snapshot>{
                StarterWorldImport::ValidateForRuntime(*snapshot)}
          : std::nullopt),
      combatService(std::move(combatRandomSource)),
      rewardRandomSource(std::move(rewardRandomSource)),
      gatheringRandomSource(std::move(gatheringRandomSource)),
      map(
          importedStarterSnapshot ? importedStarterSnapshot->width : DevelopmentWorldContent::MapWidth,
          importedStarterSnapshot ? importedStarterSnapshot->height : DevelopmentWorldContent::MapHeight)
{
    if (this->rewardRandomSource == nullptr)
    {
        throw std::invalid_argument("World requires a non-null reward RandomSource");
    }

    if (this->gatheringRandomSource == nullptr)
    {
        throw std::invalid_argument("World requires a non-null gathering RandomSource");
    }

    rewardTableRoller = std::make_unique<RewardTableRoller>(
        *this->rewardRandomSource);

    if (importedStarterSnapshot.has_value())
    {
        const auto &content = *importedStarterSnapshot;
        for (int y = 0; y < content.height; ++y)
            for (int x = 0; x < content.width; ++x)
            {
                TileType type;
                switch (content.terrainRows[y][x])
                {
                case 'G': type = TileType::GRASS; break;
                case 'D': type = TileType::DIRT; break;
                case 'S': type = TileType::STONE; break;
                case 'W': type = TileType::WATER; break;
                default: throw std::logic_error("Validated starter ground is unsupported");
                }
                map.SetTileType(x, y, type);
            }
        map.SetBuildings(content.buildings);
        for (const auto &placement : content.placements)
            if (const auto *spawn = std::get_if<NpcSpawnDefinition>(&placement.legacyDefinition))
            {
                if (!importedStarterSpawns.emplace(spawn->spawnId, *spawn).second ||
                    !npcSpawnManager.AddSpawn(*spawn))
                    throw std::runtime_error("Could not register starter spawn: " + placement.id);
            }
        CreateImportedPlacements(StarterWorldExport::InitializationStage::WorldStart);
        return;
    }

    for (const DevelopmentTerrainRegionDefinition &region :
         DevelopmentWorldContent::GetStarterTerrainRegions())
    {
        for (int y = region.minimumY; y <= region.maximumY; ++y)
        {
            for (int x = region.minimumX; x <= region.maximumX; ++x)
            {
                // Preserve the original pond as a recognizable boundary.
                if (map.GetTileType(x, y) != TileType::WATER)
                {
                    map.SetTileType(x, y, region.tileType);
                }
            }
        }
    }

    for (const NpcSpawnDefinition &spawn : NpcSpawnDatabase::GetStarterSpawns())
    {
        npcSpawnManager.AddSpawn(spawn);
    }

    CreateNpc(NpcType::DEVELOPMENT_GUIDE,
              *NpcSpawnDatabase::TryGet(NpcSpawnId::DEVELOPMENT_GUIDE_SPAWN));

    for (const NpcSpawnDefinition &spawn :
         NpcSpawnDatabase::GetStarterMonsterSpawns())
    {
        if (spawn.spawnId == NpcSpawnId::DURABLE_DEVELOPMENT_SPAWN ||
            spawn.spawnId == NpcSpawnId::ELITE_DEVELOPMENT_SPAWN)
            continue;
        CreateMonster(spawn.npcType, spawn);
    }

    for (const DevelopmentResourcePlacementDefinition &definition :
         DevelopmentWorldContent::GetStarterResourcePlacements())
    {
        CreateResource(
            definition.resourceType,
            definition.x,
            definition.y);
    }

    for (const DevelopmentStationPlacementDefinition &definition :
         DevelopmentWorldContent::GetStarterStationPlacements())
    {
        CreateStation(
            definition.stationType,
            definition.x,
            definition.y);
    }
}

const NpcSpawnDefinition *World::TryGetStarterSpawn(NpcSpawnId spawnId) const
{
    if (!importedStarterSnapshot.has_value())
        return NpcSpawnDatabase::TryGet(spawnId);
    const auto found = importedStarterSpawns.find(spawnId);
    return found == importedStarterSpawns.end() ? nullptr : &found->second;
}

Position World::GetStarterPlayerSpawn() const
{
    return importedStarterSnapshot.has_value()
        ? importedStarterSnapshot->playerSpawn
        : Position{DevelopmentWorldContent::PlayerSpawnX, DevelopmentWorldContent::PlayerSpawnY};
}

bool World::IsStarterSpawnReachableFrom(int x, int y)
{
    if (!map.IsValidPosition(x, y)) return false;
    // Preserve the compiled world's historical restore policy. Imported
    // terrain can isolate otherwise walkable cells from all game services.
    if (!importedStarterSnapshot.has_value()) return true;
    const Position spawn = GetStarterPlayerSpawn();
    if (!map.IsValidPosition(spawn.GetX(), spawn.GetY())) return false;

    const int width = map.GetWidth();
    const auto index = [width](int tileX, int tileY) {
        return static_cast<std::size_t>(tileY) * width + tileX;
    };
    std::vector<bool> visited(static_cast<std::size_t>(width) * map.GetHeight(), false);
    std::queue<std::pair<int, int>> pending;
    visited[index(spawn.GetX(), spawn.GetY())] = true;
    pending.emplace(spawn.GetX(), spawn.GetY());
    // Cardinal connectivity also covers all legal diagonal routes, because
    // runtime movement rejects diagonal corner cutting.
    constexpr std::array<std::pair<int, int>, 4> neighbors{
        {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};
    while (!pending.empty())
    {
        const auto [currentX, currentY] = pending.front();
        pending.pop();
        if (currentX == x && currentY == y) return true;
        for (const auto [dx, dy] : neighbors)
        {
            const int nextX = currentX + dx;
            const int nextY = currentY + dy;
            if (!map.IsValidPosition(nextX, nextY)) continue;
            const std::size_t next = index(nextX, nextY);
            if (visited[next]) continue;
            visited[next] = true;
            pending.emplace(nextX, nextY);
        }
    }
    return false;
}

void World::CreateImportedPlacements(StarterWorldExport::InitializationStage stage)
{
    std::vector<const StarterWorldExport::Placement *> ordered;
    for (const auto &placement : importedStarterSnapshot->placements)
        if (placement.stage == stage)
            ordered.push_back(&placement);
    std::sort(ordered.begin(), ordered.end(), [](const auto *left, const auto *right) {
        return left->order < right->order;
    });
    for (const auto *placement : ordered)
    {
        const int x = placement->position.GetX();
        const int y = placement->position.GetY();
        if (const auto *type = std::get_if<ResourceType>(&placement->legacyDefinition))
            CreateResource(*type, x, y);
        else if (const auto *type = std::get_if<StationType>(&placement->legacyDefinition))
            CreateStation(*type, x, y);
        else
        {
            const auto &spawn = std::get<NpcSpawnDefinition>(placement->legacyDefinition);
            const int id = placement->kind == StarterWorldExport::PlacementKind::MonsterSpawn
                ? CreateMonster(spawn.npcType, spawn)
                : CreateNpc(spawn.npcType, spawn);
            if (id <= 0)
                throw std::runtime_error("Could not create starter actor: " + placement->id);
        }
    }
}

void World::CreateResource(
    ResourceType resourceType,
    int x,
    int y)
{
    objectManager.CreateResource(
        resourceType,
        x,
        y);

    map.SetTileType(
        x,
        y,
        TileType::TREE);
}

void World::CreateStation(
    StationType stationType,
    int x,
    int y)
{
    objectManager.CreateStation(
        stationType,
        x,
        y);

    map.SetTileType(
        x,
        y,
        TileType::STATION);
}
int World::CreatePlayer(PlayerInitializationMode initializationMode)
{
    const int playerID = entityManager.CreatePlayer(initializationMode);
    if (playerID > 0)
    {
        const Position spawn = GetStarterPlayerSpawn();
        entityManager.GetEntityByID(playerID)->GetPosition().SetPosition(spawn.GetX(), spawn.GetY());
        EnsureAdvancedStarterMonsters();
        EnsureStarterSupportingCharacters();
    }
    return playerID;
}

void World::EnsureAdvancedStarterMonsters()
{
    if (importedStarterSnapshot.has_value())
    {
        if (!importedDelayedPlacementsCreated)
        {
            CreateImportedPlacements(StarterWorldExport::InitializationStage::FirstPlayerRegistration);
            importedDelayedPlacementsCreated = true;
        }
        return;
    }
    if (advancedStarterMonstersCreated) return;
    const NpcSpawnDefinition *durable =
        NpcSpawnDatabase::TryGet(NpcSpawnId::DURABLE_DEVELOPMENT_SPAWN);
    const NpcSpawnDefinition *elite =
        NpcSpawnDatabase::TryGet(NpcSpawnId::ELITE_DEVELOPMENT_SPAWN);
    if (durable == nullptr || elite == nullptr) return;
    const int durableID = CreateMonster(durable->npcType, *durable);
    const int eliteID = CreateMonster(elite->npcType, *elite);
    advancedStarterMonstersCreated = durableID > 0 && eliteID > 0;
}

void World::EnsureStarterSupportingCharacters()
{
    if (importedStarterSnapshot.has_value()) return;
    if (starterSupportingCharactersCreated) return;
    const std::array<NpcSpawnId, 5> supportingSpawns{
        NpcSpawnId::TORREN_ASH_SPAWN,
        NpcSpawnId::ELIA_REED_SPAWN,
        NpcSpawnId::NESSA_THORNE_SPAWN,
        NpcSpawnId::BRANN_DEEPWELL_SPAWN,
        NpcSpawnId::SERA_FLINT_SPAWN};
    bool createdAll = true;
    for (NpcSpawnId spawnId : supportingSpawns)
    {
        const NpcSpawnDefinition *spawn = NpcSpawnDatabase::TryGet(spawnId);
        if (spawn == nullptr ||
            (npcSpawnManager.GetActiveCount(spawnId) == 0 &&
             CreateNpc(spawn->npcType, *spawn) == 0))
            createdAll = false;
    }
    starterSupportingCharactersCreated = createdAll;
}

WorldPlayerLoadResult World::LoadOrCreatePlayerFromFile(
    const std::filesystem::path &savePath,
    PlayerInitializationMode newPlayerMode)
{
    const Position playerSpawn = GetStarterPlayerSpawn();
    WorldPlayerLoadResult result;
    PlayerSaveFileLoadResult fileResult = PlayerSaveFileStore::Select(savePath);
    const PlayerSaveFileLoadStatus fileStatus = fileResult.GetStatus();
    const std::optional<PlayerSaveData> saveData = fileResult.GetSaveData();

    if (fileStatus == PlayerSaveFileLoadStatus::FAILURE)
    {
        result.SetFileLoadResult(std::move(fileResult));
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::FILE_LOAD_FAILED, 0,
                        "Player save file could not be loaded");
        return result;
    }

    std::unique_ptr<Player> player;
    int candidateID = 0;

    if (fileStatus == PlayerSaveFileLoadStatus::NOT_FOUND)
    {
        result.SetFileLoadResult(std::move(fileResult));
        if (!map.IsValidPosition(playerSpawn.GetX(), playerSpawn.GetY()))
        {
            result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                            WorldPlayerPersistenceIssueCode::DEVELOPMENT_SPAWN_INVALID,
                            candidateID, "Development Player spawn is invalid");
            return result;
        }
        candidateID = entityManager.GetNextEntityIDCandidate();
        player = std::make_unique<Player>(
            candidateID, newPlayerMode);
        player->GetPosition().SetPosition(playerSpawn.GetX(), playerSpawn.GetY());
    }
    else
    {
        if (!saveData.has_value())
        {
            result.SetFileLoadResult(std::move(fileResult));
            result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                            WorldPlayerPersistenceIssueCode::PLAYER_RECONSTRUCTION_FAILED,
                            candidateID, "Loaded save did not contain Player data");
            return result;
        }
        return TryRegisterLoadedPlayer(
            std::move(fileResult), *saveData, &PlayerSaveState::TryCreatePlayer, savePath);
    }

    const int finalX = player->GetPosition().GetX();
    const int finalY = player->GetPosition().GetY();
    if (!map.IsValidPosition(finalX, finalY))
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::DEVELOPMENT_SPAWN_INVALID,
                        candidateID, "Final Player position is invalid");
        return result;
    }

    const int registeredID = entityManager.RegisterPreparedPlayer(std::move(player));
    if (registeredID == 0)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::ENTITY_REGISTRATION_FAILED,
                        candidateID, "Prepared Player registration failed");
        return result;
    }

    result.SetPlayerEntityID(registeredID);
    EnsureAdvancedStarterMonsters();
    EnsureStarterSupportingCharacters();
    result.SetStatus(fileStatus == PlayerSaveFileLoadStatus::NOT_FOUND
                         ? WorldPlayerLoadStatus::CREATED_NEW
                         : WorldPlayerLoadStatus::LOADED_EXISTING);
    return result;
}

WorldPlayerLoadResult World::StagePlayerCopy(const PlayerSaveFileLoadResult &candidate)
{
    if (!candidate.IsSuccess() || !candidate.GetSaveData()) return {};
    return TryRegisterLoadedPlayer(candidate, *candidate.GetSaveData(), &PlayerSaveState::TryCreatePlayer);
}

WorldPlayerLoadResult World::TryRegisterLoadedPlayer(
    PlayerSaveFileLoadResult fileLoadResult,
    const PlayerSaveData &saveData,
    PlayerReconstructionFunction reconstructPlayer,
    const std::filesystem::path &recoveryTarget)
{
    const Position playerSpawn = GetStarterPlayerSpawn();
    WorldPlayerLoadResult result;
    result.SetFileLoadResult(fileLoadResult);
    const int candidateID = entityManager.GetNextEntityIDCandidate();
    PlayerSaveValidationReport validationReport;
    std::unique_ptr<Player> player = reconstructPlayer == nullptr
        ? nullptr
        : reconstructPlayer(candidateID, saveData, validationReport);
    result.SetReconstructionValidationReport(validationReport);
    if (player == nullptr)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::PLAYER_RECONSTRUCTION_FAILED,
                        candidateID, "Player reconstruction failed");
        return result;
    }

    const int savedX = player->GetPosition().GetX();
    const int savedY = player->GetPosition().GetY();
    const bool savedPositionWalkable = map.IsValidPosition(savedX, savedY);
    if (!savedPositionWalkable || !IsStarterSpawnReachableFrom(savedX, savedY))
    {
        if (!map.IsValidPosition(playerSpawn.GetX(), playerSpawn.GetY()))
        {
            result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                            WorldPlayerPersistenceIssueCode::DEVELOPMENT_SPAWN_INVALID,
                            candidateID, "Development Player spawn is invalid");
            return result;
        }

        const bool outOfBounds = !map.IsInBounds(savedX, savedY);
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::WARNING,
                        outOfBounds
                            ? WorldPlayerPersistenceIssueCode::SAVED_POSITION_OUT_OF_BOUNDS
                            : savedPositionWalkable
                                ? WorldPlayerPersistenceIssueCode::SAVED_POSITION_UNREACHABLE
                                : WorldPlayerPersistenceIssueCode::SAVED_POSITION_BLOCKED,
                        candidateID,
                        outOfBounds ? "Saved position is out of bounds; selected player spawn used"
                            : savedPositionWalkable
                                ? "Saved position cannot reach starter services; selected player spawn used"
                                : "Saved position is blocked; selected player spawn used");
        result.SetUsedSpawnFallback();
        player->GetPosition().SetPosition(playerSpawn.GetX(), playerSpawn.GetY());
    }

    const int finalX = player->GetPosition().GetX();
    const int finalY = player->GetPosition().GetY();
    if (!map.IsValidPosition(finalX, finalY))
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::DEVELOPMENT_SPAWN_INVALID,
                        candidateID, "Final Player position is invalid");
        return result;
    }

    if (!recoveryTarget.empty())
    {
        const bool verified = PlayerSaveFileStore::FinishLoad(recoveryTarget, fileLoadResult);
        result.SetFileLoadResult(std::move(fileLoadResult));
        if (!verified)
        {
            result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                            WorldPlayerPersistenceIssueCode::FILE_LOAD_FAILED,
                            candidateID, "Could not verify the selected player save");
            return result;
        }
    }

    const int registeredID = entityManager.RegisterPreparedPlayer(std::move(player));
    if (registeredID == 0)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::ENTITY_REGISTRATION_FAILED,
                        candidateID, "Prepared Player registration failed");
        return result;
    }

    if (saveData.recoveryPile.active)
    {
        PlayerRecoveryPile pile;
        pile.ownerPlayerEntityID = registeredID;
        pile.position.SetPosition(saveData.recoveryPile.positionX,
                                  saveData.recoveryPile.positionY);
        if (importedStarterSnapshot.has_value() &&
            !IsStarterSpawnReachableFrom(pile.position.GetX(), pile.position.GetY()))
        {
            pile.position = playerSpawn;
            result.AddIssue(WorldPlayerPersistenceIssueSeverity::WARNING,
                WorldPlayerPersistenceIssueCode::RECOVERY_PILE_RELOCATED,
                registeredID, "Saved recovery pile position is unsafe; selected player spawn used");
        }
        pile.expiryTick = currentTick + saveData.recoveryPile.remainingTicks;
        for (const SavedBankEntry &entry : saveData.recoveryPile.items)
            pile.items.push_back({entry.itemType, entry.quantity});
        playerRecoveryPiles[registeredID] = std::move(pile);
    }

    result.SetPlayerEntityID(registeredID);
    EnsureAdvancedStarterMonsters();
    EnsureStarterSupportingCharacters();
    result.SetStatus(WorldPlayerLoadStatus::LOADED_EXISTING);
    return result;
}

WorldPlayerSaveResult World::SavePlayerToFile(
    int playerEntityID,
    const std::filesystem::path &savePath, PlayerSaveRevision *expected) const
{
    WorldPlayerSaveResult result;
    if (playerEntityID <= 0)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::INVALID_RUNTIME_ENTITY_ID,
                        playerEntityID, "Runtime entity ID must be positive");
        return result;
    }

    const Entity *entity = entityManager.GetEntityByID(playerEntityID);
    if (entity == nullptr)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::ENTITY_NOT_FOUND,
                        playerEntityID, "Entity was not found");
        return result;
    }
    const Player *player = dynamic_cast<const Player *>(entity);
    if (player == nullptr)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::ENTITY_NOT_PLAYER,
                        playerEntityID, "Entity is not a Player");
        return result;
    }
    if (!player->IsAlive())
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::PLAYER_NOT_ALIVE,
                        playerEntityID, "Dead Players cannot be saved");
        return result;
    }

    PlayerSaveData saveData = PlayerSaveState::Capture(*player);
    if (const CraftingSessionSnapshot *session = craftingSessionSystem.Get(playerEntityID))
    {
        std::vector<ItemAmount> pendingItems;
        if (!session->cursor.IsEmpty())
            pendingItems.push_back({session->cursor.GetItemType(), session->cursor.GetAmount()});
        for (const InventorySlot &slot : session->inputSlots)
            if (!slot.IsEmpty())
                pendingItems.push_back({slot.GetItemType(), slot.GetAmount()});

        // Session ownership is transient. Project it into the saved inventory
        // without moving live items or changing the historical save schema.
        Inventory savedInventory = player->GetInventory();
        if (!savedInventory.TryAddItemsAtomically(pendingItems))
        {
            result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                            WorldPlayerPersistenceIssueCode::CRAFTING_ITEMS_NOT_SAVED,
                            playerEntityID,
                            "Return crafting items to your inventory before saving");
            return result;
        }
        const auto &slots = savedInventory.GetSlots();
        for (int index = 0; index < Inventory::SlotCount; ++index)
            saveData.inventorySlots[index] = {slots[index].GetItemType(), slots[index].GetAmount()};
    }
    const auto pile = playerRecoveryPiles.find(playerEntityID);
    if (pile != playerRecoveryPiles.end())
    {
        saveData.recoveryPile.active = true;
        saveData.recoveryPile.positionX = pile->second.position.GetX();
        saveData.recoveryPile.positionY = pile->second.position.GetY();
        saveData.recoveryPile.remainingTicks =
            std::max(1, pile->second.expiryTick - currentTick);
        std::map<ItemType, int> totals;
        for (const ItemAmount &item : pile->second.items)
        {
            int &total = totals[item.itemType];
            if (item.quantity <= 0 ||
                total > std::numeric_limits<int>::max() - item.quantity)
            {
                result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                    WorldPlayerPersistenceIssueCode::FILE_SAVE_FAILED,
                    playerEntityID, "Recovery pile quantity cannot be represented");
                return result;
            }
            total += item.quantity;
        }
        for (const auto &[itemType, quantity] : totals)
            saveData.recoveryPile.items.push_back({itemType, quantity});
    }
    PlayerSaveFileSaveResult fileResult =
        PlayerSaveFileStore::Save(savePath, saveData, expected);
    const bool saved = fileResult.IsSuccess();
    result.SetFileSaveResult(std::move(fileResult));
    if (!saved)
    {
        result.AddIssue(WorldPlayerPersistenceIssueSeverity::ERROR,
                        WorldPlayerPersistenceIssueCode::FILE_SAVE_FAILED,
                        playerEntityID, "Player save file could not be committed");
        return result;
    }
    result.SetPlayerEntityID(playerEntityID);
    return result;
}

int World::CreateMonster(
    int x,
    int y,
    const CombatRatings &ratings,
    RewardTableType rewardTableType,
    std::optional<MonsterRespawnDefinition> respawnDefinition,
    std::optional<MonsterAggressionDefinition> aggressionDefinition)
{
    return entityManager.CreateMonster(
        x,
        y,
        ratings,
        rewardTableType,
        respawnDefinition,
        aggressionDefinition);
}

int World::CreateMonster(
    NpcType npcType,
    const NpcSpawnDefinition &spawn)
{
    const NpcSpawnDefinition *authoredSpawn =
        TryGetStarterSpawn(spawn.spawnId);
    const NpcDefinition *definition =
        NpcDefinitionDatabase::TryGet(npcType);
    if (definition == nullptr || authoredSpawn == nullptr ||
        spawn.spawnId == NpcSpawnId::NONE ||
        !npcSpawnManager.HasSpawn(spawn.spawnId) ||
        !npcSpawnManager.HasCapacity(spawn.spawnId) ||
        npcType != spawn.npcType ||
        authoredSpawn->npcType != spawn.npcType ||
        authoredSpawn->spawnPosition.GetX() != spawn.spawnPosition.GetX() ||
        authoredSpawn->spawnPosition.GetY() != spawn.spawnPosition.GetY() ||
        authoredSpawn->wanderRadius != spawn.wanderRadius ||
        authoredSpawn->wanderIntervalTicks != spawn.wanderIntervalTicks ||
        authoredSpawn->maximumActiveCount != spawn.maximumActiveCount ||
        authoredSpawn->respawns != spawn.respawns ||
        authoredSpawn->respawnDelayTicks != spawn.respawnDelayTicks ||
        definition->kind != NpcKind::MONSTER || !definition->combat.has_value() ||
        definition->name.empty() ||
        definition->combat->ratings.attackAccuracy < 0 ||
        definition->combat->ratings.meleeStrength < 0 ||
        definition->combat->ratings.defence < 0 ||
        definition->combat->ratings.maximumHealth <= 0 ||
        definition->combat->attackDurationTicks <= 0 ||
        definition->combat->respawnDelayTicks < 0 ||
        RewardTableRegistry::TryGetRewardTable(
            definition->combat->rewardTableType) == nullptr ||
        !map.IsValidPosition(
            spawn.spawnPosition.GetX(),
            spawn.spawnPosition.GetY()) ||
        spawn.wanderRadius < 0 ||
        (spawn.wanderRadius > 0 && spawn.wanderIntervalTicks <= 0) ||
        (spawn.wanderRadius == 0 && spawn.wanderIntervalTicks != 0) ||
        spawn.maximumActiveCount <= 0 ||
        spawn.respawnDelayTicks < 0 ||
        (!spawn.respawns && spawn.respawnDelayTicks != 0) ||
        (spawn.respawns && spawn.respawnDelayTicks == 0 && definition->combat->respawnDelayTicks <= 0))
    {
        return 0;
    }

    if (definition->combat->aggression.has_value())
    {
        const MonsterAggressionDefinition &aggression =
            definition->combat->aggression.value();
        if (aggression.detectionRadius <= 0 ||
            aggression.leashRadius < aggression.detectionRadius)
        {
            return 0;
        }
    }

    const int monsterId = entityManager.CreateMonster(
        spawn.spawnPosition.GetX(),
        spawn.spawnPosition.GetY(),
        definition->combat->ratings,
        definition->combat->rewardTableType,
        spawn.respawns
            ? std::optional<MonsterRespawnDefinition>{
                  MonsterRespawnDefinition{
                      spawn.respawnDelayTicks > 0 ? spawn.respawnDelayTicks : definition->combat->respawnDelayTicks}}
            : std::nullopt,
        definition->combat->aggression,
        definition->type,
        definition->combat->attackDurationTicks,
        spawn.spawnId,
        spawn.wanderRadius,
        spawn.wanderIntervalTicks);
    if (monsterId == 0)
        return 0;
    bool registered = false;
    try
    {
        registered = npcSpawnManager.RegisterEntity(
            spawn.spawnId, monsterId, currentTick);
    }
    catch (...)
    {
        entityManager.RollbackLastCreatedEntity(monsterId);
        throw;
    }
    if (!registered)
    {
        entityManager.RollbackLastCreatedEntity(monsterId);
        return 0;
    }
    return monsterId;
}

int World::CreateNpc(NpcType npcType, const NpcSpawnDefinition &spawn)
{
    const NpcDefinition *definition = NpcDefinitionDatabase::TryGet(npcType);
    const NpcSpawnDefinition *authored = TryGetStarterSpawn(spawn.spawnId);
    if (definition == nullptr || authored == nullptr || definition->kind != NpcKind::FRIENDLY ||
        definition->combat.has_value() || npcType != spawn.npcType ||
        authored->npcType != npcType || authored->spawnId != spawn.spawnId ||
        authored->spawnPosition.GetX() != spawn.spawnPosition.GetX() ||
        authored->spawnPosition.GetY() != spawn.spawnPosition.GetY() ||
        authored->wanderRadius != spawn.wanderRadius ||
        authored->wanderIntervalTicks != spawn.wanderIntervalTicks ||
        authored->maximumActiveCount != spawn.maximumActiveCount ||
        authored->respawns != spawn.respawns || spawn.respawns ||
        authored->respawnDelayTicks != spawn.respawnDelayTicks || spawn.respawnDelayTicks != 0 ||
        !npcSpawnManager.HasCapacity(spawn.spawnId) ||
        !map.IsValidPosition(spawn.spawnPosition.GetX(), spawn.spawnPosition.GetY()))
        return 0;

    const int id = entityManager.CreateNPC(spawn.spawnPosition.GetX(),
        spawn.spawnPosition.GetY(), npcType, spawn.spawnId);
    if (id == 0) return 0;
    if (!npcSpawnManager.RegisterEntity(spawn.spawnId, id, currentTick))
    {
        entityManager.RollbackLastCreatedEntity(id);
        return 0;
    }
    return id;
}

Entity *World::GetEntityByID(int id)
{
    return entityManager.GetEntityByID(id);
}
const std::vector<std::unique_ptr<Entity>> &
World::GetEntities() const
{
    return entityManager.GetEntities();
}

const std::vector<ResourceNode> &
World::GetResources() const
{
    return objectManager.GetResources();
}

const std::vector<CraftingStation> &
World::GetStations() const
{
    return objectManager.GetStations();
}

const std::vector<GroundItem> &World::GetGroundItems() const
{
    return groundItems;
}

const GroundItem *World::GetGroundItemByID(int id) const
{
    const auto found = std::find_if(groundItems.begin(), groundItems.end(),
        [id](const GroundItem &item) { return item.id == id; });
    return found == groundItems.end() ? nullptr : &*found;
}

const GroundItem *World::GetGroundItemAt(int x, int y) const
{
    const auto found = std::find_if(groundItems.begin(), groundItems.end(),
        [=](const GroundItem &item)
        {
            return item.position.GetX() == x && item.position.GetY() == y;
        });
    return found == groundItems.end() ? nullptr : &*found;
}

const PlayerRecoveryPile *World::GetPlayerRecoveryPile(
    int playerEntityID) const
{
    const auto pile = playerRecoveryPiles.find(playerEntityID);
    return pile == playerRecoveryPiles.end() ? nullptr : &pile->second;
}

EmergencyToolRecovery::Preflight World::InspectEmergencyTool(
    int actorEntityID, ToolType family) const
{
    using EmergencyToolRecovery::Classify;
    if (!EmergencyToolRecovery::IsGatheringFamily(family))
        return Classify(family, false, false, false, false);
    const auto *actor = dynamic_cast<const Player *>(
        entityManager.GetEntityByID(actorEntityID));
    if (actor == nullptr || !actor->IsAlive())
        return Classify(family, false, false, false, false);

    const auto *crafting = GetCraftingSession(actorEntityID);
    const auto *pile = GetPlayerRecoveryPile(actorEntityID);
    const bool liveOwnPile = pile != nullptr &&
        pile->ownerPlayerEntityID == actorEntityID && pile->expiryTick > currentTick;
    bool ownedUsable = false;
    bool recoverableUsable = false;
    for (const auto item : ItemDatabase::GetAllItemTypes())
    {
        const auto &definition = ItemDatabase::Get(item);
        if (definition.GetToolType() != family ||
            !RequirementSystem::RequirementEvaluator::EvaluateAll(
                *actor, definition.GetRequirements()).satisfied)
            continue;
        if (StarterJourney::CountOwned(*actor, item, crafting) > 0)
        {
            ownedUsable = true;
            break;
        }
        if (liveOwnPile && std::any_of(pile->items.begin(), pile->items.end(),
                [item](const ItemAmount &entry)
                { return entry.itemType == item && entry.quantity > 0; }))
            recoverableUsable = true;
    }
    // Ground items have no owner identity. Never count another actor's dropped
    // tool as this actor's property. Future loaners must not be transferable
    // through ground drops; this preflight does not implement that restriction.
    const auto &slots = actor->GetInventory().GetSlots();
    const bool hasFreeSlot = std::any_of(slots.begin(), slots.end(),
        [](const InventorySlot &slot) { return slot.IsEmpty(); });
    return Classify(family, true, ownedUsable, recoverableUsable, hasFreeSlot);
}

CraftingStation *World::GetStationAt(
    int x,
    int y)
{
    return objectManager.GetStationAt(
        x,
        y);
}

ResourceNode *World::GetResourceAt(
    int x,
    int y)
{
    return objectManager.GetResourceAt(x, y);
}
void World::QueueResourceInteraction(
    int entityID,
    int resourceID)
{
    meleeEngagementSystem.ClearEngagement(entityID);
    dialogueSystem.CancelActor(entityID);
    shopSystem.CancelActor(entityID);
    interactionSystem.RequestInteraction(
        entityID,
        resourceID,
        InteractionTargetType::RESOURCE,
        entityManager,
        objectManager);
}

void World::QueueStationInteraction(
    int entityID,
    int stationID)
{
    meleeEngagementSystem.ClearEngagement(entityID);
    dialogueSystem.CancelActor(entityID);
    shopSystem.CancelActor(entityID);
    interactionSystem.RequestInteraction(
        entityID,
        stationID,
        InteractionTargetType::STATION,
        entityManager,
        objectManager);
}

bool World::QueueMeleeEngagementRequest(
    int attackerEntityID,
    int defenderEntityID,
    int durationTicks,
    bool instantOpeningAttack)
{
    if (durationTicks < 1)
    {
        Logger::Game(
            "Melee attack duration must be at least one tick");

        return false;
    }

    if (attackerEntityID == defenderEntityID)
    {
        Logger::Game(
            "You cannot target yourself");

        return false;
    }

    Entity *attackerEntity =
        entityManager.GetEntityByID(
            attackerEntityID);

    Player *attacker =
        dynamic_cast<Player *>(attackerEntity);

    if (attacker == nullptr)
    {
        Logger::Game(
            "Player could not be found");

        return false;
    }

    Entity *defenderEntity =
        entityManager.GetEntityByID(
            defenderEntityID);

    Combatant *defender =
        TryGetCombatant(defenderEntity);

    if (defender == nullptr)
    {
        Logger::Game(
            "The target cannot be engaged in combat");

        return false;
    }

    if (!attacker->IsAlive())
    {
        Logger::Game(
            "Attacker is not alive");

        return false;
    }

    if (!defender->IsAlive())
    {
        Logger::Game(
            "Defender is not alive");

        return false;
    }

    if (!AllowsIntroductoryCombat(attackerEntity, defenderEntity))
        return false;

    // Decline a voluntary lesson fight before cancelling any session or
    // movement. Retaliation and the eventual reward commit remain independent.
    if (attacker->GetTutorialState().GetStep() == TutorialStep::SAFE_COMBAT)
    {
        if (const auto *monster = dynamic_cast<const Monster *>(defenderEntity))
        {
            const auto *table = RewardTableRegistry::TryGetRewardTable(monster->GetRewardTableType());
            if (table && !StarterJourney::CanCarryRewards(*attacker, *table)) return false;
        }
    }

    int attackerX = attackerEntity->GetPosition().GetX();
    int attackerY = attackerEntity->GetPosition().GetY();
    int defenderX = defenderEntity->GetPosition().GetX();
    int defenderY = defenderEntity->GetPosition().GetY();

    std::optional<std::pair<int, int>> destination =
        FindMeleeApproachTile(
            attackerX,
            attackerY,
            defenderX,
            defenderY);

    bool isAdjacent =
        std::abs(attackerX - defenderX) <= 1 &&
        std::abs(attackerY - defenderY) <= 1;

    if (!isAdjacent && !destination.has_value())
    {
        Logger::Game(
            "No reachable adjacent tile exists");

        return false;
    }

    CancelActionsForEntity(
        attackerEntityID,
        ActionCancelReason::NEW_ACTION_STARTED);

    interactionSystem.ClearInteraction(attackerEntityID);

    if (!meleeEngagementSystem.RequestEngagement(
            attackerEntityID,
            defenderEntityID,
            durationTicks,
            entityManager,
            instantOpeningAttack))
    {
        return false;
    }

    dialogueSystem.CancelActor(attackerEntityID);
    shopSystem.CancelActor(attackerEntityID);

    movementSystem.CancelMovement(attackerEntityID);

    if (isAdjacent)
    {
        bool started = TryStartMeleeEngagement(
            attackerEntityID,
            defenderEntityID,
            durationTicks,
            instantOpeningAttack);

        meleeEngagementSystem.ClearEngagement(
            attackerEntityID);

        return started;
    }

    movementSystem.QueueDestination(
        attackerEntityID,
        Position(destination->first, destination->second),
        entityManager,
        map);

    return true;
}

void World::CancelActionsForEntity(
    int entityID,
    ActionCancelReason reason)
{
    std::optional<CancelledActionSnapshot> cancelledAction =
        actionManager.CancelActionsForEntity(
            entityID,
            reason);

    if (cancelledAction.has_value())
    {
        RecordActionCancelledEvent(
            cancelledAction.value());
    }
}

void World::CancelGatheringForToolChange(
    int entityID)
{
    const Action *action =
        actionManager.GetActionForEntity(
            entityID);

    if (action != nullptr &&
        action->GetType() ==
            ActionType::GATHERING)
    {
        CancelActionsForEntity(
            entityID,
            ActionCancelReason::INVALID_TOOL);
    }

    const auto interaction = interactionSystem.GetInteraction(entityID);
    if (interaction.has_value() && interaction->targetType ==
                                       InteractionTargetType::RESOURCE)
    {
        interactionSystem.ClearInteraction(entityID);
    }
}

void World::ClearPendingResourceInteraction(
    int entityID)
{
    const auto interaction = interactionSystem.GetInteraction(entityID);
    if (interaction.has_value() && interaction->targetType ==
                                       InteractionTargetType::RESOURCE)
    {
        interactionSystem.ClearInteraction(entityID);
    }
}

void World::ClearPendingStationInteraction(
    int entityID)
{
    const auto interaction = interactionSystem.GetInteraction(entityID);
    if (interaction.has_value() && interaction->targetType ==
                                       InteractionTargetType::STATION)
    {
        interactionSystem.ClearInteraction(entityID);
    }
}

bool World::HasPendingMeleeEngagement(
    int entityID) const
{
    return meleeEngagementSystem.HasEngagement(entityID);
}

std::optional<int> World::GetMeleeTargetEntityID(
    int attackerEntityID) const
{
    return meleeEngagementSystem.GetTargetEntityID(attackerEntityID);
}

void World::ProcessMeleeEngagementSystem()
{
    const std::vector<MeleeEngagementIntent> intents =
        meleeEngagementSystem.Evaluate(entityManager);

    for (const MeleeEngagementIntent &intent : intents)
    {
        if (intent.type ==
            MeleeEngagementIntentType::CLEAR_ENGAGEMENT)
        {
            continue;
        }

        if (actionManager.HasActionForEntity(intent.attackerEntityID))
        {
            meleeEngagementSystem.ClearEngagement(
                intent.attackerEntityID);
            continue;
        }

        if (intent.type == MeleeEngagementIntentType::ATTACK_TARGET)
        {
            const bool started = TryStartMeleeEngagement(
                intent.attackerEntityID,
                intent.targetEntityID,
                intent.durationTicks,
                intent.instantOpeningAttack);
            meleeEngagementSystem.ClearEngagement(
                intent.attackerEntityID);
            (void)started;
            continue;
        }

        if (movementSystem.HasMovement(intent.attackerEntityID))
        {
            continue;
        }

        Entity *attackerEntity = entityManager.GetEntityByID(
            intent.attackerEntityID);
        Entity *targetEntity = entityManager.GetEntityByID(
            intent.targetEntityID);
        if (attackerEntity == nullptr || targetEntity == nullptr)
        {
            meleeEngagementSystem.ClearEngagement(intent.attackerEntityID);
            continue;
        }

        const std::optional<std::pair<int, int>> destination =
            FindMeleeApproachTile(
                attackerEntity->GetPosition().GetX(),
                attackerEntity->GetPosition().GetY(),
                targetEntity->GetPosition().GetX(),
                targetEntity->GetPosition().GetY());

        if (!destination.has_value() ||
            !movementSystem.QueueDestination(
                intent.attackerEntityID,
                Position(destination->first, destination->second),
                entityManager,
                map))
        {
            meleeEngagementSystem.ClearEngagement(intent.attackerEntityID);
        }
    }
}

const Action *
World::GetActionForEntity(
    int entityID) const
{
    return actionManager
        .GetActionForEntity(entityID);
}

const CraftingSessionSnapshot *World::GetCraftingSession(
    int actorEntityID) const
{
    return craftingSessionSystem.Get(actorEntityID);
}

const ActiveBankSession *World::GetBankSession(int actorEntityID) const
{
    const auto found = activeBankSessions.find(actorEntityID);
    return found == activeBankSessions.end() ? nullptr : &found->second;
}

bool World::ConsumeOpenedStation(
    int entityID,
    StationType &stationType)
{
    auto stationIterator =
        openedStations.find(entityID);

    if (stationIterator ==
        openedStations.end())
    {
        return false;
    }

    stationType = stationIterator->second;
    openedStations.erase(stationIterator);

    return true;
}

bool World::HasActiveStation(
    int entityID) const
{
    return activeStations.contains(entityID);
}

bool World::IsStationUsableForRecipeValidation(
    int entityID,
    StationType requiredStationType) const
{
    return IsStationUsable(
        entityID,
        requiredStationType);
}

bool World::IsStationUsable(
    int entityID,
    StationType requiredStationType) const
{
    auto activeStationIterator =
        activeStations.find(entityID);

    if (activeStationIterator ==
        activeStations.end())
    {
        return false;
    }

    const Entity *entity =
        entityManager.GetEntityByID(
            entityID);

    const CraftingStation *station =
        objectManager.GetStationByID(
            activeStationIterator->second);

    if (entity == nullptr ||
        station == nullptr)
    {
        return false;
    }

    if (station->GetStationType() !=
        requiredStationType)
    {
        return false;
    }

    int distanceX = std::abs(
        entity->GetPosition().GetX() -
        station->GetX());

    int distanceY = std::abs(
        entity->GetPosition().GetY() -
        station->GetY());

    bool isAdjacent =
        distanceX <= 1 && distanceY <= 1;

    if (!isAdjacent)
    {
        return false;
    }

    return true;
}

void World::CleanupInvalidActiveStationEntry(
    int entityID,
    StationType requiredStationType)
{
    auto activeStationIterator =
        activeStations.find(entityID);

    if (activeStationIterator ==
        activeStations.end())
    {
        return;
    }

    Entity *entity =
        entityManager.GetEntityByID(
            entityID);

    CraftingStation *station =
        objectManager.GetStationByID(
            activeStationIterator->second);

    if (entity == nullptr ||
        station == nullptr)
    {
        activeStations.erase(
            activeStationIterator);
        return;
    }

    if (station->GetStationType() !=
        requiredStationType)
    {
        return;
    }

    int distanceX = std::abs(
        entity->GetPosition().GetX() -
        station->GetX());

    int distanceY = std::abs(
        entity->GetPosition().GetY() -
        station->GetY());

    bool isAdjacent =
        distanceX <= 1 && distanceY <= 1;

    if (!isAdjacent)
    {
        activeStations.erase(
            activeStationIterator);
    }
}

bool World::CanUseStation(
    int entityID,
    StationType requiredStationType)
{
    bool usable =
        IsStationUsable(
            entityID,
            requiredStationType);

    if (!usable)
    {
        CleanupInvalidActiveStationEntry(
            entityID,
            requiredStationType);
    }

    return usable;
}

void World::CloseStationInteraction(
    int entityID)
{
    TrySettleCraftingSession(entityID);
    ClearPendingStationInteraction(entityID);

    openedStations.erase(entityID);

    activeStations.erase(entityID);
    activeBankSessions.erase(entityID);
}

bool World::TrySettleCraftingSession(int actorEntityID)
{
    const CraftingSessionSnapshot *session =
        craftingSessionSystem.Get(actorEntityID);
    if (session == nullptr)
        return true;

    Player *player = dynamic_cast<Player *>(
        entityManager.GetEntityByID(actorEntityID));
    if (player == nullptr)
        return false;

    std::map<ItemType, long long> totals;
    AddSessionTotals(totals, *session);
    std::vector<ItemAmount> additions;
    for (const auto &[itemType, quantity] : totals)
    {
        if (quantity <= 0 || quantity > std::numeric_limits<int>::max())
            return false;
        additions.push_back(ItemAmount{itemType, static_cast<int>(quantity)});
    }

    if (!player->GetInventory().TryAddItemsAtomically(additions))
        return false;
    craftingSessionSystem.Remove(actorEntityID);
    return true;
}

bool World::TryReplaceCraftingSessionState(
    const ReplaceCraftingSessionStateCommand &command)
{
    Player *player = dynamic_cast<Player *>(
        entityManager.GetEntityByID(command.actorEntityID));
    const CraftingSessionSnapshot *current =
        craftingSessionSystem.Get(command.actorEntityID);
    const auto activeStation = activeStations.find(command.actorEntityID);
    if (player == nullptr || !player->IsAlive() || current == nullptr ||
        current->sessionId != command.sessionId ||
        current->revision != command.expectedRevision ||
        activeStation == activeStations.end() ||
        activeStation->second != current->stationObjectID ||
        !IsStationUsable(command.actorEntityID, StationType::CRAFTING_TABLE))
        return false;

    CraftingSessionSnapshot requested = *current;
    requested.cursor = command.cursor;
    requested.inputSlots = command.inputSlots;

    if (!InventoryStackOperations::IsCanonicalStack(requested.cursor))
        return false;
    for (const InventorySlot &slot : requested.inputSlots)
        if (!InventoryStackOperations::IsCanonicalStack(slot))
            return false;

    std::map<ItemType, long long> before;
    std::map<ItemType, long long> after;
    AddSessionTotals(before, *current);
    AddSessionTotals(after, requested);
    std::vector<ItemAmount> removals;
    std::vector<ItemAmount> additions;
    for (ItemType itemType : ItemDatabase::GetAllItemTypes())
    {
        const long long difference = after[itemType] - before[itemType];
        if (difference > std::numeric_limits<int>::max() ||
            difference < -static_cast<long long>(std::numeric_limits<int>::max()))
            return false;
        if (difference > 0)
            removals.push_back(ItemAmount{itemType, static_cast<int>(difference)});
        else if (difference < 0)
            additions.push_back(ItemAmount{itemType, static_cast<int>(-difference)});
    }

    if (!player->GetInventory().TryApplyTransactionAtomically(
            removals, additions))
        return false;
    if (!craftingSessionSystem.ReplaceState(
            command.actorEntityID, command.sessionId, command.expectedRevision,
            command.cursor, command.inputSlots))
    {
        player->GetInventory().TryApplyTransactionAtomically(
            additions, removals);
        return false;
    }
    return true;
}

bool World::TryReplaceCraftingInteractionState(
    const ReplaceCraftingInteractionStateCommand &command)
{
    Player *player = dynamic_cast<Player *>(entityManager.GetEntityByID(command.actorEntityID));
    const CraftingSessionSnapshot *current = craftingSessionSystem.Get(command.actorEntityID);
    const auto activeStation = activeStations.find(command.actorEntityID);
    if (player == nullptr || !player->IsAlive() || current == nullptr ||
        current->sessionId != command.sessionId || current->revision != command.expectedRevision ||
        activeStation == activeStations.end() || activeStation->second != current->stationObjectID ||
        !IsStationUsable(command.actorEntityID, StationType::CRAFTING_TABLE)) return false;

    for (const InventorySlot &slot : command.inventorySlots)
        if (!InventoryStackOperations::IsCanonicalStack(slot)) return false;
    if (!InventoryStackOperations::IsCanonicalStack(command.cursor)) return false;
    for (const InventorySlot &slot : command.inputSlots)
        if (!InventoryStackOperations::IsCanonicalStack(slot)) return false;

    std::map<ItemType, long long> before;
    std::map<ItemType, long long> after;
    for (const InventorySlot &slot : player->GetInventory().GetSlots())
        if (!slot.IsEmpty()) before[slot.GetItemType()] += slot.GetAmount();
    AddSessionTotals(before, *current);
    for (const InventorySlot &slot : command.inventorySlots)
        if (!slot.IsEmpty()) after[slot.GetItemType()] += slot.GetAmount();
    CraftingSessionSnapshot requested = *current;
    requested.cursor = command.cursor;
    requested.inputSlots = command.inputSlots;
    AddSessionTotals(after, requested);
    if (before != after) return false;

    const auto originalInventory = player->GetInventory().GetSlots();
    if (!player->GetInventory().TryReplaceSlotsAtomically(command.inventorySlots)) return false;
    if (!craftingSessionSystem.ReplaceState(command.actorEntityID, command.sessionId,
            command.expectedRevision, command.cursor, command.inputSlots))
    {
        player->GetInventory().TryReplaceSlotsAtomically(originalInventory);
        return false;
    }
    return true;
}

void World::RevalidateCraftingSessions()
{
    for (int actorEntityID : craftingSessionSystem.GetActorEntityIDs())
    {
        Entity *entity = entityManager.GetEntityByID(actorEntityID);
        Player *player = dynamic_cast<Player *>(entity);
        if (player == nullptr || !player->IsAlive() ||
            !IsStationUsable(actorEntityID, StationType::CRAFTING_TABLE))
            CloseStationInteraction(actorEntityID);
    }
}

bool World::TryStartRecipeAction(
    int entityID,
    RecipeType recipeType)
{
    Entity *entity =
        entityManager.GetEntityByID(
            entityID);

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        Logger::Game(
            "Player could not be found");

        return false;
    }

    if (!player->IsAlive())
    {
        Logger::Game(
            "Attacker is not alive");

        return false;
    }

    if (actionManager.HasActionForEntity(
            entityID))
    {
        Logger::Game(
            "You are already performing an action");

        return false;
    }

    ActionValidationResult validation =
        ValidateRecipeAction(
            entityID,
            recipeType);

    if (!validation.valid)
    {
        if (!validation.message.empty())
        {
            Logger::Game(
                validation.message);
        }

        return false;
    }

    const RecipeDefinition &recipe =
        RecipeDatabase::Get(
            recipeType);
    const int skillLevel = recipe.GetRequiredSkill() == SkillType::NONE
        ? 1
        : player->GetSkills().GetSkill(recipe.GetRequiredSkill()).GetLevel();
    const int durationTicks = RecipeProductionPacing::GetDurationTicks(
        recipe, skillLevel);

    StartAction(
        Action(
            ActionType::RECIPE,
            recipe.GetName(),
            durationTicks,
            entityID,
            static_cast<int>(
                recipeType),
            true));

    Logger::Game(
        "You begin " +
        recipe.GetName());

    return true;
}

bool World::TryStartMeleeAttack(
    int attackerEntityID,
    int defenderEntityID,
    int durationTicks)
{
    return TryStartMeleeAction(
        attackerEntityID,
        defenderEntityID,
        durationTicks,
        false);
}

bool World::TryStartMeleeEngagement(
    int attackerEntityID,
    int defenderEntityID,
    int durationTicks,
    bool instantOpeningAttack)
{
    if (!meleeEngagementSystem.RequestEngagement(
            attackerEntityID,
            defenderEntityID,
            durationTicks,
            entityManager,
            instantOpeningAttack))
    {
        return false;
    }

    bool started = TryStartMeleeAction(
        attackerEntityID,
        defenderEntityID,
        durationTicks,
        true,
        instantOpeningAttack);

    if (!started)
    {
        meleeEngagementSystem.ClearEngagement(attackerEntityID);
        return false;
    }

    meleeEngagementSystem.ClearEngagement(attackerEntityID);

    Entity *attackerEntity =
        entityManager.GetEntityByID(
            attackerEntityID);

    Entity *defenderEntity =
        entityManager.GetEntityByID(
            defenderEntityID);

    Player *attacker =
        dynamic_cast<Player *>(attackerEntity);

    Monster *defender =
        dynamic_cast<Monster *>(defenderEntity);

    if (attacker != nullptr &&
        defender != nullptr)
    {
        TryStartMonsterRetaliation(
            defenderEntityID,
            attackerEntityID);
    }

    return true;
}

ActionValidationResult World::ValidateMeleeStartAction(
    int attackerEntityID,
    int defenderEntityID,
    int durationTicks)
{
    if (durationTicks < 1)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Melee attack duration must be at least one tick"};
    }

    if (actionManager.HasActionForEntity(
            attackerEntityID))
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "You are already performing an action"};
    }

    return ValidateMeleeAttackAction(
        attackerEntityID,
        defenderEntityID);
}

bool World::TryStartMeleeAction(
    int attackerEntityID,
    int defenderEntityID,
    int durationTicks,
    bool repeating,
    bool instantOpeningAttack)
{
    ActionValidationResult validation =
        ValidateMeleeStartAction(
            attackerEntityID,
            defenderEntityID,
            durationTicks);

    if (!validation.valid)
    {
        if (!validation.message.empty())
        {
            Logger::Game(
                validation.message);
        }

        return false;
    }

    lastMeleeAttackResult.reset();

    StartAction(
        Action(
            ActionType::MELEE_ATTACK,
            "Melee attack",
            durationTicks,
            attackerEntityID,
            defenderEntityID,
            repeating,
            instantOpeningAttack));

    if (!instantOpeningAttack)
    {
        meleeAttackPresentations[attackerEntityID] = MeleeAttackPresentation{
            attackerEntityID, defenderEntityID, durationTicks, durationTicks};
    }

    return true;
}

std::optional<std::pair<int, int>> World::FindMeleeApproachTile(
    int attackerX,
    int attackerY,
    int defenderX,
    int defenderY)
{
    Pathfinder pathfinder;

    for (const auto &offset : MeleeAdjacentOffsets)
    {
        int candidateX = defenderX + offset.first;
        int candidateY = defenderY + offset.second;

        if (candidateX == defenderX &&
            candidateY == defenderY)
        {
            continue;
        }

        if (!map.IsValidPosition(candidateX, candidateY))
        {
            continue;
        }

        std::vector<PathStep> path = pathfinder.FindPath(
            map,
            attackerX,
            attackerY,
            candidateX,
            candidateY);

        if (path.empty())
        {
            if (attackerX == candidateX &&
                attackerY == candidateY)
            {
                return std::pair<int, int>{
                    candidateX,
                    candidateY};
            }

            continue;
        }

        const PathStep &finalStep = path.back();

        if (finalStep.x != candidateX ||
            finalStep.y != candidateY)
        {
            continue;
        }

        return std::pair<int, int>{
            candidateX,
            candidateY};
    }

    return std::nullopt;
}

const std::optional<MeleeAttackResult> &
World::GetLastMeleeAttackResult() const
{
    return lastMeleeAttackResult;
}

const std::map<int, MeleeCombatFeedback> &
World::GetMeleeCombatFeedbacks() const
{
    return meleeCombatFeedbacks;
}

const std::map<int, MeleeAttackPresentation> &
World::GetMeleeAttackPresentations() const
{
    return meleeAttackPresentations;
}

const std::vector<EntityDiedEvent> &
World::GetEntityDiedEvents() const
{
    return entityDiedEvents;
}

const World::PlayerDeathRecovery *World::GetPlayerDeathRecovery(
    int playerEntityID) const
{
    const auto recovery = playerDeathRecoveries.find(playerEntityID);
    return recovery == playerDeathRecoveries.end()
        ? nullptr
        : &recovery->second;
}

const std::vector<ActionLifecycleEvent> &
World::GetActionLifecycleEvents() const
{
    return publishedActionLifecycleEvents;
}

int World::GetScheduledMonsterRespawnCount() const
{
    return static_cast<int>(
        monsterRespawnEventIDs.size());
}

bool World::HasScheduledMonsterRespawn(
    int monsterEntityID) const
{
    return monsterRespawnEventIDs.find(
               monsterEntityID) !=
           monsterRespawnEventIDs.end();
}

std::optional<int> World::GetScheduledMonsterRespawnTick(
    int monsterEntityID) const
{
    auto iterator =
        monsterRespawnEventIDs.find(
            monsterEntityID);

    if (iterator ==
        monsterRespawnEventIDs.end())
    {
        return std::nullopt;
    }

    std::optional<ScheduledEvent> event =
        tickScheduler.GetScheduledEvent(iterator->second);
    return event.has_value()
               ? std::optional<int>(event->dueTick)
               : std::nullopt;
}

int World::GetCurrentTick() const
{
    return currentTick;
}

void World::UpdateMeleeCombatFeedback()
{
    auto iterator = meleeCombatFeedbacks.begin();

    while (iterator != meleeCombatFeedbacks.end())
    {
        if (iterator->second.remainingTicks <= 0)
        {
            iterator = meleeCombatFeedbacks.erase(iterator);
            continue;
        }

        iterator->second.remainingTicks--;

        if (iterator->second.remainingTicks <= 0)
        {
            iterator = meleeCombatFeedbacks.erase(iterator);
            continue;
        }

        ++iterator;
    }
}

void World::UpdateMeleeAttackPresentations()
{
    for (auto presentation = meleeAttackPresentations.begin();
         presentation != meleeAttackPresentations.end();)
    {
        presentation->second.remainingTicks--;
        if (presentation->second.remainingTicks <= 0)
            presentation = meleeAttackPresentations.erase(presentation);
        else
            ++presentation;
    }
}

void World::RecordMeleeCombatFeedback(
    int attackerEntityID,
    int defenderEntityID,
    const MeleeAttackResult &result)
{
    meleeAttackPresentations.erase(attackerEntityID);
    meleeCombatFeedbacks[defenderEntityID] = MeleeCombatFeedback{
        attackerEntityID,
        defenderEntityID,
        result.didHit,
        result.actualDamageApplied,
        MeleeCombatFeedbackLifetimeTicks};
    auto &feedback = meleeCombatFeedbacks[defenderEntityID];
    feedback.completionTick = currentTick;
    if (const auto *attacker = entityManager.GetEntityByID(attackerEntityID))
    {
        feedback.attackerX = attacker->GetPosition().GetX();
        feedback.attackerY = attacker->GetPosition().GetY();
        if (const auto *player = dynamic_cast<const Player *>(attacker))
            feedback.weapon = player->GetEquipment().GetEquippedItem(EquipmentSlotType::WEAPON);
    }
    if (const auto *defender = entityManager.GetEntityByID(defenderEntityID))
    {
        feedback.defenderX = defender->GetPosition().GetX();
        feedback.defenderY = defender->GetPosition().GetY();
    }
    meleeCombatEvents.push_back(feedback);
}

void World::AwardMeleeStyleExperience(
    int attackerEntityID,
    const MeleeAttackResult &result)
{
    if (!result.didHit || result.actualDamageApplied <= 0) return;
    Player *player = dynamic_cast<Player *>(
        entityManager.GetEntityByID(attackerEntityID));
    if (player == nullptr) return;

    const int damage = result.actualDamageApplied;
    switch (player->GetCombatStyle())
    {
    case CombatStyle::ACCURATE:
        player->GetSkills().AddXP(SkillType::ATTACK, damage * 4);
        break;
    case CombatStyle::AGGRESSIVE:
        player->GetSkills().AddXP(SkillType::ATTACK, damage * 5);
        break;
    case CombatStyle::DEFENSIVE:
        player->GetSkills().AddXP(SkillType::ATTACK, damage * 2);
        player->GetSkills().AddXP(SkillType::DEFENCE, damage * 2);
        break;
    }
}

void World::Update()
{
    Logger::Debug("Updating World");

    entityDiedEvents.clear();
    meleeCombatEvents.clear();
    gatheringRewardEvents.clear();
    publishedActionLifecycleEvents.clear();
    publishedNpcTalkEvents.clear();
    publishedShopOpenedEvents.clear();
    publishedShopTransactionEvents.clear();
    respawnedMonsterEntityIDsThisTick.clear();

    publishedCommandProcessingResults.clear();
    pendingCommandProcessingResults.clear();
    bankDepositorsThisTick.clear();
    ProcessQueuedCommands();

    currentTick++;

    ProcessScheduledEvents();

    ProcessPlayerRespawns();

    UpdateMeleeCombatFeedback();
    UpdateMeleeAttackPresentations();
    ProcessDeadCombatantCleanup();

    ProcessMovementSystem();
    ProcessGroundItemPickups();
    ProcessPlayerRecoveryPiles();
    ProcessInteractionSystem();
    RevalidateCraftingSessions();

    objectManager.Update();

    std::vector<Action> completedActions =
        actionManager.Update(currentTick);

    ProcessCompletedActions(completedActions);

    entityManager.Update(*this);
    ProcessMovementRequests();
    ProcessAggressiveMonsters();
    ProcessMeleeEngagementSystem();
    ProcessEntityDeathRewards();
    ScheduleMonsterRespawnsFromDeathEvents();
    TickPlayerStatusEffects();
    ProcessTutorialProgress();
    PublishActionLifecycleEvents();

    publishedCommandProcessingResults =
        std::move(pendingCommandProcessingResults);
    publishedNpcTalkEvents = std::move(pendingNpcTalkEvents);
    pendingNpcTalkEvents.clear();
    publishedShopOpenedEvents = std::move(pendingShopOpenedEvents);
    pendingShopOpenedEvents.clear();
    publishedShopTransactionEvents = std::move(pendingShopTransactionEvents);
    pendingShopTransactionEvents.clear();
}

void World::ProcessTutorialProgress()
{
    Player *soloPlayer = nullptr;
    std::size_t playerCount = 0;
    for (const auto &owner : entityManager.GetEntities())
    {
        Player *player = dynamic_cast<Player *>(owner.get());
        if (player == nullptr) continue;
        ++playerCount;
        soloPlayer = player;
        if (player->GetTutorialState().IsCompleted()) continue;
        const TutorialStep step = player->GetTutorialState().GetStep();
        bool complete = false;
        switch (step)
        {
        case TutorialStep::MEET_GUIDE:
        {
            const auto *session = dialogueSystem.GetSession(player->GetID());
            complete = session != nullptr && session->npcType == NpcType::DEVELOPMENT_GUIDE;
            break;
        }
        case TutorialStep::GATHER_LOG:
        case TutorialStep::MAKE_PLANKS:
        case TutorialStep::MINE_ORES:
        case TutorialStep::SMELT_BRONZE:
        case TutorialStep::CRAFT_WEAPON:
        case TutorialStep::EQUIP_WEAPON:
            complete = StarterJourney::MaterialsReady(*player, step,
                craftingSessionSystem.Get(player->GetID()));
            break;
        case TutorialStep::SAFE_COMBAT:
            complete = std::any_of(entityDiedEvents.begin(), entityDiedEvents.end(),
                [&](const EntityDiedEvent &event)
                {
                    return event.killerEntityID == player->GetID();
                });
            break;
        case TutorialStep::LOOT_AND_BANK:
            complete = bankDepositorsThisTick.contains(player->GetID());
            break;
        case TutorialStep::RETURN_AND_CHOOSE:
        {
            const QuestRecord *gathering = player->GetQuestJournal().TryGet(
                QuestId::GATHERING_BASICS);
            const auto *session = dialogueSystem.GetSession(player->GetID());
            complete = gathering != nullptr &&
                gathering->state == QuestState::COMPLETED &&
                session != nullptr && session->npcType == NpcType::DEVELOPMENT_GUIDE;
            break;
        }
        case TutorialStep::COMPLETE:
            break;
        }
        if (complete) player->GetTutorialState().Advance();
    }

    // The normal death reward pass has already run. Keep the private target
    // registered through that pass and checkpoint advancement, then retire
    // it before the tick returns. Also retire stale/abandoned owner bindings
    // (death, skip or completion via an ordinary kill) without resetting HP.
    std::vector<int> retiredPracticeTargets;
    for (const auto &entity : entityManager.GetEntities())
    {
        const auto *monster = dynamic_cast<const Monster *>(entity.get());
        if (!monster || !monster->GetIntroductoryOwnerID()) continue;
        const auto *owner = entityManager.GetEntityByID(*monster->GetIntroductoryOwnerID());
        // The current raw entity collection has no viewer-specific filtering.
        // Keep the first playable candidate solo-only until that exists.
        if (playerCount != 1 || !AllowsIntroductoryCombat(owner, monster))
            retiredPracticeTargets.push_back(monster->GetID());
    }
    for (int targetID : retiredPracticeTargets)
        RemoveEntity(targetID);

    // Spawn only after all entity iteration and retirement have finished.
    // Stay in the authored passive Mossling area, not beside a bank, furnace
    // or arbitrary player location. Imported maps supply their own anchor.
    if (playerCount != 1 || !soloPlayer || !soloPlayer->IsAlive() ||
        soloPlayer->GetTutorialState().GetStep() != TutorialStep::SAFE_COMBAT)
        return;
    const int ownerID = soloPlayer->GetID();
    for (const auto &entity : entityManager.GetEntities())
    {
        const auto *monster = dynamic_cast<const Monster *>(entity.get());
        if (monster && monster->GetIntroductoryOwnerID() == ownerID)
            return;
    }

    const auto *spawn = TryGetStarterSpawn(NpcSpawnId::PASSIVE_DEVELOPMENT_SPAWN);
    if (!spawn || spawn->npcType != NpcType::PASSIVE_DEVELOPMENT_MONSTER)
        return;
    using IntroductoryMosslingPlacement::Tile;
    const Tile ownerTile{soloPlayer->GetPosition().GetX(), soloPlayer->GetPosition().GetY()};
    const Tile anchor{spawn->spawnPosition.GetX(), spawn->spawnPosition.GetY()};
    const auto tile = IntroductoryMosslingPlacement::Find(ownerTile, anchor,
        [&](Tile candidate) {
            return map.IsValidPosition(candidate.first, candidate.second);
        },
        [&](Tile candidate) {
            if (map.GetBuildingAt(candidate.first, candidate.second)) return false;
            return std::none_of(entityManager.GetEntities().begin(), entityManager.GetEntities().end(),
                [&](const auto &entity) {
                    return entity->GetPosition().GetX() == candidate.first &&
                        entity->GetPosition().GetY() == candidate.second;
                });
        });
    if (tile)
        entityManager.CreateIntroductoryMossling(ownerID, tile->first, tile->second);
}

void World::ProcessGroundItemPickups()
{
    for (auto pending = pendingGroundItemPickups.begin();
         pending != pendingGroundItemPickups.end();)
    {
        Player *actor = dynamic_cast<Player *>(
            entityManager.GetEntityByID(pending->first));
        const auto item = std::find_if(groundItems.begin(), groundItems.end(),
            [&](const GroundItem &candidate)
            {
                return candidate.id == pending->second;
            });
        if (actor == nullptr || !actor->IsAlive() || item == groundItems.end())
        {
            pending = pendingGroundItemPickups.erase(pending);
            continue;
        }

        const int dx = std::abs(actor->GetPosition().GetX() -
            item->position.GetX());
        const int dy = std::abs(actor->GetPosition().GetY() -
            item->position.GetY());
        if (dx <= 1 && dy <= 1)
        {
            if (actor->GetInventory().CanAddItem(item->itemType, item->amount) &&
                actor->GetInventory().AddItem(item->itemType, item->amount))
            {
                groundItems.erase(item);
            }
            pending = pendingGroundItemPickups.erase(pending);
            continue;
        }
        if (!HasActiveMovementPath(actor->GetID()))
        {
            pending = pendingGroundItemPickups.erase(pending);
            continue;
        }
        ++pending;
    }
}

void World::ProcessPlayerRecoveryPiles()
{
    for (auto pile = playerRecoveryPiles.begin();
         pile != playerRecoveryPiles.end();)
    {
        Player *owner = dynamic_cast<Player *>(
            entityManager.GetEntityByID(pile->first));
        if (owner == nullptr)
        {
            pile = playerRecoveryPiles.erase(pile);
            continue;
        }

        if (currentTick >= pile->second.expiryTick)
        {
            Logger::Game(
                "[RECOVERY] Protected pile for player " +
                std::to_string(owner->GetID()) + " expired");
            pile = playerRecoveryPiles.erase(pile);
            continue;
        }

        const int dx = std::abs(owner->GetPosition().GetX() -
            pile->second.position.GetX());
        const int dy = std::abs(owner->GetPosition().GetY() -
            pile->second.position.GetY());
        if (!owner->IsAlive() || dx > 1 || dy > 1)
        {
            ++pile;
            continue;
        }

        if (!owner->GetInventory().TryAddItemsAtomically(
                pile->second.items))
        {
            if (TryClaimOversizedRecoveryPile(owner->GetInventory(), pile->second.items))
                Logger::Game("[RECOVERY] Player " + std::to_string(owner->GetID()) +
                    " recovered part of an oversized legacy pile");
            ++pile;
            continue;
        }

        Logger::Game(
            "[RECOVERY] Player " + std::to_string(owner->GetID()) +
            " recovered their protected inventory pile");
        pile = playerRecoveryPiles.erase(pile);
    }
}

const std::vector<NpcTalkEvent> &World::GetNpcTalkEvents() const
{
    return publishedNpcTalkEvents;
}

const ActiveDialogueSession *World::GetActiveDialogueSession(int actorEntityID) const
{
    return dialogueSystem.GetSession(actorEntityID);
}

const ActiveShopSession *World::GetActiveShopSession(int actorEntityID) const
{
    return shopSystem.GetSession(actorEntityID);
}

const std::vector<ShopOpenedEvent> &World::GetShopOpenedEvents() const
{
    return publishedShopOpenedEvents;
}

const std::vector<ShopTransactionEvent> &World::GetShopTransactionEvents() const
{
    return publishedShopTransactionEvents;
}

std::uint64_t World::EnqueueCommand(
    ServerCommandData command)
{
    return serverCommandQueue.Enqueue(
        std::move(command));
}

const std::vector<CommandProcessingResult> &
World::GetCommandProcessingResults() const
{
    return publishedCommandProcessingResults;
}

void World::ProcessQueuedCommands()
{
    // Only the commands present at this boundary belong to this update.
    // Any command enqueued by processing code waits for the next update.
    const std::size_t batchCount =
        serverCommandQueue.GetCount();

    for (std::size_t index = 0;
         index < batchCount;
         ++index)
    {
        std::optional<ServerCommand> nextCommand =
            serverCommandQueue.PopNext();

        if (!nextCommand.has_value())
        {
            break;
        }

        const ServerCommand &command =
            nextCommand.value();

        std::visit(
            [&](const auto &data)
            {
                using CommandType =
                    std::decay_t<decltype(data)>;

                CommandResultCode resultCode =
                    CommandResultCode::GAMEPLAY_REJECTED;

                Entity *actorEntity =
                    entityManager.GetEntityByID(
                        data.actorEntityID);

                Player *actor =
                    dynamic_cast<Player *>(actorEntity);

                if (actor == nullptr)
                {
                    resultCode =
                        CommandResultCode::INVALID_ACTOR;
                }
                else if constexpr (
                    std::is_same_v<CommandType, MoveCommand>)
                {
                    if (!map.IsInBounds(
                            data.destination.GetX(),
                            data.destination.GetY()))
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (actor->IsAlive())
                    {
                        CloseStationInteraction(
                            data.actorEntityID);
                        ClearPendingResourceInteraction(
                            data.actorEntityID);
                        interactionSystem.ClearInteraction(data.actorEntityID);
                        dialogueSystem.CancelActor(data.actorEntityID);
                        QueueMovementDestination(
                            MovementDestinationRequest(
                                data.actorEntityID,
                                data.destination.GetX(),
                                data.destination.GetY()));
                        resultCode =
                            CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, AttackCommand>)
                {
                    if (entityManager.GetEntityByID(
                            data.targetEntityID) == nullptr)
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (QueueMeleeEngagementRequest(
                                 data.actorEntityID,
                                 data.targetEntityID,
                                 4,
                                 true))
                    {
                        resultCode =
                            CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   UseInventoryItemCommand>)
                {
                    if (data.inventorySlotIndex < 0 ||
                        data.inventorySlotIndex >=
                            Inventory::SlotCount)
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (TryConsumeFood(
                                 data.actorEntityID,
                                 data.inventorySlotIndex) ||
                             TryEquipInventoryItem(
                                 data.actorEntityID,
                                 data.inventorySlotIndex))
                    {
                        resultCode =
                            CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, DropInventoryItemCommand>)
                {
                    if (data.inventorySlotIndex < 0 ||
                        data.inventorySlotIndex >= Inventory::SlotCount ||
                        data.amount <= 0)
                    {
                        resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else
                    {
                        const InventorySlot &slot = actor->GetInventory()
                            .GetSlots()[data.inventorySlotIndex];
                        if (!slot.IsEmpty() && slot.GetAmount() >= data.amount)
                        {
                            const ItemType itemType = slot.GetItemType();
                            const int x = actor->GetPosition().GetX();
                            const int y = actor->GetPosition().GetY();
                            if (EmergencyToolRecovery::IsLoaner(itemType))
                                resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                            else if (StarterJourney::ProtectsLastTool(*actor, itemType, data.amount))
                                actor->GetTutorialState().RecordProtectedTool();
                            else if (actor->GetInventory().RemoveItemFromSlot(
                                    data.inventorySlotIndex, data.amount))
                            {
                                auto existing = std::find_if(
                                    groundItems.begin(), groundItems.end(),
                                    [=](const GroundItem &item)
                                    {
                                        return item.itemType == itemType &&
                                            item.position.GetX() == x &&
                                            item.position.GetY() == y;
                                    });
                                if (existing == groundItems.end() ||
                                    existing->amount >
                                        std::numeric_limits<int>::max() - data.amount)
                                {
                                    groundItems.push_back(GroundItem{
                                        nextGroundItemID++, itemType, data.amount,
                                        Position(x, y)});
                                }
                                else
                                {
                                    existing->amount += data.amount;
                                }
                                resultCode = CommandResultCode::ACCEPTED;
                            }
                        }
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, TakeGroundItemCommand>)
                {
                    const auto found = std::find_if(
                        groundItems.begin(), groundItems.end(),
                        [&](const GroundItem &item)
                        {
                            return item.id == data.groundItemID;
                        });
                    if (found == groundItems.end())
                    {
                        resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else
                    {
                        const int dx = std::abs(actor->GetPosition().GetX() -
                            found->position.GetX());
                        const int dy = std::abs(actor->GetPosition().GetY() -
                            found->position.GetY());
                        if (actor->IsAlive() && dx <= 1 && dy <= 1 &&
                            actor->GetInventory().CanAddItem(
                                found->itemType, found->amount) &&
                            actor->GetInventory().AddItem(
                                found->itemType, found->amount))
                        {
                            groundItems.erase(found);
                            resultCode = CommandResultCode::ACCEPTED;
                        }
                        else if (actor->IsAlive() && (dx > 1 || dy > 1))
                        {
                            pendingGroundItemPickups[data.actorEntityID] =
                                data.groundItemID;
                            QueueMovementDestination(MovementDestinationRequest(
                                data.actorEntityID,
                                found->position.GetX(),
                                found->position.GetY()));
                            resultCode = CommandResultCode::ACCEPTED;
                        }
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, BankDepositCommand> ||
                    std::is_same_v<CommandType, BankWithdrawCommand> ||
                    std::is_same_v<CommandType, BankDepositInventoryCommand>)
                {
                    const auto revisionBefore = actor->GetBank().GetRevision();
                    const ActiveBankSession *session =
                        GetBankSession(data.actorEntityID);
                    if (session == nullptr || session->sessionId != data.sessionId ||
                        !CanUseStation(data.actorEntityID, StationType::BANK) ||
                        actor->GetBank().GetRevision() != data.expectedRevision)
                    {
                        resultCode = CommandResultCode::GAMEPLAY_REJECTED;
                    }
                    else if constexpr (
                        std::is_same_v<CommandType, BankDepositCommand>)
                    {
                        if (data.quantity <= 0 || data.inventorySlotIndex < 0 ||
                            data.inventorySlotIndex >= Inventory::SlotCount)
                            resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                        else if (actor->GetBank().TryDeposit(actor->GetInventory(),
                                     data.inventorySlotIndex, data.quantity))
                            resultCode = CommandResultCode::ACCEPTED;
                    }
                    else if constexpr (
                        std::is_same_v<CommandType, BankWithdrawCommand>)
                    {
                        if (data.quantity <= 0 || data.itemType == ItemType::NONE)
                            resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                        else if (actor->GetBank().TryWithdraw(actor->GetInventory(),
                                     data.itemType, data.quantity))
                            resultCode = CommandResultCode::ACCEPTED;
                    }
                    else if (actor->GetBank().TryDepositInventory(
                                 actor->GetInventory()))
                    {
                        resultCode = CommandResultCode::ACCEPTED;
                    }
                    if constexpr (!std::is_same_v<CommandType, BankWithdrawCommand>)
                    {
                        if (resultCode == CommandResultCode::ACCEPTED &&
                            actor->GetBank().GetRevision() != revisionBefore)
                            bankDepositorsThisTick.insert(data.actorEntityID);
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, BankCloseCommand>)
                {
                    const ActiveBankSession *session =
                        GetBankSession(data.actorEntityID);
                    if (session != nullptr && session->sessionId == data.sessionId)
                    {
                        CloseStationInteraction(data.actorEntityID);
                        resultCode = CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, SkipTutorialCommand>)
                {
                    if (actor->IsAlive())
                    {
                        actor->GetTutorialState().Skip();
                        resultCode = CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, SetCombatStyleCommand>)
                {
                    if (!IsValidCombatStyle(data.style))
                        resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                    else if (actor->IsAlive() &&
                             actor->TrySetCombatStyle(data.style))
                        resultCode = CommandResultCode::ACCEPTED;
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   UnequipItemCommand>)
                {
                    const int slotValue =
                        static_cast<int>(data.equipmentSlot);

                    if (slotValue < 0 ||
                        slotValue >= static_cast<int>(
                                         EquipmentSlotType::COUNT))
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (TryUnequipItem(
                                 data.actorEntityID,
                                 data.equipmentSlot))
                    {
                        resultCode =
                            CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   StartRecipeCommand>)
                {
                    const RecipeDefinition *recipe =
                        RecipeDatabase::TryGet(data.recipeType);

                    if (recipe == nullptr ||
                        recipe->GetCraftingPattern().type !=
                            CraftingPatternType::NONE)
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (TryStartRecipeAction(
                                 data.actorEntityID,
                                 data.recipeType))
                    {
                        resultCode =
                            CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   CraftRecipeCommand>)
                {
                    bool validGrid = true;
                    const std::vector<ItemType> &knownItems =
                        ItemDatabase::GetAllItemTypes();

                    for (ItemType itemType : data.grid)
                    {
                        if (itemType == ItemType::NONE)
                        {
                            continue;
                        }

                        if (std::find(
                                knownItems.begin(),
                                knownItems.end(),
                                itemType) == knownItems.end())
                        {
                            validGrid = false;
                            break;
                        }
                    }

                    if (!validGrid)
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (const RecipeDefinition *recipe =
                                 CraftingRecipeMatcher::FindMatch(data.grid);
                             recipe != nullptr &&
                             recipe->GetRequiredStationType() ==
                                 StationType::CRAFTING_TABLE)
                    {
                        Player *player = dynamic_cast<Player *>(
                            entityManager.GetEntityByID(data.actorEntityID));
                        if (player != nullptr && IsStationUsable(
                                data.actorEntityID, StationType::CRAFTING_TABLE))
                        {
                            player->GetRecipeBook().Discover(
                                recipe->GetRecipeType());
                            if (TryStartRecipeAction(data.actorEntityID,
                                    recipe->GetRecipeType()))
                                resultCode = CommandResultCode::ACCEPTED;
                        }
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   ReplaceCraftingSessionStateCommand>)
                {
                    if (TryReplaceCraftingSessionState(data))
                    {
                        resultCode = CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   ReplaceCraftingInteractionStateCommand>)
                {
                    if (TryReplaceCraftingInteractionState(data))
                        resultCode = CommandResultCode::ACCEPTED;
                }
                else if constexpr (
                    std::is_same_v<CommandType, InteractCommand>)
                {
                    const bool validDestination =
                        map.IsInBounds(
                            data.destination.GetX(),
                            data.destination.GetY());

                    ResourceNode *resource = nullptr;
                    CraftingStation *station = nullptr;

                    if (data.targetType ==
                        InteractionTargetType::RESOURCE)
                    {
                        resource = objectManager.GetResourceByID(
                            data.targetObjectID);
                    }
                    else if (data.targetType ==
                             InteractionTargetType::STATION)
                    {
                        station = objectManager.GetStationByID(
                            data.targetObjectID);
                    }

                    const bool targetMatchesDestination =
                        (resource != nullptr &&
                         resource->GetX() == data.destination.GetX() &&
                         resource->GetY() == data.destination.GetY()) ||
                        (station != nullptr &&
                         station->GetX() == data.destination.GetX() &&
                         station->GetY() == data.destination.GetY());

                    if (!validDestination ||
                        !targetMatchesDestination)
                    {
                        resultCode =
                            CommandResultCode::INVALID_COMMAND_DATA;
                    }
                    else if (actor->IsAlive() &&
                             (resource == nullptr ||
                              resource->IsActive()))
                    {
                        dialogueSystem.CancelActor(data.actorEntityID);
                        CancelActionsForEntity(
                            data.actorEntityID,
                            ActionCancelReason::PLAYER_MOVED);
                        CloseStationInteraction(
                            data.actorEntityID);
                        ClearPendingResourceInteraction(
                            data.actorEntityID);

                        if (resource != nullptr)
                        {
                            QueueResourceInteraction(
                                data.actorEntityID,
                                data.targetObjectID);
                        }
                        else
                        {
                            QueueStationInteraction(
                                data.actorEntityID,
                                data.targetObjectID);
                        }

                        QueueMovementDestination(
                            MovementDestinationRequest(
                                data.actorEntityID,
                                data.destination.GetX(),
                                data.destination.GetY()));

                        resultCode =
                            CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, NpcInteractionCommand>)
                {
                    NPC *npc = dynamic_cast<NPC *>(entityManager.GetEntityByID(data.targetNpcEntityID));
                    if (npc == nullptr || !IsValidNpcInteractionType(data.interactionType))
                        resultCode = CommandResultCode::INVALID_COMMAND_DATA;
                    else if (actor->IsAlive() && interactionSystem.RequestNpcInteraction(
                                 data.actorEntityID, data.targetNpcEntityID,
                                 data.interactionType, entityManager))
                    {
                        const Position &actorPosition = actor->GetPosition();
                        const Position &targetPosition = npc->GetPosition();
                        if (std::abs(actorPosition.GetX() - targetPosition.GetX()) > 1 ||
                            std::abs(actorPosition.GetY() - targetPosition.GetY()) > 1)
                        {
                            auto approach = FindMeleeApproachTile(actorPosition.GetX(), actorPosition.GetY(),
                                targetPosition.GetX(), targetPosition.GetY());
                            if (!approach.has_value() || !movementSystem.QueueDestination(data.actorEntityID,
                                    Position{approach->first, approach->second}, entityManager, map))
                            {
                                interactionSystem.ClearInteraction(data.actorEntityID);
                                resultCode = CommandResultCode::GAMEPLAY_REJECTED;
                                return;
                            }
                        }
                        dialogueSystem.CancelActor(data.actorEntityID);
                        shopSystem.CancelActor(data.actorEntityID);
                        CloseStationInteraction(data.actorEntityID);
                        CancelActionsForEntity(data.actorEntityID, ActionCancelReason::PLAYER_MOVED);
                        if (std::abs(actorPosition.GetX() - targetPosition.GetX()) <= 1 &&
                            std::abs(actorPosition.GetY() - targetPosition.GetY()) <= 1)
                            movementSystem.CancelMovement(data.actorEntityID);
                        resultCode = CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, DialogueContinueCommand>)
                {
                    const ActiveDialogueSession *active =
                        dialogueSystem.GetSession(data.actorEntityID);
                    if (!actor->IsAlive())
                    {
                        dialogueSystem.CancelActor(data.actorEntityID);
                    }
                    else if (active != nullptr && data.sessionId != InvalidDialogueSessionId &&
                             active->sessionId == data.sessionId)
                    {
                        const ActiveDialogueSession session = *active;
                        NPC *npc = dynamic_cast<NPC *>(entityManager.GetEntityByID(session.npcEntityID));
                        const NpcDefinition *npcDefinition = npc == nullptr ? nullptr :
                            NpcDefinitionDatabase::TryGet(npc->GetNpcType());
                        const DialogueDefinition *dialogue =
                            DialogueDefinitionDatabase::TryGet(session.dialogueId);
                        const DialogueNodeDefinition *currentNode =
                            DialogueDefinitionDatabase::TryGetNode(session.dialogueId, session.currentNodeId);
                        const bool adjacent = npc != nullptr &&
                            std::abs(actor->GetPosition().GetX() - npc->GetPosition().GetX()) <= 1 &&
                            std::abs(actor->GetPosition().GetY() - npc->GetPosition().GetY()) <= 1;
                        if (npc == nullptr || npc->GetNpcType() != session.npcType ||
                            npcDefinition == nullptr || npcDefinition->kind != NpcKind::FRIENDLY ||
                            std::find(npcDefinition->interactions.begin(),
                                      npcDefinition->interactions.end(),
                                      NpcInteractionType::TALK) == npcDefinition->interactions.end() ||
                            npcDefinition->dialogueId != session.dialogueId || dialogue == nullptr ||
                            currentNode == nullptr || !IsValidDialogueNodeKind(currentNode->kind) || !adjacent)
                        {
                            dialogueSystem.CancelActor(data.actorEntityID);
                        }
                        else if (currentNode->kind == DialogueNodeKind::CONTINUE &&
                                 currentNode->nextNodeId.has_value())
                        {
                            const DialogueNodeDefinition *nextNode =
                                DialogueDefinitionDatabase::TryGetNode(
                                    session.dialogueId, *currentNode->nextNodeId);
                            if (nextNode == nullptr)
                                dialogueSystem.CancelActor(data.actorEntityID);
                            else if (session.lastAdvancedTick != currentTick + 1)
                            {
                                ActiveDialogueSession advanced = session;
                                advanced.currentNodeId = nextNode->id;
                                advanced.lastAdvancedTick = currentTick + 1;
                                if (PublishDialogueNode(advanced, *nextNode) &&
                                    dialogueSystem.CommitContinuation(
                                        data.actorEntityID, data.sessionId,
                                        nextNode->id, currentTick + 1))
                                {
                                    if (nextNode->kind == DialogueNodeKind::TERMINAL)
                                        dialogueSystem.Close(data.actorEntityID, data.sessionId);
                                    resultCode = CommandResultCode::ACCEPTED;
                                }
                            }
                        }
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, DialogueChooseCommand>)
                {
                    const ActiveDialogueSession *active =
                        dialogueSystem.GetSession(data.actorEntityID);
                    if (!actor->IsAlive())
                    {
                        dialogueSystem.CancelActor(data.actorEntityID);
                    }
                    else if (active != nullptr && data.sessionId != InvalidDialogueSessionId &&
                             active->sessionId == data.sessionId)
                    {
                        const ActiveDialogueSession session = *active;
                        NPC *npc = dynamic_cast<NPC *>(entityManager.GetEntityByID(session.npcEntityID));
                        const NpcDefinition *npcDefinition = npc == nullptr ? nullptr :
                            NpcDefinitionDatabase::TryGet(npc->GetNpcType());
                        const DialogueDefinition *dialogue =
                            DialogueDefinitionDatabase::TryGet(session.dialogueId);
                        const DialogueNodeDefinition *currentNode =
                            DialogueDefinitionDatabase::TryGetNode(session.dialogueId, session.currentNodeId);
                        const bool adjacent = npc != nullptr &&
                            std::abs(actor->GetPosition().GetX() - npc->GetPosition().GetX()) <= 1 &&
                            std::abs(actor->GetPosition().GetY() - npc->GetPosition().GetY()) <= 1;
                        if (npc == nullptr || npc->GetNpcType() != session.npcType ||
                            npcDefinition == nullptr || npcDefinition->kind != NpcKind::FRIENDLY ||
                            std::find(npcDefinition->interactions.begin(),
                                      npcDefinition->interactions.end(),
                                      NpcInteractionType::TALK) == npcDefinition->interactions.end() ||
                            npcDefinition->dialogueId != session.dialogueId || dialogue == nullptr ||
                            currentNode == nullptr || !IsValidDialogueNodeKind(currentNode->kind) || !adjacent)
                        {
                            dialogueSystem.CancelActor(data.actorEntityID);
                        }
                        else if (currentNode->kind == DialogueNodeKind::CHOICE &&
                                 session.lastAdvancedTick != currentTick + 1)
                        {
                            const DialogueChoiceDefinition *choice =
                                DialogueDefinitionDatabase::TryGetChoice(
                                    session.dialogueId, session.currentNodeId, data.choiceId);
                            const DialogueNodeDefinition *destination = choice == nullptr ? nullptr :
                                DialogueDefinitionDatabase::TryGetNode(
                                    session.dialogueId, choice->destinationNodeId);
                            if (choice != nullptr && destination != nullptr)
                            {
                                ActiveDialogueSession advanced = session;
                                advanced.currentNodeId = destination->id;
                                advanced.lastAdvancedTick = currentTick + 1;
                                DialogueNodeDefinition response = *destination;
                                Inventory stagedInventory = actor->GetInventory();
                                bool grantLoaners = false;
                                if (choice->id == DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS)
                                {
                                    using namespace EmergencyToolRecovery;
                                    const auto axe = InspectEmergencyTool(data.actorEntityID, ToolType::AXE);
                                    const auto pickaxe = InspectEmergencyTool(data.actorEntityID, ToolType::PICKAXE);
                                    response.text = "Recover or use your remaining gathering tool first.";
                                    if (session.npcType == NpcType::DEVELOPMENT_GUIDE &&
                                        session.dialogueId == DialogueId::DEVELOPMENT_GUIDE_INTRO &&
                                        IsMissing(axe) && IsMissing(pickaxe))
                                    {
                                        if (axe == Preflight::INVENTORY_FULL ||
                                            pickaxe == Preflight::INVENTORY_FULL)
                                            response.text = "Bank something first; you need a free backpack slot.";
                                        else
                                        {
                                            const auto *shop = ShopDefinitionDatabase::TryGet(
                                                ShopId::DEVELOPMENT_GUIDE_SUPPLIES);
                                            const auto *basicAxe = ShopDefinitionDatabase::TryGetEntry(
                                                ShopId::DEVELOPMENT_GUIDE_SUPPLIES, ItemType::BRONZE_AXE);
                                            const auto *basicPickaxe = ShopDefinitionDatabase::TryGetEntry(
                                                ShopId::DEVELOPMENT_GUIDE_SUPPLIES, ItemType::BRONZE_PICKAXE);
                                            response.text = "I cannot check the replacement prices right now.";
                                            if (shop != nullptr && basicAxe != nullptr && basicPickaxe != nullptr &&
                                                basicAxe->buyPrice && *basicAxe->buyPrice > 0 &&
                                                basicPickaxe->buyPrice && *basicPickaxe->buyPrice > 0)
                                            {
                                                int remaining = std::min(*basicAxe->buyPrice, *basicPickaxe->buyPrice);
                                                const auto *crafting = GetCraftingSession(data.actorEntityID);
                                                const auto *pile = GetPlayerRecoveryPile(data.actorEntityID);
                                                const auto owned = [&](ItemType item)
                                                {
                                                    std::int64_t count = StarterJourney::CountOwned(*actor, item, crafting);
                                                    if (pile != nullptr && pile->ownerPlayerEntityID == data.actorEntityID &&
                                                        pile->expiryTick > currentTick)
                                                        for (const auto &entry : pile->items)
                                                            if (entry.itemType == item && entry.quantity > 0)
                                                                count += entry.quantity;
                                                    return count;
                                                };
                                                remaining = RemainingCost(remaining, owned(shop->currencyItemType), 1);
                                                for (const auto &entry : shop->entries)
                                                    if (entry.sellPrice && !IsLoaner(entry.itemType) &&
                                                        entry.itemType != shop->currencyItemType)
                                                        remaining = RemainingCost(remaining, owned(entry.itemType), *entry.sellPrice);
                                                if (remaining == 0)
                                                    response.text = "Use your coins or sell spare supplies to buy a Bronze tool first.";
                                                else if (stagedInventory.AddItem(ItemType::LOANED_AXE, 1))
                                                {
                                                    grantLoaners = true;
                                                    if (stagedInventory.AddItem(ItemType::LOANED_PICKAXE, 1))
                                                        response.text = "Take these loaned tools. They are slower than Bronze and cannot be sold or dropped.";
                                                    else
                                                        response.text = "Take this loaned axe. Sell gathered Logs to fund a pickaxe. The axe cannot be sold or dropped.";
                                                }
                                                else
                                                    response.text = "Bank something first; you need a free backpack slot.";
                                            }
                                        }
                                    }
                                }
                                if (PublishDialogueNode(advanced, response) &&
                                    dialogueSystem.CommitChoice(
                                        data.actorEntityID, data.sessionId, data.choiceId,
                                        destination->id, currentTick + 1))
                                {
                                    static_assert(std::is_nothrow_copy_assignable_v<Inventory>);
                                    if (grantLoaners) actor->GetInventory() = stagedInventory;
                                    if (destination->kind == DialogueNodeKind::TERMINAL)
                                        dialogueSystem.Close(data.actorEntityID, data.sessionId);
                                    resultCode = CommandResultCode::ACCEPTED;
                                }
                            }
                        }
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType, DialogueCloseCommand>)
                {
                    if (actor->IsAlive() && dialogueSystem.Close(
                            data.actorEntityID, data.sessionId))
                        resultCode = CommandResultCode::ACCEPTED;
                }
                else if constexpr (
                    std::is_same_v<CommandType, ShopBuyCommand>)
                {
                    if (TryProcessShopTransaction(data.actorEntityID,
                            data.shopSessionId, data.itemType, data.quantity,
                            ShopTransactionType::BUY))
                        resultCode = CommandResultCode::ACCEPTED;
                }
                else if constexpr (
                    std::is_same_v<CommandType, ShopSellCommand>)
                {
                    if (TryProcessShopTransaction(data.actorEntityID,
                            data.shopSessionId, data.itemType, data.quantity,
                            ShopTransactionType::SELL))
                        resultCode = CommandResultCode::ACCEPTED;
                }
                else if constexpr (
                    std::is_same_v<CommandType, ShopCloseCommand>)
                {
                    if (actor->IsAlive() && shopSystem.Close(
                            data.actorEntityID, data.shopSessionId))
                        resultCode = CommandResultCode::ACCEPTED;
                }
                else if constexpr (std::is_same_v<CommandType,QuestAcceptCommand> || std::is_same_v<CommandType,QuestCompleteCommand>)
                {
                    Player *player = dynamic_cast<Player *>(actor);
                    const QuestDefinition *quest =
                        QuestDefinitionDatabase::TryGet(data.questId);
                    const QuestRecord *record = player == nullptr ? nullptr :
                        player->GetQuestJournal().TryGet(data.questId);
                    const ActiveDialogueSession *session =
                        dialogueSystem.GetSession(data.actorEntityID);
                    NPC *npc = dynamic_cast<NPC *>(
                        entityManager.GetEntityByID(data.npcEntityID));
                    const NpcDefinition *npcDefinition = npc == nullptr ? nullptr :
                        NpcDefinitionDatabase::TryGet(npc->GetNpcType());
                    const bool adjacent = player != nullptr && npc != nullptr &&
                        std::abs(player->GetPosition().GetX() - npc->GetPosition().GetX()) <= 1 &&
                        std::abs(player->GetPosition().GetY() - npc->GetPosition().GetY()) <= 1;
                    const bool primaryContext = quest != nullptr && npc != nullptr &&
                        npc->GetNpcType() == quest->giver.npcType &&
                        session != nullptr &&
                        session->dialogueId == quest->giver.dialogueId &&
                        session->currentNodeId == quest->giver.interactionNodeId;
                    const bool alternateContext = quest != nullptr && npc != nullptr &&
                        quest->alternateCompletion.npcType != NpcType::NONE &&
                        npc->GetNpcType() == quest->alternateCompletion.npcType &&
                        session != nullptr &&
                        session->dialogueId == quest->alternateCompletion.dialogueId &&
                        session->currentNodeId ==
                            quest->alternateCompletion.interactionNodeId;
                    const bool commandContext =
                        std::is_same_v<CommandType, QuestAcceptCommand>
                            ? primaryContext
                            : (primaryContext || alternateContext);
                    const bool validContext = player != nullptr && player->IsAlive() &&
                        quest != nullptr && record != nullptr && npc != nullptr &&
                        npcDefinition != nullptr && npcDefinition->kind == NpcKind::FRIENDLY &&
                        session != nullptr && session->actorEntityID == data.actorEntityID &&
                        session->sessionId == data.dialogueSessionId &&
                        session->npcEntityID == data.npcEntityID &&
                        session->npcType == npc->GetNpcType() &&
                        commandContext && adjacent;
                    if (validContext)
                    {
                        bool accepted = false;
                        if constexpr (std::is_same_v<CommandType, QuestAcceptCommand>)
                            accepted = QuestSystem::Accept(
                                player->GetQuestJournal(), data.questId);
                        else
                        {
                            const ItemType rewardItem = alternateContext
                                ? quest->alternateCompletion.rewardItem
                                : quest->rewardItem;
                            const int rewardAmount = alternateContext
                                ? quest->alternateCompletion.rewardAmount
                                : quest->rewardAmount;
                            accepted = QuestSystem::CompleteWithReward(
                                player->GetQuestJournal(), data.questId,
                                player->GetInventory(), rewardItem, rewardAmount);
                        }
                        if (accepted) resultCode = CommandResultCode::ACCEPTED;
                    }
                }
                else if constexpr (
                    std::is_same_v<CommandType,
                                   CloseStationCommand>)
                {
                    if (TrySettleCraftingSession(data.actorEntityID))
                    {
                        CancelActionsForEntity(
                            data.actorEntityID,
                            ActionCancelReason::INTERFACE_CLOSED);
                        CloseStationInteraction(data.actorEntityID);
                        resultCode = CommandResultCode::ACCEPTED;
                    }
                }

                pendingCommandProcessingResults.push_back(
                    CommandProcessingResult{
                        command.commandID,
                        data.actorEntityID,
                        resultCode});
            },
            command.data);
    }
}

Map &World::GetMap()
{
    return map;
}

bool World::IsValidMonsterAggressionTarget(
    const Monster &monster,
    int targetEntityID)
{
    return MonsterAISystem().IsValidTarget(
        monster,
        entityManager,
        targetEntityID);
}

void World::ProcessAggressiveMonsters()
{
    const MonsterAISystem monsterAISystem;

    for (const std::unique_ptr<Entity> &entity :
         entityManager.GetEntities())
    {
        Monster *monster =
            dynamic_cast<Monster *>(entity.get());

        if (monster == nullptr)
        {
            continue;
        }

        const bool respawnSuppressed =
            HasScheduledMonsterRespawn(monster->GetID()) ||
            respawnedMonsterEntityIDsThisTick.contains(monster->GetID());

        const MonsterAIIntent combatIntent = monsterAISystem.Evaluate(
            *monster, entityManager, respawnSuppressed);
        ExecuteMonsterAIIntent(combatIntent);
        if (combatIntent.type == MonsterAIIntentType::NONE)
            TryProcessIdleWander(*monster);
    }
}

void World::TryProcessIdleWander(Monster &monster)
{
    if (!monster.IsAlive() || monster.GetWanderRadius() <= 0 ||
        monster.GetAggressionTargetEntityID() != Monster::InvalidAggressionTargetEntityID ||
        actionManager.HasActionForEntity(monster.GetID()) ||
        HasPendingMeleeEngagement(monster.GetID()) ||
        movementSystem.HasMovement(monster.GetID()) ||
        HasScheduledMonsterRespawn(monster.GetID()) ||
        respawnedMonsterEntityIDsThisTick.contains(monster.GetID()) ||
        Distance::Calculate(monster.GetPosition().GetX(), monster.GetPosition().GetY(),
                            monster.GetOriginalSpawnX(), monster.GetOriginalSpawnY()) >
            monster.GetWanderRadius())
        return;

    const std::optional<int> start =
        npcSpawnManager.BeginWanderAttempt(monster.GetID(), currentTick);
    if (!start.has_value())
        return;

    static constexpr int DirectionCount = 4;
    static constexpr int ChangeX[DirectionCount] = {1, 0, -1, 0};
    static constexpr int ChangeY[DirectionCount] = {0, 1, 0, -1};
    for (int offset = 0; offset < DirectionCount; ++offset)
    {
        const int candidate = (start.value() + offset) % DirectionCount;
        const Position destination(
            monster.GetPosition().GetX() + ChangeX[candidate],
            monster.GetPosition().GetY() + ChangeY[candidate]);
        if (!map.IsValidPosition(destination.GetX(), destination.GetY()) ||
            Distance::Calculate(destination.GetX(), destination.GetY(),
                                monster.GetOriginalSpawnX(), monster.GetOriginalSpawnY()) >
                monster.GetWanderRadius())
            continue;

        ExecuteMonsterAIIntent(MonsterAIIntent{
            MonsterAIIntentType::WANDER, monster.GetID(),
            Monster::InvalidAggressionTargetEntityID, destination});
        return;
    }
}

void World::ExecuteMonsterAIIntent(
    const MonsterAIIntent &intent)
{
    Monster *monster = dynamic_cast<Monster *>(
        entityManager.GetEntityByID(intent.monsterEntityID));
    if (monster == nullptr)
    {
        return;
    }

    switch (intent.type)
    {
    case MonsterAIIntentType::NONE:
        return;
    case MonsterAIIntentType::CLEAR_TARGET:
        monster->ClearAggressionTargetEntityID();
        CancelActionsForEntity(
            intent.monsterEntityID,
            intent.clearReason == MonsterAIClearReason::LEASH_VIOLATED
                ? ActionCancelReason::OUT_OF_RANGE
                : ActionCancelReason::TARGET_MISSING);
        meleeEngagementSystem.ClearEngagement(intent.monsterEntityID);
        ClearPendingMovementForEntity(intent.monsterEntityID);
        return;
    case MonsterAIIntentType::ATTACK_TARGET:
    {
        const int previousTargetID =
            monster->GetAggressionTargetEntityID();
        if (previousTargetID != Monster::InvalidAggressionTargetEntityID &&
            previousTargetID != intent.targetEntityID)
        {
            CancelActionsForEntity(
                intent.monsterEntityID,
                ActionCancelReason::TARGET_MISSING);
            meleeEngagementSystem.ClearEngagement(intent.monsterEntityID);
        }
        monster->SetAggressionTargetEntityID(intent.targetEntityID);
        ClearPendingMovementForEntity(intent.monsterEntityID);
        if (!actionManager.HasActionForEntity(intent.monsterEntityID) &&
            !HasPendingMeleeEngagement(intent.monsterEntityID))
        {
            TryStartMeleeEngagement(
                intent.monsterEntityID,
                intent.targetEntityID,
                monster->GetAttackDurationTicks());
        }
        return;
    }
    case MonsterAIIntentType::CHASE_TARGET:
    {
        const int previousTargetID =
            monster->GetAggressionTargetEntityID();
        const bool acquiredTarget = previousTargetID != intent.targetEntityID;
        if (previousTargetID != Monster::InvalidAggressionTargetEntityID &&
            acquiredTarget)
        {
            CancelActionsForEntity(
                intent.monsterEntityID,
                ActionCancelReason::TARGET_MISSING);
            meleeEngagementSystem.ClearEngagement(intent.monsterEntityID);
        }
        monster->SetAggressionTargetEntityID(intent.targetEntityID);
        if (acquiredTarget)
        {
            ClearPendingMovementForEntity(intent.monsterEntityID);
        }

        if (actionManager.HasActionForEntity(intent.monsterEntityID) ||
            HasPendingMeleeEngagement(intent.monsterEntityID) ||
            movementSystem.HasMovement(intent.monsterEntityID))
        {
            return;
        }

        const std::optional<std::pair<int, int>> destination =
            FindMeleeApproachTile(
                monster->GetPosition().GetX(),
                monster->GetPosition().GetY(),
                intent.destination.GetX(),
                intent.destination.GetY());
        if (destination.has_value())
        {
            QueueMovementDestination(MovementDestinationRequest(
                intent.monsterEntityID,
                destination->first,
                destination->second));
        }
        return;
    }
    case MonsterAIIntentType::RETURN_HOME:
        if (!actionManager.HasActionForEntity(intent.monsterEntityID) &&
            !HasPendingMeleeEngagement(intent.monsterEntityID) &&
            !movementSystem.HasMovement(intent.monsterEntityID))
        {
            QueueMovementDestination(MovementDestinationRequest(
                intent.monsterEntityID,
                intent.destination.GetX(),
                intent.destination.GetY()));
        }
        return;
    case MonsterAIIntentType::WANDER:
        if (monster->IsAlive() && monster->GetWanderRadius() > 0 &&
            monster->GetAggressionTargetEntityID() == Monster::InvalidAggressionTargetEntityID &&
            !actionManager.HasActionForEntity(intent.monsterEntityID) &&
            !HasPendingMeleeEngagement(intent.monsterEntityID) &&
            !movementSystem.HasMovement(intent.monsterEntityID))
        {
            movementSystem.QueueDestination(
                intent.monsterEntityID, intent.destination, entityManager, map);
        }
        return;
    }
}

void World::QueueMovementRequest(const MovementRequest &request)
{
    Entity *entity =
        entityManager.GetEntityByID(
            request.GetEntityID());

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player != nullptr &&
        !player->IsAlive())
    {
        return;
    }

    CancelActionsForEntity(
        request.GetEntityID(),
        ActionCancelReason::PLAYER_MOVED);

    meleeEngagementSystem.ClearEngagement(
        request.GetEntityID());
    interactionSystem.ClearInteraction(request.GetEntityID());
    dialogueSystem.CancelActor(request.GetEntityID());
    shopSystem.CancelActor(request.GetEntityID());

    movementRequests.push(request);
}
void World::QueueMovementDestination(
    const MovementDestinationRequest &request)
{
    Entity *entity =
        entityManager.GetEntityByID(
            request.GetEntityID());

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player != nullptr &&
        !player->IsAlive())
    {
        return;
    }

    CancelActionsForEntity(
        request.GetEntityID(),
        ActionCancelReason::PLAYER_MOVED);

    meleeEngagementSystem.ClearEngagement(
        request.GetEntityID());
    dialogueSystem.CancelActor(request.GetEntityID());
    shopSystem.CancelActor(request.GetEntityID());

    movementSystem.QueueDestination(
        request.GetEntityID(),
        Position(
            request.GetDestinationX(),
            request.GetDestinationY()),
        entityManager,
        map);
}

bool World::ClearMovementPath(int entityID)
{
    return movementSystem.CancelMovement(entityID);
}

bool World::HasActiveMovementPath(int entityID) const
{
    return movementSystem.HasMovement(entityID);
}

std::optional<Position> World::GetMovementDestination(int entityID) const
{
    return movementSystem.GetDestination(entityID);
}

void World::ProcessMovementSystem()
{
    const std::vector<MovementOutcome> outcomes =
        movementSystem.Process(entityManager, map);

    // Movement currently has no gameplay event of its own. Resource, station,
    // and melee phases below authoritatively observe the updated positions.
    (void)outcomes;
}
void World::ProcessInteractionSystem()
{
    std::unordered_set<int> actorsWithActiveMovement;
    for (const auto &entity : entityManager.GetEntities())
    {
        if (movementSystem.HasMovement(entity->GetID()))
        {
            actorsWithActiveMovement.insert(entity->GetID());
        }
    }

    const auto intents = interactionSystem.Evaluate(
        entityManager, objectManager, actorsWithActiveMovement);
    for (const InteractionIntent &intent : intents)
    {
        if (intent.type == InteractionIntentType::CLEAR_INTERACTION)
        {
            if (intent.targetType == InteractionTargetType::NPC)
                movementSystem.CancelMovement(intent.actorEntityID);
            continue;
        }

        if (intent.targetType == InteractionTargetType::STATION)
        {
            CraftingStation *station =
                objectManager.GetStationByID(intent.targetObjectID);
            if (station != nullptr)
            {
                const CraftingSessionSnapshot *existing =
                    craftingSessionSystem.Get(intent.actorEntityID);
                if (station->GetStationType() == StationType::CRAFTING_TABLE &&
                    existing != nullptr &&
                    existing->stationObjectID != station->GetID() &&
                    !TrySettleCraftingSession(intent.actorEntityID))
                {
                    continue;
                }
                activeStations[intent.actorEntityID] = intent.targetObjectID;
                openedStations[intent.actorEntityID] =
                    station->GetStationType();
                if (station->GetStationType() == StationType::CRAFTING_TABLE)
                {
                    craftingSessionSystem.Open(
                        intent.actorEntityID, station->GetID());
                }
                else if (station->GetStationType() == StationType::BANK)
                {
                    activeBankSessions[intent.actorEntityID] = ActiveBankSession{
                        nextBankSessionId++, intent.actorEntityID,
                        station->GetID()};
                }
            }
            continue;
        }

        if (intent.targetType == InteractionTargetType::NPC)
        {
            movementSystem.CancelMovement(intent.actorEntityID);
            if (intent.npcInteractionType == NpcInteractionType::TRADE)
            {
                TryOpenShop(intent);
                continue;
            }
            NPC *npc = dynamic_cast<NPC *>(entityManager.GetEntityByID(intent.targetObjectID));
            const NpcDefinition *definition = npc == nullptr ? nullptr : NpcDefinitionDatabase::TryGet(npc->GetNpcType());
            Player *actor = dynamic_cast<Player *>(entityManager.GetEntityByID(intent.actorEntityID));
            const DialogueDefinition *dialogue = definition == nullptr ? nullptr :
                DialogueDefinitionDatabase::TryGet(definition->dialogueId);
            const DialogueNodeDefinition *startNode = dialogue == nullptr ? nullptr :
                DialogueDefinitionDatabase::TryGetNode(dialogue->id, dialogue->startNodeId);
            if (actor != nullptr && actor->IsAlive() && npc != nullptr && definition != nullptr &&
                definition->kind == NpcKind::FRIENDLY &&
                intent.npcInteractionType == NpcInteractionType::TALK &&
                std::find(definition->interactions.begin(), definition->interactions.end(),
                          NpcInteractionType::TALK) != definition->interactions.end() &&
                dialogue != nullptr && startNode != nullptr)
            {
                shopSystem.CancelActor(intent.actorEntityID);
                dialogueSystem.CancelActor(intent.actorEntityID);
                const DialogueSessionId sessionId = dialogueSystem.Start(
                    intent.actorEntityID, npc->GetID(), npc->GetNpcType(),
                    dialogue->id, startNode->id, currentTick);
                const ActiveDialogueSession *session =
                    dialogueSystem.GetSession(intent.actorEntityID);
                if (sessionId != InvalidDialogueSessionId && session != nullptr)
                {
                    try
                    {
                        if (!PublishDialogueNode(*session, *startNode))
                            dialogueSystem.Close(intent.actorEntityID, sessionId);
                        else
                        {
                            QuestSystem::RecordTalkedTo(
                                actor->GetQuestJournal(), npc->GetNpcType());
                            if (startNode->kind == DialogueNodeKind::TERMINAL)
                                dialogueSystem.Close(intent.actorEntityID, sessionId);
                        }
                    }
                    catch (...)
                    {
                        dialogueSystem.Close(intent.actorEntityID, sessionId);
                        throw;
                    }
                }
            }
            continue;
        }

        ResourceNode *resource =
            objectManager.GetResourceByID(intent.targetObjectID);
        if (resource == nullptr || !resource->IsActive())
        {
            continue;
        }

        ActionValidationResult validation = ValidateGatheringAction(
            intent.actorEntityID, intent.targetObjectID, false);
        if (!validation.valid)
        {
            if (!validation.message.empty())
            {
                Logger::Game(validation.message);
            }
            CancelActionsForEntity(intent.actorEntityID, validation.reason);
            continue;
        }

        Player *player = dynamic_cast<Player *>(
            entityManager.GetEntityByID(intent.actorEntityID));
        const ResourceDefinition &resourceDefinition =
            ResourceDatabase::Get(resource->GetResourceType());
        const ItemDefinition &weaponDefinition = ItemDatabase::Get(
            player->GetEquipment().GetEquippedItem(
                EquipmentSlotType::WEAPON));
        if (!actionManager.HasActionForEntity(intent.actorEntityID))
        {
            StartAction(Action(
                ActionType::GATHERING,
                "Gathering " + resourceDefinition.GetName(),
                weaponDefinition.GetActionDurationTicks(),
                intent.actorEntityID,
                intent.targetObjectID,
                true));
        }
    }
}

bool World::TryOpenShop(const InteractionIntent &intent)
{
    Player *actor = dynamic_cast<Player *>(
        entityManager.GetEntityByID(intent.actorEntityID));
    NPC *npc = dynamic_cast<NPC *>(
        entityManager.GetEntityByID(intent.targetObjectID));
    const NpcDefinition *npcDefinition = npc == nullptr ? nullptr :
        NpcDefinitionDatabase::TryGet(npc->GetNpcType());
    const ShopDefinition *shop = npcDefinition == nullptr ? nullptr :
        ShopDefinitionDatabase::TryGet(npcDefinition->shopId);
    const bool adjacent = actor != nullptr && npc != nullptr &&
        std::abs(actor->GetPosition().GetX() - npc->GetPosition().GetX()) <= 1 &&
        std::abs(actor->GetPosition().GetY() - npc->GetPosition().GetY()) <= 1;
    if (actor == nullptr || !actor->IsAlive() || npc == nullptr ||
        npcDefinition == nullptr || npcDefinition->kind != NpcKind::FRIENDLY ||
        intent.npcInteractionType != NpcInteractionType::TRADE ||
        std::find(npcDefinition->interactions.begin(), npcDefinition->interactions.end(),
                  NpcInteractionType::TRADE) == npcDefinition->interactions.end() ||
        npcDefinition->shopId == ShopId::NONE || shop == nullptr || !adjacent)
        return false;

    ShopOpenedEvent event{intent.actorEntityID, npc->GetID(), npc->GetNpcType(),
        InvalidShopSessionId, shop->id, shop->name, shop->currencyItemType, {}};
    event.entries.reserve(shop->entries.size());
    for (const ShopEntryDefinition &entry : shop->entries)
        event.entries.push_back({entry.itemType, entry.buyPrice, entry.sellPrice});

    // Reserve before replacing interface state so event-buffer allocation
    // failure cannot leave an invisible newly opened session.
    if (pendingShopOpenedEvents.size() == pendingShopOpenedEvents.max_size())
        return false;
    pendingShopOpenedEvents.reserve(pendingShopOpenedEvents.size() + 1);

    shopSystem.CancelActor(intent.actorEntityID);
    dialogueSystem.CancelActor(intent.actorEntityID);
    CloseStationInteraction(intent.actorEntityID);
    const ShopSessionId sessionId = shopSystem.Start(intent.actorEntityID,
        npc->GetID(), npc->GetNpcType(), shop->id, currentTick);
    if (sessionId == InvalidShopSessionId)
        return false;
    event.sessionId = sessionId;
    pendingShopOpenedEvents.push_back(std::move(event));
    return true;
}

const ActiveShopSession *World::ValidateActiveShopSession(
    int actorEntityID, ShopSessionId sessionId, bool closeLifecycleFailure)
{
    if (sessionId == InvalidShopSessionId)
        return nullptr;
    const ActiveShopSession *session = shopSystem.GetSession(actorEntityID);
    if (session == nullptr || session->sessionId != sessionId)
        return nullptr;
    Player *actor = dynamic_cast<Player *>(entityManager.GetEntityByID(actorEntityID));
    NPC *npc = dynamic_cast<NPC *>(entityManager.GetEntityByID(session->npcEntityID));
    const NpcDefinition *definition = npc == nullptr ? nullptr :
        NpcDefinitionDatabase::TryGet(npc->GetNpcType());
    const bool adjacent = actor != nullptr && npc != nullptr &&
        std::abs(actor->GetPosition().GetX() - npc->GetPosition().GetX()) <= 1 &&
        std::abs(actor->GetPosition().GetY() - npc->GetPosition().GetY()) <= 1;
    const bool valid = actor != nullptr && actor->IsAlive() && npc != nullptr &&
        npc->GetID() == session->npcEntityID && npc->GetNpcType() == session->npcType &&
        definition != nullptr && definition->kind == NpcKind::FRIENDLY &&
        std::find(definition->interactions.begin(), definition->interactions.end(),
                  NpcInteractionType::TRADE) != definition->interactions.end() &&
        definition->shopId == session->shopId &&
        ShopDefinitionDatabase::TryGet(session->shopId) != nullptr && adjacent;
    if (!valid)
    {
        if (closeLifecycleFailure)
            shopSystem.CancelActor(actorEntityID);
        return nullptr;
    }
    return session;
}

bool World::TryProcessShopTransaction(int actorEntityID, ShopSessionId sessionId,
    ItemType itemType, int quantity, ShopTransactionType transactionType)
{
    const ActiveShopSession *active = ValidateActiveShopSession(
        actorEntityID, sessionId, true);
    if (active == nullptr || quantity <= 0 || itemType == ItemType::NONE ||
        EmergencyToolRecovery::IsLoaner(itemType))
        return false;
    const ActiveShopSession session = *active;
    const ShopDefinition *shop = ShopDefinitionDatabase::TryGet(session.shopId);
    const ShopEntryDefinition *entry =
        ShopDefinitionDatabase::TryGetEntry(session.shopId, itemType);
    if (shop == nullptr || entry == nullptr || itemType == shop->currencyItemType)
        return false;
    const std::optional<int> price = transactionType == ShopTransactionType::BUY
        ? entry->buyPrice : entry->sellPrice;
    if (!price.has_value() || *price <= 0)
        return false;
    const std::int64_t wideTotal = static_cast<std::int64_t>(*price) * quantity;
    if (wideTotal <= 0 || wideTotal > std::numeric_limits<int>::max())
        return false;
    const int totalPrice = static_cast<int>(wideTotal);
    Player *actor = dynamic_cast<Player *>(entityManager.GetEntityByID(actorEntityID));
    if (actor == nullptr)
        return false;
    if (transactionType == ShopTransactionType::SELL &&
        actor->GetInventory().GetItemAmount(itemType) >= quantity &&
        StarterJourney::ProtectsLastTool(*actor, itemType, quantity))
    {
        actor->GetTutorialState().RecordProtectedTool();
        return false;
    }
    const std::vector<ItemAmount> removals = transactionType == ShopTransactionType::BUY
        ? std::vector<ItemAmount>{{shop->currencyItemType, totalPrice}}
        : std::vector<ItemAmount>{{itemType, quantity}};
    const std::vector<ItemAmount> additions = transactionType == ShopTransactionType::BUY
        ? std::vector<ItemAmount>{{itemType, quantity}}
        : std::vector<ItemAmount>{{shop->currencyItemType, totalPrice}};
    ShopTransactionEvent event{actorEntityID, session.npcEntityID,
        session.sessionId, session.shopId, transactionType, itemType, quantity,
        shop->currencyItemType, *price, totalPrice};
    // Reserve before inventory commit. ShopTransactionEvent is value-only and
    // nothrow-movable, so insertion cannot allocate after the mutation.
    if (pendingShopTransactionEvents.size() ==
        pendingShopTransactionEvents.max_size())
        return false;
    pendingShopTransactionEvents.reserve(
        pendingShopTransactionEvents.size() + 1);
    if (!actor->GetInventory().TryApplyTransactionAtomically(removals, additions))
        return false;
    pendingShopTransactionEvents.push_back(std::move(event));
    return true;
}

bool World::PublishDialogueNode(const ActiveDialogueSession &session,
                                const DialogueNodeDefinition &node)
{
    if (node.text.empty() || !IsValidDialogueNodeKind(node.kind))
        return false;
    std::vector<DialogueEventChoice> eventChoices;
    if (node.kind == DialogueNodeKind::CHOICE)
    {
        eventChoices.reserve(node.choices.size());
        for (const DialogueChoiceDefinition &choice : node.choices)
        {
            if (!IsValidDialogueChoiceId(choice.id) || choice.text.empty())
                return false;
            if (choice.id == DialogueChoiceId::DEVELOPMENT_GUIDE_EMERGENCY_TOOLS &&
                (!EmergencyToolRecovery::IsMissing(InspectEmergencyTool(
                    session.actorEntityID, ToolType::AXE)) ||
                 !EmergencyToolRecovery::IsMissing(InspectEmergencyTool(
                    session.actorEntityID, ToolType::PICKAXE))))
                continue;
            eventChoices.push_back({choice.id, choice.text});
        }
    }
    std::vector<QuestDialogueAction> questActions;
    Player *questPlayer = dynamic_cast<Player *>(
        entityManager.GetEntityByID(session.actorEntityID));
    if (questPlayer != nullptr)
    {
        for (const QuestDefinition &quest : QuestDefinitionDatabase::GetAll())
        {
            const bool primaryContext =
                quest.giver.npcType == session.npcType &&
                quest.giver.dialogueId == session.dialogueId &&
                quest.giver.interactionNodeId == node.id;
            const bool alternateContext =
                quest.alternateCompletion.npcType == session.npcType &&
                quest.alternateCompletion.dialogueId == session.dialogueId &&
                quest.alternateCompletion.interactionNodeId == node.id;
            if (!primaryContext && !alternateContext)
                continue;
            const QuestRecord *record =
                questPlayer->GetQuestJournal().TryGet(quest.id);
            if (record == nullptr) continue;
            if (record->state == QuestState::AVAILABLE && primaryContext)
                questActions.push_back({QuestDialogueActionKind::ACCEPT, quest.id});
            else if (record->state == QuestState::READY_TO_COMPLETE)
                questActions.push_back({QuestDialogueActionKind::COMPLETE, quest.id});
        }
    }
    pendingNpcTalkEvents.push_back({session.actorEntityID, session.npcEntityID,
        session.npcType, session.sessionId, session.dialogueId, node.id,
        node.text, node.kind, node.kind == DialogueNodeKind::TERMINAL,
        std::move(eventChoices), node.offersTrade, std::move(questActions)});
    return true;
}

ActionValidationResult World::ValidateGatheringAction(
    int entityID,
    int resourceID,
    bool checkInventorySpace)
{
    Entity *entity =
        entityManager.GetEntityByID(entityID);

    if (entity == nullptr)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Player could not be found"};
    }

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Only players can gather resources"};
    }

    if (!player->IsAlive())
    {
        return {
            false,
            ActionCancelReason::ENTITY_DIED,
            "Player is not alive"};
    }

    ResourceNode *resource =
        objectManager.GetResourceByID(resourceID);

    if (resource == nullptr)
    {
        return {
            false,
            ActionCancelReason::TARGET_MISSING,
            "The resource no longer exists"};
    }

    if (!resource->IsActive())
    {
        return {
            false,
            ActionCancelReason::TARGET_DEPLETED,
            "The resource has been depleted"};
    }

    int distanceX =
        std::abs(
            player->GetPosition().GetX() -
            resource->GetX());

    int distanceY =
        std::abs(
            player->GetPosition().GetY() -
            resource->GetY());

    bool isAdjacent =
        distanceX <= 1 &&
        distanceY <= 1;

    if (!isAdjacent)
    {
        return {
            false,
            ActionCancelReason::OUT_OF_RANGE,
            "You are too far away from the resource"};
    }

    ItemType equippedWeapon =
        player->GetEquipment().GetEquippedItem(
            EquipmentSlotType::WEAPON);

    if (equippedWeapon == ItemType::NONE)
    {
        return {
            false,
            ActionCancelReason::INVALID_TOOL,
            "You need to equip the correct tool"};
    }

    const ResourceDefinition &resourceDefinition =
        ResourceDatabase::Get(
            resource->GetResourceType());

    const ItemDefinition &weaponDefinition =
        ItemDatabase::Get(equippedWeapon);

    if (weaponDefinition.GetToolType() !=
        resourceDefinition.GetRequiredToolType())
    {
        return {
            false,
            ActionCancelReason::INVALID_TOOL,
            "You need to equip the correct tool"};
    }

    RequirementSystem::RequirementResult weaponRequirements =
        RequirementSystem::RequirementEvaluator::EvaluateAll(
            *player,
            weaponDefinition.GetRequirements());

    if (!weaponRequirements.satisfied)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            weaponRequirements.message};
    }

    RequirementSystem::RequirementResult resourceRequirements =
        RequirementSystem::RequirementEvaluator::EvaluateAll(
            *player,
            resourceDefinition.GetRequirements());

    if (!resourceRequirements.satisfied)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            resourceRequirements.message};
    }

    if (checkInventorySpace)
    {
        bool canAddReward =
            player->GetInventory().CanAddItem(
                resourceDefinition.GetItemReward(),
                resourceDefinition.GetItemAmount());

        if (!canAddReward)
        {
            return {
                false,
                ActionCancelReason::INVENTORY_FULL,
                "Your inventory is full"};
        }
    }

    return {
        true,
        ActionCancelReason::NONE,
        ""};
}

ActionValidationResult World::ValidateRecipeAction(
    int entityID,
    RecipeType recipeType)
{
    ActionValidationResult validation =
        ValidateRecipeActionReadOnly(
            entityID,
            recipeType);

    if (!validation.valid &&
        validation.reason ==
            ActionCancelReason::OUT_OF_RANGE)
    {
        const RecipeDefinition *recipe =
            RecipeDatabase::TryGet(recipeType);

        if (recipe != nullptr)
        {
            CleanupInvalidActiveStationEntry(
                entityID,
                recipe->GetRequiredStationType());
        }
    }

    return validation;
}

ActionValidationResult World::ValidateRecipeActionReadOnly(
    int entityID,
    RecipeType recipeType) const
{
    const Entity *entity =
        entityManager.GetEntityByID(
            entityID);

    const Player *player =
        dynamic_cast<const Player *>(entity);

    if (player == nullptr)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Player could not be found"};
    }

    if (!player->IsAlive())
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Attacker is not alive"};
    }

    const RecipeDefinition *recipe =
        RecipeDatabase::TryGet(recipeType);

    if (recipe == nullptr)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "The selected recipe is invalid"};
    }

    if (!player->GetRecipeBook().IsKnown(recipeType))
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "You have not discovered this recipe"};
    }

    if (!IsStationUsable(
            entityID,
            recipe->GetRequiredStationType()))
    {
        return {
            false,
            ActionCancelReason::OUT_OF_RANGE,
            "You must be beside the correct crafting station"};
    }

    RequirementSystem::RequirementResult requirements =
        RequirementSystem::RequirementEvaluator::EvaluateAll(
            *player,
            recipe->GetRequirements());

    if (!requirements.satisfied)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            requirements.message};
    }

    Inventory simulatedInventory =
        player->GetInventory();

    for (const RecipeIngredient &ingredient :
         recipe->GetIngredients())
    {
        bool removed =
            simulatedInventory.RemoveItem(
                ingredient.itemType,
                ingredient.amount);

        if (!removed)
        {
            return {
                false,
                ActionCancelReason::REQUIREMENTS_FAILED,
                "The required materials could not be removed"};
        }
    }

    if (!simulatedInventory.CanAddItem(
            recipe->GetOutputItem(),
            recipe->GetOutputAmount()))
    {
        return {
            false,
            ActionCancelReason::INVENTORY_FULL,
            "Your inventory does not have enough space"};
    }

    return {
        true,
        ActionCancelReason::NONE,
        ""};
}

ActionValidationResult World::ValidateMeleeAttackAction(
    int attackerEntityID,
    int defenderEntityID)
{
    if (attackerEntityID == defenderEntityID)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "You cannot target yourself"};
    }

    Entity *attackerEntity =
        entityManager.GetEntityByID(
            attackerEntityID);

    Entity *defenderEntity =
        entityManager.GetEntityByID(
            defenderEntityID);

    Combatant *attacker =
        TryGetCombatant(
            attackerEntity);

    Combatant *defender =
        TryGetCombatant(
            defenderEntity);

    if (attacker == nullptr)
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Attacker could not be found"};
    }

    if (defender == nullptr)
    {
        return {
            false,
            ActionCancelReason::TARGET_MISSING,
            "Defender could not be found"};
    }

    if (!attacker->IsAlive())
    {
        return {
            false,
            ActionCancelReason::REQUIREMENTS_FAILED,
            "Attacker is not alive"};
    }

    if (!defender->IsAlive())
    {
        return {
            false,
            ActionCancelReason::ENTITY_DIED,
            "Defender is not alive"};
    }

    if (!AllowsIntroductoryCombat(attackerEntity, defenderEntity))
    {
        return {false, ActionCancelReason::REQUIREMENTS_FAILED,
                "That practice encounter is not available to you"};
    }

    int distanceX = std::abs(
        attackerEntity->GetPosition().GetX() -
        defenderEntity->GetPosition().GetX());

    int distanceY = std::abs(
        attackerEntity->GetPosition().GetY() -
        defenderEntity->GetPosition().GetY());

    bool isAdjacent =
        distanceX <= 1 &&
        distanceY <= 1;

    if (!isAdjacent)
    {
        return {
            false,
            ActionCancelReason::OUT_OF_RANGE,
            "You are too far away from the defender"};
    }

    return {
        true,
        ActionCancelReason::NONE,
        ""};
}

MeleeCompletionContext World::BuildMeleeCompletionContext(
    int attackerEntityID,
    int defenderEntityID) const
{
    MeleeCompletionContext context;
    context.attackerEntityID = attackerEntityID;
    context.defenderEntityID = defenderEntityID;

    const Entity *attackerEntity =
        entityManager.GetEntityByID(attackerEntityID);
    if (attackerEntity == nullptr)
    {
        context.status =
            MeleeCompletionContextStatus::MISSING_ATTACKER;
        return context;
    }

    const Entity *defenderEntity =
        entityManager.GetEntityByID(defenderEntityID);
    if (defenderEntity == nullptr)
    {
        context.status =
            MeleeCompletionContextStatus::MISSING_DEFENDER;
        return context;
    }

    const Combatant *attacker =
        dynamic_cast<const Combatant *>(attackerEntity);
    if (attacker == nullptr)
    {
        context.status =
            MeleeCompletionContextStatus::INVALID_ATTACKER;
        return context;
    }

    const Combatant *defender =
        dynamic_cast<const Combatant *>(defenderEntity);
    if (defender == nullptr)
    {
        context.status =
            MeleeCompletionContextStatus::INVALID_DEFENDER;
        return context;
    }

    context.status =
        MeleeCompletionContextStatus::VALID;
    context.attackerRatings =
        attacker->GetCombatRatings();
    context.defenderRatings =
        defender->GetCombatRatings();
    return context;
}

void World::ProcessCompletedActions(
    const std::vector<Action> &completedActions)
{
    for (const Action &action : completedActions)
    {
        if (action.GetType() ==
            ActionType::MELEE_ATTACK)
        {
            const ActionValidationResult validation =
                ValidateMeleeAttackAction(
                    action.GetOwnerID(),
                    action.GetTargetID());

            MeleeCompletionContext context;
            if (validation.valid)
            {
                context = BuildMeleeCompletionContext(
                    action.GetOwnerID(),
                    action.GetTargetID());
            }

            MeleeCompletionOutcome meleeOutcome =
                combatService.EvaluateCompletedMeleeAction(
                    action,
                    validation,
                    context);

            if (meleeOutcome.type ==
                MeleeCompletionOutcomeType::IGNORE)
            {
                continue;
            }

            if (meleeOutcome.type ==
                MeleeCompletionOutcomeType::CLEAR_STALE)
            {
                continue;
            }

            if (meleeOutcome.type ==
                MeleeCompletionOutcomeType::CANCEL)
            {
                if (!meleeOutcome.message.empty())
                {
                    Logger::Game(
                        meleeOutcome.message);
                }

                continue;
            }

            Entity *defenderEntity =
                entityManager.GetEntityByID(
                    meleeOutcome.defenderEntityID);

            Combatant *defender =
                TryGetCombatant(
                    defenderEntity);

            if (defender == nullptr)
            {
                continue;
            }

            // Only the owner attacking their private target receives the
            // introductory rule; retaliation and shared fights stay standard.
            auto *practiceTarget = dynamic_cast<Monster *>(defenderEntity);
            Player *practiceOwner = nullptr;
            if (practiceTarget && practiceTarget->GetIntroductoryOwnerID())
            {
                auto *attackerEntity = entityManager.GetEntityByID(action.GetOwnerID());
                if (!AllowsIntroductoryCombat(attackerEntity, practiceTarget))
                    continue;
                practiceOwner = dynamic_cast<Player *>(attackerEntity);
                if (!practiceOwner) continue;
            }

            const bool defenderWasAliveBeforeAttack =
                defender->IsAlive();

            MeleeAttackResult resolvedAttack =
                combatService.EvaluateMeleeAttack(
                    meleeOutcome.attackerRatings,
                    meleeOutcome.defenderRatings,
                    practiceOwner ? MeleeDamageRule::INTRODUCTORY_MINIMUM_ONE :
                        MeleeDamageRule::STANDARD);

            if (practiceOwner)
            {
                // Prepare the value-only budget before touching HP. Monster's
                // HealthPool clamps damage to [0, current HP]. Publish the
                // candidate only after observing that exact committed change.
                auto &state = practiceOwner->GetIntroductoryEncounter();
                auto candidate = state;
                const int before = practiceTarget->GetCurrentHealth();
                const int damage = std::clamp(resolvedAttack.rolledDamage, 0, before);
                const int after = before - damage;
                const auto commit = candidate.RecordCommittedDamage(
                    practiceOwner->GetTutorialState().GetStep(),
                    practiceOwner->GetID(), practiceTarget->GetID(),
                    before, after, practiceTarget->GetMaximumHealth(), damage);
                if (commit == IntroductoryEncounterState::DamageCommit::REJECTED)
                    continue;

                resolvedAttack.actualDamageApplied =
                    combatService.ApplyMeleeDamage(resolvedAttack.rolledDamage, *defender);
                if (resolvedAttack.actualDamageApplied != damage ||
                    practiceTarget->GetCurrentHealth() != after)
                {
                    // Invariant failure: suppress XP/kill attribution. The
                    // invalid target is retired after this tick without
                    // refilling the last committed budget.
                    Logger::Game("[COMBAT] Practice damage did not match prepared budget");
                    continue;
                }
                state = candidate;
            }
            else
            {
                resolvedAttack.actualDamageApplied =
                    combatService.ApplyMeleeDamage(resolvedAttack.rolledDamage, *defender);
            }

            RecordActionCompletedEvent(action);

            lastMeleeAttackResult =
                resolvedAttack;

            RecordMeleeCombatFeedback(
                action.GetOwnerID(),
                action.GetTargetID(),
                *lastMeleeAttackResult);
            AwardMeleeStyleExperience(
                action.GetOwnerID(),
                *lastMeleeAttackResult);

            if (!defender->IsAlive())
            {
                int killerEntityID =
                    EntityDiedEvent::InvalidKillerEntityID;

                if (defenderWasAliveBeforeAttack &&
                    lastMeleeAttackResult->didHit &&
                    lastMeleeAttackResult->actualDamageApplied > 0)
                {
                    killerEntityID =
                        action.GetOwnerID();
                }

                HandleCombatantDeath(
                    meleeOutcome.defenderEntityID,
                    killerEntityID);

                continue;
            }

            if (!action.IsRepeating())
            {
                continue;
            }

            ActionValidationResult repeatValidation =
                ValidateMeleeAttackAction(
                    action.GetOwnerID(),
                    action.GetTargetID());

            if (!repeatValidation.valid)
            {
                if (!repeatValidation.message.empty())
                {
                    Logger::Game(
                        repeatValidation.message);
                }

                continue;
            }

            RestartAction(action);

            continue;
        }

        if (action.GetType() ==
            ActionType::RECIPE)
        {
            RecipeActionCompletionOutcome recipeOutcome =
                recipeActionSystem.EvaluateCompletedAction(
                    action,
                    entityManager,
                    [this](
                        int actorEntityID,
                        RecipeType recipeType)
                    {
                        return ValidateRecipeActionReadOnly(
                            actorEntityID,
                            recipeType);
                    });

            if (recipeOutcome.type ==
                RecipeActionCompletionOutcomeType::IGNORE)
            {
                continue;
            }

            if (recipeOutcome.type ==
                RecipeActionCompletionOutcomeType::CLEAR_STALE)
            {
                continue;
            }

            if (recipeOutcome.type ==
                RecipeActionCompletionOutcomeType::CANCEL)
            {
                if (!recipeOutcome.message.empty())
                {
                    Logger::Game(
                        recipeOutcome.message);
                }

                if (recipeOutcome.cancelReason ==
                    ActionCancelReason::OUT_OF_RANGE)
                {
                    const RecipeDefinition &recipe =
                        RecipeDatabase::Get(
                            recipeOutcome.recipeType);

                    CleanupInvalidActiveStationEntry(
                        recipeOutcome.actorEntityID,
                        recipe.GetRequiredStationType());
                }

                continue;
            }

            Entity *entity =
                entityManager.GetEntityByID(
                    recipeOutcome.actorEntityID);

            Player *player =
                dynamic_cast<Player *>(entity);

            if (player == nullptr)
            {
                continue;
            }

            bool created =
                RecipeSystem::TryCreateRecipe(
                    *player,
                    recipeOutcome.recipeType);

            if (!created)
            {
                Logger::Game(
                    "The recipe could not be completed");

                continue;
            }

            RecordActionCompletedEvent(action);

            QuestSystem::RecordCrafted(
                player->GetQuestJournal(), recipeOutcome.outputItem,
                recipeOutcome.outputAmount);

            Logger::Game(
                "Created: " +
                recipeOutcome.recipeName);

            if (recipeOutcome.outputItem == ItemType::IRON_BAR)
            {
                player->GetRecipeBook().Discover(RecipeType::IRON_AXE);
                player->GetRecipeBook().Discover(RecipeType::IRON_PICKAXE);
            }
            else if (recipeOutcome.outputItem == ItemType::STEEL_BAR)
            {
                player->GetRecipeBook().Discover(RecipeType::STEEL_AXE);
                player->GetRecipeBook().Discover(RecipeType::STEEL_PICKAXE);
            }

            const RecipeDefinition *completedRecipe =
                RecipeDatabase::TryGet(
                    recipeOutcome.recipeType);

            if (completedRecipe == nullptr ||
                !completedRecipe->RepeatsWhileValid())
            {
                continue;
            }

            ActionValidationResult repeatValidation =
                ValidateRecipeAction(
                    recipeOutcome.actorEntityID,
                    recipeOutcome.recipeType);

            if (!repeatValidation.valid)
            {
                if (!repeatValidation.message.empty())
                {
                    Logger::Game(
                        repeatValidation.message);
                }

                continue;
            }

            RestartAction(action);

            continue;
        }

        GatheringCompletionOutcome gatheringOutcome =
            gatheringSystem.EvaluateCompletedAction(
                action,
                entityManager,
                objectManager,
                [this](
                    int actorEntityID,
                    int resourceID,
                    bool checkInventorySpace)
                {
                    return ValidateGatheringAction(
                        actorEntityID,
                        resourceID,
                        checkInventorySpace);
                },
                *gatheringRandomSource);

        if (gatheringOutcome.type ==
            GatheringCompletionOutcomeType::IGNORE)
        {
            continue;
        }

        if (gatheringOutcome.type ==
            GatheringCompletionOutcomeType::CLEAR_STALE)
        {
            continue;
        }

        if (gatheringOutcome.type ==
            GatheringCompletionOutcomeType::CANCEL)
        {
            if (!gatheringOutcome.message.empty())
            {
                Logger::Game(
                    gatheringOutcome.message);
            }

            ClearPendingResourceInteraction(
                action.GetOwnerID());

            CancelActionsForEntity(
                action.GetOwnerID(),
                gatheringOutcome.cancelReason);

            continue;
        }

        ResourceNode *resource =
            objectManager.GetResourceByID(
                action.GetTargetID());

        if (resource == nullptr)
        {
            continue;
        }

        if (!resource->IsActive())
        {
            continue;
        }

        Entity *entity =
            entityManager.GetEntityByID(
                action.GetOwnerID());

        Player *player =
            dynamic_cast<Player *>(entity);

        if (player == nullptr)
        {
            continue;
        }

        const ResourceDefinition &resourceDefinition =
            ResourceDatabase::Get(
                resource->GetResourceType());

        if (gatheringOutcome.type ==
            GatheringCompletionOutcomeType::SUCCESSFUL_ROLL)
        {
            bool itemAdded =
                player->GetInventory().AddItem(
                    gatheringOutcome.rewardItem,
                    gatheringOutcome.rewardAmount);

            if (!itemAdded)
            {
                Logger::Game(
                    "Player inventory is full");

                ClearPendingResourceInteraction(action.GetOwnerID());

                continue;
            }
            QuestSystem::RecordGathered(
                player->GetQuestJournal(), gatheringOutcome.rewardItem,
                gatheringOutcome.rewardAmount);

            switch (gatheringOutcome.rewardItem)
            {
            case ItemType::OAK_LOG:
                player->GetRecipeBook().Discover(RecipeType::OAK_PLANKS);
                break;
            case ItemType::WILLOW_LOG:
                player->GetRecipeBook().Discover(RecipeType::WILLOW_PLANKS);
                break;
            case ItemType::IRON_ORE:
                player->GetRecipeBook().Discover(RecipeType::IRON_BAR);
                break;
            case ItemType::COAL:
                player->GetRecipeBook().Discover(RecipeType::STEEL_BAR);
                break;
            default:
                break;
            }

            int previousLevel =
                player->GetSkills()
                    .GetSkill(gatheringOutcome.requiredSkill)
                    .GetLevel();

            player->GetSkills().AddXP(
                gatheringOutcome.requiredSkill,
                gatheringOutcome.xpReward);

            const Skill &gatheringSkill =
                player->GetSkills()
                    .GetSkill(gatheringOutcome.requiredSkill);

            const ItemDefinition &rewardDefinition =
                ItemDatabase::Get(
                    gatheringOutcome.rewardItem);

            Logger::Game(
                "Player " +
                std::to_string(
                    player->GetID()) +
                " gathered from " +
                resourceDefinition.GetName() +
                " | Received: " +
                std::to_string(
                    gatheringOutcome.rewardAmount) +
                " " +
                rewardDefinition.GetName() +
                " | XP: " +
                std::to_string(
                    gatheringSkill.GetXP()) +
                " (Level " +
                std::to_string(
                    gatheringSkill.GetLevel()) +
                ")");

            if (gatheringSkill.GetLevel() >
                previousLevel)
            {
                Logger::Game(
                    "Gathering skill level increased to " +
                    std::to_string(
                        gatheringSkill.GetLevel()));
            }

            resource->ConsumeUse();

            gatheringRewardEvents.push_back({player->GetID(), resource->GetID(), currentTick,
                resource->GetResourceType(), resource->GetX(), resource->GetY(),
                player->GetPosition().GetX(), player->GetPosition().GetY(),
                gatheringOutcome.rewardItem, gatheringOutcome.rewardAmount, gatheringOutcome.xpReward});

            Logger::Debug(
                resourceDefinition.GetName() +
                " uses remaining: " +
                std::to_string(
                    resource->GetRemainingUses()));
        }
        else
        {
            Logger::Game(
                "You attempt to gather from the " +
                resourceDefinition.GetName() +
                " but receive nothing");
        }

        RecordActionCompletedEvent(action);

        // Only stop after a successful gather depleted the resource.
        if (!resource->IsActive())
        {
            ClearPendingResourceInteraction(action.GetOwnerID());

            Logger::Game(
                resourceDefinition.GetName() +
                " has been depleted");

            continue;
        }

        ActionValidationResult repeatValidation =
            ValidateGatheringAction(
                action.GetOwnerID(),
                action.GetTargetID(),
                true);

        if (!repeatValidation.valid)
        {
            if (!repeatValidation.message.empty())
            {
                Logger::Game(
                    repeatValidation.message);
            }

            continue;
        }

        RestartAction(action);
    }
}
void World::ProcessMovementRequests()
{
    while (!movementRequests.empty())
    {
        MovementRequest request = movementRequests.front();
        movementRequests.pop();

        Entity *entity =
            entityManager.GetEntityByID(request.GetEntityID());

        if (entity == nullptr)
        {
            std::cout
                << "Entity not found: "
                << request.GetEntityID()
                << std::endl;

            continue;
        }
        Movement::Move(
            *entity,
            map,
            request.GetX(),
            request.GetY());
    }
}

bool World::TryConsumeFood(
    int playerEntityID,
    int inventorySlotIndex)
{
    Entity *entity =
        entityManager.GetEntityByID(
            playerEntityID);

    if (entity == nullptr)
    {
        return false;
    }

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return false;
    }

    if (!player->IsAlive())
    {
        return false;
    }

    if (inventorySlotIndex < 0 ||
        inventorySlotIndex >= Inventory::SlotCount)
    {
        return false;
    }

    Inventory &inventory =
        player->GetInventory();

    const InventorySlot &slot =
        inventory.GetSlots()[inventorySlotIndex];

    if (slot.IsEmpty())
    {
        return false;
    }

    const ItemType itemType =
        slot.GetItemType();

    const ItemDefinition &itemDefinition =
        ItemDatabase::Get(itemType);

    if (itemDefinition.GetItemType() != itemType)
    {
        return false;
    }

    const FoodDefinition *foodDefinition =
        itemDefinition.GetFoodDefinition();

    if (foodDefinition == nullptr)
    {
        return false;
    }

    const int healAmount =
        foodDefinition->healAmount;

    if (healAmount <= 0)
    {
        return false;
    }

    if (player->GetCurrentHealth() >=
        player->GetMaximumHealth())
    {
        return false;
    }

    Inventory simulatedInventory =
        inventory;

    if (!simulatedInventory.RemoveItemFromSlot(
            inventorySlotIndex,
            1))
    {
        return false;
    }

    player->GetInventory() =
        simulatedInventory;

    return player->TryHeal(
        healAmount);
}

bool World::TryEquipInventoryItem(
    int entityID,
    int slotIndex)
{
    Entity *entity =
        entityManager.GetEntityByID(
            entityID);

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return false;
    }

    if (slotIndex < 0 ||
        slotIndex >= Inventory::SlotCount)
    {
        return false;
    }

    Inventory &inventory =
        player->GetInventory();

    const InventorySlot &inventorySlot =
        inventory.GetSlots()[slotIndex];

    if (inventorySlot.IsEmpty())
    {
        return false;
    }

    ItemType newItem =
        inventorySlot.GetItemType();

    const ItemDefinition &newDefinition =
        ItemDatabase::Get(newItem);

    if (!newDefinition.IsEquippable())
    {
        return false;
    }
    RequirementSystem::RequirementResult equipmentRequirements =
        RequirementSystem::RequirementEvaluator::EvaluateAll(
            *player,
            newDefinition.GetRequirements());

    if (!equipmentRequirements.satisfied)
    {
        Logger::Game(
            equipmentRequirements.message);

        return false;
    }

    EquipmentSlotType equipmentSlot =
        newDefinition.GetEquipmentSlot();

    Equipment &equipment =
        player->GetEquipment();

    ItemType previousItem =
        equipment.GetEquippedItem(
            equipmentSlot);

    if (previousItem == newItem)
    {
        Logger::Game(
            newDefinition.GetName() +
            " is already equipped");

        return false;
    }

    // Removing the new item first guarantees that
    // there is space for the old equipped item.
    bool removedNewItem =
        inventory.RemoveItem(
            newItem,
            1);

    if (!removedNewItem)
    {
        return false;
    }

    if (previousItem != ItemType::NONE)
    {
        equipment.Unequip(
            equipmentSlot);
    }

    bool equippedNewItem =
        equipment.Equip(
            equipmentSlot,
            newItem);

    if (!equippedNewItem)
    {
        if (previousItem != ItemType::NONE)
        {
            equipment.Equip(
                equipmentSlot,
                previousItem);
        }

        inventory.AddItem(
            newItem,
            1);

        return false;
    }

    if (previousItem != ItemType::NONE)
    {
        bool returnedPreviousItem =
            inventory.AddItem(
                previousItem,
                1);

        if (!returnedPreviousItem)
        {
            // Roll everything back so no item is lost.
            equipment.Unequip(
                equipmentSlot);

            equipment.Equip(
                equipmentSlot,
                previousItem);

            inventory.AddItem(
                newItem,
                1);

            Logger::Error(
                "Equipment swap failed");

            return false;
        }

        const ItemDefinition &previousDefinition =
            ItemDatabase::Get(
                previousItem);

        Logger::Game(
            newDefinition.GetName() +
            " equipped | " +
            previousDefinition.GetName() +
            " returned to inventory");

        if (equipmentSlot ==
            EquipmentSlotType::WEAPON)
        {
            CancelGatheringForToolChange(
                entityID);
        }

        player->RefreshDerivedState();

        return true;
    }

    Logger::Game(
        newDefinition.GetName() +
        " equipped");

    if (equipmentSlot ==
        EquipmentSlotType::WEAPON)
    {
        CancelGatheringForToolChange(
            entityID);
    }

    player->RefreshDerivedState();

    return true;
}

bool World::TryUnequipItem(
    int entityID,
    EquipmentSlotType equipmentSlot)
{
    Entity *entity =
        entityManager.GetEntityByID(
            entityID);

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return false;
    }

    if (!IsValidEquipmentSlot(equipmentSlot))
    {
        return false;
    }

    Inventory simulatedInventory =
        player->GetInventory();

    Equipment simulatedEquipment =
        player->GetEquipment();

    ItemType removedItem =
        simulatedEquipment.Unequip(
            equipmentSlot);

    if (removedItem == ItemType::NONE)
    {
        return false;
    }

    const ItemDefinition &removedDefinition =
        ItemDatabase::Get(removedItem);

    if (removedDefinition.GetItemType() != removedItem)
    {
        return false;
    }

    if (!simulatedInventory.CanAddItem(
            removedItem,
            1))
    {
        return false;
    }

    if (!simulatedInventory.AddItem(
            removedItem,
            1))
    {
        return false;
    }

    player->GetInventory() = simulatedInventory;
    player->GetEquipment() = simulatedEquipment;
    player->RefreshDerivedState();

    if (removedDefinition.GetToolType() != ToolType::NONE)
    {
        CancelGatheringForToolChange(
            entityID);
    }

    Logger::Game(
        removedDefinition.GetName() +
        " unequipped");

    return true;
}

bool World::TryApplyStatusEffect(
    int playerEntityID,
    const StatusEffectDefinition &definition)
{
    Entity *entity =
        entityManager.GetEntityByID(
            playerEntityID);

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return false;
    }

    if (!IsValidStatusEffectDefinition(
            definition))
    {
        return false;
    }

    if (!player->GetStatusEffectManager().Apply(
            definition,
            currentTick))
    {
        return false;
    }

    player->RefreshDerivedState();

    return true;
}

bool World::TryRemoveStatusEffect(
    int playerEntityID,
    StatusEffectType type)
{
    Entity *entity =
        entityManager.GetEntityByID(
            playerEntityID);

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return false;
    }

    if (!IsKnownStatusEffectType(type))
    {
        return false;
    }

    if (!player->GetStatusEffectManager().Remove(
            type))
    {
        return false;
    }

    player->RefreshDerivedState();

    return true;
}

void World::TryStartMonsterRetaliation(
    int monsterEntityID,
    int playerEntityID)
{
    Entity *monsterEntity =
        entityManager.GetEntityByID(
            monsterEntityID);

    Entity *playerEntity =
        entityManager.GetEntityByID(
            playerEntityID);

    Monster *monster =
        dynamic_cast<Monster *>(monsterEntity);

    Player *player =
        dynamic_cast<Player *>(playerEntity);

    if (monster == nullptr ||
        player == nullptr)
    {
        return;
    }

    if (!monster->IsAlive() ||
        !player->IsAlive())
    {
        return;
    }

    if (!AllowsIntroductoryCombat(monster, player))
        return;

    ClearPendingMovementForEntity(monsterEntityID);

    if (monster->HasAggressionDefinition())
    {
        const int currentTargetID =
            monster->GetAggressionTargetEntityID();

        if (currentTargetID !=
                Monster::InvalidAggressionTargetEntityID &&
            IsValidMonsterAggressionTarget(
                *monster,
                currentTargetID))
        {
            return;
        }

        monster->SetAggressionTargetEntityID(
            playerEntityID);
    }

    int distanceX = std::abs(
        monster->GetPosition().GetX() -
        player->GetPosition().GetX());

    int distanceY = std::abs(
        monster->GetPosition().GetY() -
        player->GetPosition().GetY());

    bool isAdjacent =
        distanceX <= 1 &&
        distanceY <= 1;

    if (!isAdjacent)
    {
        return;
    }

    if (actionManager.HasActionForEntity(
            monsterEntityID))
    {
        return;
    }

    TryStartMeleeEngagement(
        monsterEntityID,
        playerEntityID,
        monster->GetAttackDurationTicks());
}

void World::CancelMeleeActionsTargetingEntity(
    int targetEntityID,
    ActionCancelReason reason)
{
    std::vector<CancelledActionSnapshot> cancelledActions =
        actionManager.CancelMeleeActionsTargetingEntity(
            targetEntityID,
            reason);

    for (const CancelledActionSnapshot &cancelledAction :
         cancelledActions)
    {
        RecordActionCancelledEvent(
            cancelledAction);
    }
}

void World::PublishActionLifecycleEvents()
{
    publishedActionLifecycleEvents =
        std::move(pendingActionLifecycleEvents);
    pendingActionLifecycleEvents.clear();
}

void World::RecordActionStartedEvent(
    const ActionStartedSnapshot &snapshot)
{
    pendingActionLifecycleEvents.push_back(
        ActionLifecycleEvent{
            ActionStartedEvent{
                snapshot.ownerEntityID,
                snapshot.targetID,
                snapshot.actionType,
                snapshot.startTick,
                snapshot.completionTick}});
}

void World::RecordActionCompletedEvent(
    const Action &action)
{
    pendingActionLifecycleEvents.push_back(
        ActionLifecycleEvent{
            ActionCompletedEvent{
                action.GetOwnerID(),
                action.GetTargetID(),
                action.GetType(),
                action.GetCompletionTick()}});
}

void World::RecordActionCancelledEvent(
    const CancelledActionSnapshot &snapshot)
{
    pendingActionLifecycleEvents.push_back(
        ActionLifecycleEvent{
            ActionCancelledEvent{
                snapshot.ownerEntityID,
                snapshot.targetID,
                snapshot.actionType,
                snapshot.reason,
                currentTick}});
}

void World::StartAction(
    const Action &action)
{
    ActionStartTransition transition =
        actionManager.StartAction(
            action,
            currentTick);

    if (transition.cancelledAction.has_value())
    {
        RecordActionCancelledEvent(
            transition.cancelledAction.value());
    }

    if (transition.startedAction.has_value())
    {
        RecordActionStartedEvent(
            transition.startedAction.value());
    }
}

void World::RestartAction(
    const Action &action)
{
    ActionStartTransition transition =
        actionManager.RestartAction(
            action,
            currentTick);

    if (transition.cancelledAction.has_value())
    {
        RecordActionCancelledEvent(
            transition.cancelledAction.value());
    }

    if (transition.startedAction.has_value())
    {
        RecordActionStartedEvent(
            transition.startedAction.value());
    }
}

void World::ClearPendingMeleeInteractionsInvolvingEntity(
    int entityID)
{
    meleeEngagementSystem.ClearEngagementsInvolving(entityID);
}

void World::ClearPendingMovementForEntity(
    int entityID)
{
    std::queue<MovementRequest> remainingMovementRequests;

    while (!movementRequests.empty())
    {
        MovementRequest request = movementRequests.front();
        movementRequests.pop();

        if (request.GetEntityID() != entityID)
        {
            remainingMovementRequests.push(request);
        }
    }

    movementRequests = std::move(
        remainingMovementRequests);

    movementSystem.CancelMovement(entityID);
}

void World::HandleCombatantDeath(
    int deadEntityID,
    int killerEntityID)
{
    dialogueSystem.CancelActor(deadEntityID);
    shopSystem.CancelActor(deadEntityID);
    Entity *entity =
        entityManager.GetEntityByID(
            deadEntityID);

    Combatant *combatant =
        TryGetCombatant(entity);

    if (combatant == nullptr ||
        combatant->IsAlive())
    {
        return;
    }

    // A private target is not a valid kill unless its owner's bound
    // lifetime budget reached zero. The sanitized event drives both the
    // existing loot pipeline and the tutorial checkpoint.
    if (const auto *practice = dynamic_cast<const Monster *>(entity);
        practice && practice->GetIntroductoryOwnerID())
    {
        const auto *killer = dynamic_cast<const Player *>(
            entityManager.GetEntityByID(killerEntityID));
        if (!killer || practice->GetIntroductoryOwnerID() != killerEntityID ||
            !killer->GetIntroductoryEncounter().HasCommittedDefeat(
                killer->GetTutorialState().GetStep(), killerEntityID, deadEntityID,
                practice->GetCurrentHealth(), practice->GetMaximumHealth()))
            killerEntityID = EntityDiedEvent::InvalidKillerEntityID;
    }

    const bool firstProcessedDeath =
        processedDeathEntityIDs.insert(
                                   deadEntityID)
            .second;

    if (firstProcessedDeath)
    {
        RecordEntityDiedEvent(
            deadEntityID,
            killerEntityID);
        Player *killer = dynamic_cast<Player *>(
            entityManager.GetEntityByID(killerEntityID));
        const auto *defeatedMonster = dynamic_cast<const Monster *>(entity);
        if (killer != nullptr && defeatedMonster != nullptr &&
            !defeatedMonster->GetIntroductoryOwnerID())
            QuestSystem::RecordDefeated(
                killer->GetQuestJournal(), defeatedMonster->GetNpcType());
    }

    CancelActionsForEntity(
        deadEntityID,
        ActionCancelReason::ENTITY_DIED);

    CancelMeleeActionsTargetingEntity(
        deadEntityID,
        ActionCancelReason::ENTITY_DIED);

    ClearPendingMeleeInteractionsInvolvingEntity(
        deadEntityID);

    for (auto presentation = meleeAttackPresentations.begin();
         presentation != meleeAttackPresentations.end();)
    {
        if (presentation->second.attackerEntityID == deadEntityID ||
            presentation->second.defenderEntityID == deadEntityID)
            presentation = meleeAttackPresentations.erase(presentation);
        else
            ++presentation;
    }

    Monster *monster =
        dynamic_cast<Monster *>(entity);

    if (monster != nullptr)
    {
        monster->ClearAggressionTargetEntityID();
    }

    ClearPendingMovementForEntity(
        deadEntityID);

    Player *player =
        dynamic_cast<Player *>(entity);

    if (player == nullptr)
    {
        return;
    }

    if (firstProcessedDeath)
    {
        const auto existingPile = playerRecoveryPiles.find(deadEntityID);
        const DeathInventoryPlan plan = PlanDeathInventory(*player,
            existingPile == playerRecoveryPiles.end() ? nullptr : &existingPile->second);
        if (!plan.recoveryItems.empty() &&
            player->GetInventory().TryReplaceSlotsAtomically(plan.retainedSlots))
        {
            PlayerRecoveryPile &pile = playerRecoveryPiles[deadEntityID];
            pile.ownerPlayerEntityID = deadEntityID;
            pile.position.SetPosition(
                player->GetPosition().GetX(),
                player->GetPosition().GetY());
            pile.items.insert(
                pile.items.end(), plan.recoveryItems.begin(), plan.recoveryItems.end());
            pile.expiryTick = currentTick + PlayerRecoveryPileLifetimeTicks;
        }

        playerDeathRecoveries[deadEntityID] = PlayerDeathRecovery{
            deadEntityID,
            killerEntityID,
            player->GetPosition().GetX(),
            player->GetPosition().GetY(),
            currentTick + PlayerRespawnDelayTicks};
    }

    interactionSystem.ClearInteraction(deadEntityID);

    openedStations.erase(
        deadEntityID);

    activeStations.erase(
        deadEntityID);
}

void World::ProcessPlayerRespawns()
{
    for (auto recovery = playerDeathRecoveries.begin();
         recovery != playerDeathRecoveries.end();)
    {
        if (currentTick < recovery->second.respawnTick)
        {
            ++recovery;
            continue;
        }

        Player *player = dynamic_cast<Player *>(
            entityManager.GetEntityByID(recovery->first));

        if (player == nullptr)
        {
            recovery = playerDeathRecoveries.erase(recovery);
            continue;
        }

        if (!player->IsAlive())
        {
            const Position playerSpawn = GetStarterPlayerSpawn();
            player->GetPosition().SetPosition(
                playerSpawn.GetX(), playerSpawn.GetY());
            player->RestoreHealthToFull();
            processedDeathEntityIDs.erase(player->GetID());
            ClearCombatFeedbackInvolvingEntity(player->GetID());
            Logger::Game(
                "[COMBAT] Player " + std::to_string(player->GetID()) +
                " recovered at the village safe point");
        }

        recovery = playerDeathRecoveries.erase(recovery);
    }
}

void World::RecordEntityDiedEvent(
    int deadEntityID,
    int killerEntityID)
{
    entityDiedEvents.emplace_back(
        deadEntityID,
        killerEntityID,
        currentTick);

    if (killerEntityID ==
        EntityDiedEvent::InvalidKillerEntityID)
    {
        Logger::Game(
            "[COMBAT] Entity " +
            std::to_string(deadEntityID) +
            " died");

        return;
    }

    Logger::Game(
        "[COMBAT] Entity " +
        std::to_string(killerEntityID) +
        " killed entity " +
        std::to_string(deadEntityID));
}

void World::ProcessDeadCombatantCleanup()
{
    for (const auto &entity : entityManager.GetEntities())
    {
        Combatant *combatant =
            TryGetCombatant(entity.get());

        if (combatant == nullptr)
        {
            continue;
        }

        if (combatant->IsAlive())
        {
            processedDeathEntityIDs.erase(
                entity->GetID());

            continue;
        }

        HandleCombatantDeath(
            entity->GetID());
    }
}

bool World::TryBuildLootReceiptMessage(
    const std::vector<ItemReward> &rewards,
    std::string &message)
{
    message.clear();

    if (rewards.empty())
    {
        return true;
    }

    for (int index = 0; index < static_cast<int>(rewards.size()); ++index)
    {
        const ItemReward &reward = rewards[index];

        const ItemDefinition &definition =
            ItemDatabase::Get(reward.itemType);

        if (definition.GetItemType() != reward.itemType)
        {
            message.clear();
            return false;
        }

        if (!message.empty())
        {
            message += " and ";
        }

        message += std::to_string(reward.quantity) +
                   " " +
                   definition.GetName();
    }

    return true;
}

void World::ProcessEntityDeathRewards()
{
    for (const EntityDiedEvent &event : entityDiedEvents)
    {
        Entity *deadEntity =
            entityManager.GetEntityByID(
                event.deadEntityID);

        Monster *monster =
            dynamic_cast<Monster *>(deadEntity);

        if (monster == nullptr)
        {
            continue;
        }

        RewardTableType rewardTableType =
            monster->GetRewardTableType();

        if (rewardTableType == RewardTableType::NONE)
        {
            continue;
        }

        Entity *killerEntity =
            entityManager.GetEntityByID(
                event.killerEntityID);

        Player *killer =
            dynamic_cast<Player *>(killerEntity);

        if (killer == nullptr)
        {
            continue;
        }

        const RewardTable *rewardTable =
            RewardTableRegistry::TryGetRewardTable(
                rewardTableType);

        if (rewardTable == nullptr ||
            rewardTableRoller == nullptr)
        {
            continue;
        }

        std::vector<ItemReward> rolledRewards =
            rewardTableRoller->Roll(
                *rewardTable);

        if (rolledRewards.empty())
        {
            Logger::Game(
                "[LOOT] Player " +
                std::to_string(killer->GetID()) +
                " could not roll Monster " +
                std::to_string(monster->GetID()) +
                " rewards");
            continue;
        }

        std::vector<ItemAmount> itemAmounts;
        itemAmounts.reserve(rolledRewards.size());

        for (const ItemReward &reward : rolledRewards)
        {
            itemAmounts.push_back(
                ItemAmount{
                    reward.itemType,
                    reward.quantity});
        }

        bool granted =
            killer->GetInventory()
                .TryAddItemsAtomically(
                    itemAmounts);
        killer->GetTutorialState().RecordLessonLoot(granted);

        if (!granted)
        {
            Logger::Game(
                "[LOOT] Player " +
                std::to_string(killer->GetID()) +
                " could not receive Monster " +
                std::to_string(monster->GetID()) +
                " rewards");
            continue;
        }

        std::string rewardReceipt;

        if (!TryBuildLootReceiptMessage(
                rolledRewards,
                rewardReceipt))
        {
            Logger::Game(
                "[LOOT] Player " +
                std::to_string(killer->GetID()) +
                " received rewards from Monster " +
                std::to_string(monster->GetID()));
            continue;
        }

        Logger::Game(
            "[LOOT] Player " +
            std::to_string(killer->GetID()) +
            " received " +
            rewardReceipt);
    }
}

void World::TickPlayerStatusEffects()
{
    for (const std::unique_ptr<Entity> &entity :
         entityManager.GetEntities())
    {
        Player *player =
            dynamic_cast<Player *>(
                entity.get());

        if (player == nullptr)
        {
            continue;
        }

        bool expiredEffects =
            player->GetStatusEffectManager().Tick(
                currentTick);

        if (!expiredEffects)
        {
            continue;
        }

        player->RefreshDerivedState();
    }
}

void World::ScheduleMonsterRespawnsFromDeathEvents()
{
    for (const EntityDiedEvent &event : entityDiedEvents)
    {
        Entity *deadEntity =
            entityManager.GetEntityByID(
                event.deadEntityID);

        Monster *monster =
            dynamic_cast<Monster *>(deadEntity);

        if (monster == nullptr)
        {
            continue;
        }

        if (!monster->HasRespawnDefinition())
        {
            continue;
        }

        if (!monster->IsAlive())
        {
            if (HasScheduledMonsterRespawn(
                    monster->GetID()))
            {
                continue;
            }

            std::optional<MonsterRespawnDefinition>
                respawnDefinition =
                    monster->GetRespawnDefinition();

            if (!respawnDefinition.has_value() ||
                respawnDefinition->delayTicks <= 0)
            {
                continue;
            }

            int respawnTick = 0;

            if (!TryCalculateRespawnTick(
                    respawnDefinition->delayTicks,
                    respawnTick))
            {
                continue;
            }

            ScheduleMonsterRespawn(
                monster->GetID(),
                respawnTick);
        }
    }
}

void World::ProcessScheduledEvents()
{
    std::vector<ScheduledEvent> dueEvents =
        tickScheduler.PopDueEvents(currentTick);

    for (const ScheduledEvent &event : dueEvents)
    {
        std::visit(
            [this, eventID = event.eventID](const auto &data)
            {
                HandleScheduledEvent(data, eventID);
            },
            event.data);
    }
}

void World::HandleScheduledEvent(
    const MonsterRespawnScheduledEvent &event,
    std::uint64_t eventID)
{
    auto association = monsterRespawnEventIDs.find(
        event.monsterEntityID);
    if (association == monsterRespawnEventIDs.end() ||
        association->second != eventID)
    {
        return;
    }
    monsterRespawnEventIDs.erase(association);

    Entity *entity = entityManager.GetEntityByID(
        event.monsterEntityID);
    Monster *monster = dynamic_cast<Monster *>(entity);
    if (monster == nullptr)
    {
        return;
    }

    std::optional<MonsterRespawnDefinition> definition =
        monster->GetRespawnDefinition();
    if (monster->IsAlive() ||
        !definition.has_value() ||
        definition->delayTicks <= 0)
    {
        if (monster->IsAlive())
        {
            processedDeathEntityIDs.erase(event.monsterEntityID);
        }
        return;
    }

    ExecuteMonsterRespawn(*monster);
}

bool World::TryCalculateRespawnTick(
    int delayTicks,
    int &respawnTick) const
{
    if (delayTicks <= 0)
    {
        return false;
    }

    constexpr int MaxInt =
        std::numeric_limits<int>::max();

    if (currentTick > MaxInt - delayTicks)
    {
        return false;
    }

    respawnTick =
        currentTick + delayTicks;

    return true;
}

bool World::ScheduleMonsterRespawn(
    int monsterEntityID,
    int respawnTick)
{
    if (monsterRespawnEventIDs.find(
            monsterEntityID) !=
        monsterRespawnEventIDs.end())
    {
        return false;
    }

    std::uint64_t eventID = tickScheduler.Schedule(
        respawnTick,
        monsterEntityID,
        MonsterRespawnScheduledEvent{monsterEntityID});
    if (eventID == 0)
    {
        return false;
    }

    monsterRespawnEventIDs.emplace(monsterEntityID, eventID);
    return true;
}

bool World::RemoveEntity(int entityID)
{
    // Retire a departing player's private targets before removing the owner.
    // Collect IDs first: recursive removal invalidates the entity vector's
    // iterators, and the manager needs the live owner to release its binding.
    if (dynamic_cast<const Player *>(entityManager.GetEntityByID(entityID)))
    {
        std::vector<int> ownedTargets;
        for (const auto &entity : entityManager.GetEntities())
        {
            const auto *monster = dynamic_cast<const Monster *>(entity.get());
            if (monster && monster->GetIntroductoryOwnerID() == entityID)
                ownedTargets.push_back(monster->GetID());
        }
        for (int targetID : ownedTargets)
            if (!RemoveEntity(targetID))
                return false;
    }

    // All practice retirement paths share cancellation and presentation
    // cleanup, including explicit removal before the next tutorial tick.
    if (const auto *monster = dynamic_cast<const Monster *>(
            entityManager.GetEntityByID(entityID));
        monster && monster->GetIntroductoryOwnerID())
    {
        const int ownerID = *monster->GetIntroductoryOwnerID();
        if (GetMeleeTargetEntityID(ownerID) == entityID)
            ClearPendingMovementForEntity(ownerID);
        CancelActionsForEntity(entityID, ActionCancelReason::TARGET_MISSING);
        CancelMeleeActionsTargetingEntity(entityID, ActionCancelReason::TARGET_MISSING);
        for (auto presentation = meleeAttackPresentations.begin();
             presentation != meleeAttackPresentations.end();)
        {
            if (presentation->second.attackerEntityID == entityID ||
                presentation->second.defenderEntityID == entityID)
                presentation = meleeAttackPresentations.erase(presentation);
            else
                ++presentation;
        }
        // Preserve committed combat and death event receipts for this tick.
    }

    for (const auto &entity : entityManager.GetEntities())
    {
        const auto pending = interactionSystem.GetInteraction(entity->GetID());
        if (pending.has_value() && pending->targetType == InteractionTargetType::NPC &&
            pending->targetObjectID == entityID)
            movementSystem.CancelMovement(entity->GetID());
    }
    ClearPendingMovementForEntity(entityID);
    ClearPendingMeleeInteractionsInvolvingEntity(entityID);
    interactionSystem.ClearInteraction(entityID);
    interactionSystem.ClearInteractionsTargeting(entityID);
    dialogueSystem.CancelActor(entityID);
    dialogueSystem.CancelTarget(entityID);
    shopSystem.CancelActor(entityID);
    shopSystem.CancelTarget(entityID);

    auto association = monsterRespawnEventIDs.find(entityID);
    if (association != monsterRespawnEventIDs.end())
    {
        tickScheduler.Cancel(association->second);
        monsterRespawnEventIDs.erase(association);
    }
    processedDeathEntityIDs.erase(entityID);
    respawnedMonsterEntityIDsThisTick.erase(entityID);
    const bool removed = entityManager.RemoveEntity(entityID);
    if (removed)
        npcSpawnManager.UnregisterEntity(entityID);
    return removed;
}

void World::ExecuteMonsterRespawn(
    Monster &monster)
{
    const int monsterEntityID =
        monster.GetID();

    monster.RestoreHealthToFull();
    monster.ClearAggressionTargetEntityID();

    monster.GetPosition().SetPosition(
        monster.GetOriginalSpawnX(),
        monster.GetOriginalSpawnY());

    CancelActionsForEntity(
        monsterEntityID,
        ActionCancelReason::ENTITY_DIED);

    CancelMeleeActionsTargetingEntity(
        monsterEntityID,
        ActionCancelReason::ENTITY_DIED);

    ClearPendingMeleeInteractionsInvolvingEntity(
        monsterEntityID);

    ClearPendingMovementForEntity(
        monsterEntityID);

    ClearCombatFeedbackInvolvingEntity(
        monsterEntityID);

    interactionSystem.ClearInteraction(monsterEntityID);

    openedStations.erase(
        monsterEntityID);

    activeStations.erase(
        monsterEntityID);

    processedDeathEntityIDs.erase(
        monsterEntityID);

    npcSpawnManager.ResetWanderState(monsterEntityID, currentTick);

    respawnedMonsterEntityIDsThisTick.insert(
        monsterEntityID);

    Logger::Game(
        "[SPAWN] Monster " +
        std::to_string(monsterEntityID) +
        " respawned at (" +
        std::to_string(monster.GetOriginalSpawnX()) +
        ", " +
        std::to_string(monster.GetOriginalSpawnY()) +
        ")");
}

const NpcSpawnManager &World::GetNpcSpawnManager() const
{
    return npcSpawnManager;
}

void World::ClearCombatFeedbackInvolvingEntity(
    int entityID)
{
    auto iterator =
        meleeCombatFeedbacks.begin();

    while (iterator != meleeCombatFeedbacks.end())
    {
        const MeleeCombatFeedback &feedback =
            iterator->second;

        if (iterator->first == entityID ||
            feedback.attackerEntityID == entityID ||
            feedback.defenderEntityID == entityID)
        {
            iterator = meleeCombatFeedbacks.erase(
                iterator);
            continue;
        }

        ++iterator;
    }
}
