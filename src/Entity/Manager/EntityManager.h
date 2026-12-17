#pragma once
#include <memory>
#include "../Entity.h"
#include <unordered_map>
#include <vector>
#include "../../Player/Player.h"
#include "../../NPC/NPC.h"
#include "../../Entity/Monster/MonsterAggressionDefinition.h"
#include "../../Entity/Monster/MonsterRespawnDefinition.h"
#include "../../Reward/RewardTableType.h"
#include "../../Stats/CombatRatings.h"
#include "../../NPC/NpcType.h"
#include "../../NPC/NpcSpawnId.h"
#include <optional>
class World;
struct EntityManagerTestAccess;

class EntityManager
{
public:
    EntityManager();

    int CreatePlayer(PlayerInitializationMode initializationMode =
        PlayerInitializationMode::DEVELOPMENT_DEFAULTS);

    int CreateNPC(int x, int y, NpcType npcType = NpcType::NONE,
                  NpcSpawnId spawnId = NpcSpawnId::NONE);

    int CreateMonster(
        int x,
        int y,
        const CombatRatings &ratings,
        RewardTableType rewardTableType =
            RewardTableType::NONE,
        std::optional<MonsterRespawnDefinition> respawnDefinition =
            std::nullopt,
        std::optional<MonsterAggressionDefinition> aggressionDefinition =
            std::nullopt,
        NpcType npcType = NpcType::NONE,
        int attackDurationTicks = 5,
        NpcSpawnId npcSpawnId = NpcSpawnId::NONE,
        int wanderRadius = 0,
        int wanderIntervalTicks = 0);

    void Update(World &world);

    Entity *GetEntityByID(int id);
    const Entity *GetEntityByID(int id) const;

    const std::vector<std::unique_ptr<Entity>> &GetEntities() const;

private:
    int GetNextEntityIDCandidate() const;
    int RegisterPreparedPlayer(std::unique_ptr<Player> player);
    // World selects a reachable free tile. Not a command-facing creation path.
    int CreateIntroductoryMossling(int ownerID, int x, int y);
    Entity *RegisterEntity(std::unique_ptr<Entity> entity);
    bool RemoveEntity(int id);
    bool RollbackLastCreatedEntity(int id);

    // Vector order is authoritative for deterministic iteration. Moving a
    // unique_ptr during vector growth does not move its heap-allocated Entity.
    std::vector<std::unique_ptr<Entity>> entities;
    // Non-owning pointers remain stable until the matching owner is removed.
    std::unordered_map<int, Entity *> entityLookup;

    int nextID = 1;

    friend struct EntityManagerTestAccess;
    friend class World;
};
