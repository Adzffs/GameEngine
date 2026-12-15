#include "EntityManager.h"
#include "../../Movement/Movement.h"
#include "../../Movement/MovementRequest.h"
#include "../../Player/Player.h"
#include "../../Entity/Monster/Monster.h"
#include "../../World/World.h"
#include "../../NPC/NpcDefinitionDatabase.h"
#include <algorithm>
#include <limits>

EntityManager::EntityManager()
{
}
int EntityManager::CreatePlayer(PlayerInitializationMode initializationMode)
{
    int playerID = GetNextEntityIDCandidate();
    return RegisterPreparedPlayer(std::make_unique<Player>(playerID, initializationMode));
}

int EntityManager::GetNextEntityIDCandidate() const
{
    return nextID;
}

int EntityManager::RegisterPreparedPlayer(std::unique_ptr<Player> player)
{
    if (player == nullptr || player->GetID() <= 0 || player->GetID() != nextID ||
        entityLookup.find(player->GetID()) != entityLookup.end())
    {
        return 0;
    }

    const int playerID = player->GetID();
    if (RegisterEntity(std::move(player)) == nullptr)
    {
        return 0;
    }

    ++nextID;
    return playerID;
}
int EntityManager::CreateNPC(int x, int y, NpcType npcType, NpcSpawnId spawnId)
{
    int npcID = nextID;

    std::unique_ptr<NPC> npc =
        std::make_unique<NPC>(npcID, x, y, npcType, spawnId);

    if (RegisterEntity(std::move(npc)) == nullptr)
    {
        return 0;
    }

    nextID++;

    return npcID;
}

int EntityManager::CreateMonster(
    int x,
    int y,
    const CombatRatings &ratings,
    RewardTableType rewardTableType,
    std::optional<MonsterRespawnDefinition> respawnDefinition,
    std::optional<MonsterAggressionDefinition> aggressionDefinition,
    NpcType npcType,
    int attackDurationTicks,
    NpcSpawnId npcSpawnId,
    int wanderRadius,
    int wanderIntervalTicks)
{
    int monsterID = nextID;

    if (RegisterEntity(
            std::make_unique<Monster>(
            monsterID,
            x,
            y,
            ratings,
            rewardTableType,
            aggressionDefinition,
            respawnDefinition,
            npcType,
            attackDurationTicks,
            npcSpawnId,
            wanderRadius,
            wanderIntervalTicks)) == nullptr)
    {
        return 0;
    }

    nextID++;

    return monsterID;
}

int EntityManager::CreateIntroductoryMossling(int ownerID, int x, int y)
{
    auto *owner = dynamic_cast<Player *>(GetEntityByID(ownerID));
    if (owner == nullptr || !owner->IsAlive() ||
        owner->GetTutorialState().GetStep() != TutorialStep::SAFE_COMBAT ||
        nextID <= 0 || nextID == std::numeric_limits<int>::max())
        return 0;

    // No second target, including one awaiting retirement after defeat.
    for (const auto &entity : entities)
    {
        const auto *monster = dynamic_cast<const Monster *>(entity.get());
        if (monster && monster->GetIntroductoryOwnerID() == ownerID)
            return 0;
    }

    const auto *definition = NpcDefinitionDatabase::TryGet(
        NpcType::PASSIVE_DEVELOPMENT_MONSTER);
    if (definition == nullptr || !definition->combat ||
        definition->kind != NpcKind::MONSTER ||
        definition->combat->attackDurationTicks <= 0)
        return 0;

    auto ratings = definition->combat->ratings;
    ratings.maximumHealth = IntroductoryEncounterState::MaximumHealth;
    auto &state = owner->GetIntroductoryEncounter();
    auto candidate = state;
    const int remaining = candidate.GetRemainingHealth();
    const int monsterID = nextID;
    if (!candidate.TryBind(owner->GetTutorialState().GetStep(), ownerID,
                           monsterID, remaining, ratings.maximumHealth))
        return 0;

    // Retain the normal Mossling ratings, reward table, attack cadence and
    // visual type; never register this target with an authored spawn slot.
    auto monster = std::make_unique<Monster>(
        monsterID, x, y, ratings, definition->combat->rewardTableType,
        std::nullopt, std::nullopt, definition->type,
        definition->combat->attackDurationTicks, NpcSpawnId::NONE, 0, 0);
    monster->introductoryOwnerID = ownerID;
    monster->ApplyDamage(ratings.maximumHealth - remaining);
    if (monster->GetCurrentHealth() != remaining ||
        RegisterEntity(std::move(monster)) == nullptr)
        return 0;

    // The prepared state is a value of ints and an optional pair. Publishing
    // it only after registration keeps failed creations from consuming a bind.
    state = candidate;
    ++nextID;
    return monsterID;
}

Entity *EntityManager::GetEntityByID(int id)
{
    if (id <= 0)
    {
        return nullptr;
    }

    auto iterator = entityLookup.find(id);
    return iterator == entityLookup.end()
               ? nullptr
               : iterator->second;
}

const Entity *EntityManager::GetEntityByID(int id) const
{
    if (id <= 0)
    {
        return nullptr;
    }

    auto iterator = entityLookup.find(id);
    return iterator == entityLookup.end()
               ? nullptr
               : iterator->second;
}

Entity *EntityManager::RegisterEntity(
    std::unique_ptr<Entity> entity)
{
    if (entity == nullptr)
    {
        return nullptr;
    }

    int id = entity->GetID();
    if (id <= 0 || entityLookup.find(id) != entityLookup.end())
    {
        return nullptr;
    }

    Entity *entityPointer = entity.get();
    entities.push_back(std::move(entity));

    try
    {
        auto [iterator, inserted] =
            entityLookup.emplace(id, entityPointer);
        (void)iterator;

        if (!inserted)
        {
            entities.pop_back();
            return nullptr;
        }
    }
    catch (...)
    {
        entities.pop_back();
        throw;
    }

    return entityPointer;
}

bool EntityManager::RemoveEntity(int id)
{
    auto lookupIterator = entityLookup.find(id);
    if (lookupIterator == entityLookup.end())
    {
        return false;
    }

    Entity *entityPointer = lookupIterator->second;
    auto entityIterator = std::find_if(
        entities.begin(),
        entities.end(),
        [entityPointer](const std::unique_ptr<Entity> &entity)
        {
            return entity.get() == entityPointer;
        });

    if (entityIterator == entities.end())
    {
        entityLookup.erase(lookupIterator);
        return false;
    }

    // World cancels target actions before calling this private removal seam.
    // Keep the owning Player alive independently of the target's lifetime.
    Player *lessonOwner = nullptr;
    if (const auto *monster = dynamic_cast<const Monster *>(entityPointer))
        if (const auto ownerID = monster->GetIntroductoryOwnerID())
            lessonOwner = dynamic_cast<Player *>(GetEntityByID(*ownerID));

    entityLookup.erase(lookupIterator);
    entities.erase(entityIterator);
    if (lessonOwner)
        lessonOwner->GetIntroductoryEncounter().TryUnbind(lessonOwner->GetID(), id);
    return true;
}

bool EntityManager::RollbackLastCreatedEntity(int id)
{
    if (id <= 0 || nextID != id + 1 || entities.empty() ||
        entities.back()->GetID() != id)
    {
        return false;
    }

    if (!RemoveEntity(id))
    {
        return false;
    }

    nextID = id;
    return true;
}
const std::vector<std::unique_ptr<Entity>> &
EntityManager::GetEntities() const
{
    return entities;
}
void EntityManager::Update(World &world)
{

    for (auto &entity : entities)
    {
        entity->Update(world);
    }
}
