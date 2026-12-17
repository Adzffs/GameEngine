#pragma once

#include "../../Combat/Combatant.h"
#include "../Entity.h"
#include "MonsterAggressionDefinition.h"
#include "MonsterRespawnDefinition.h"
#include "../../Reward/RewardTableType.h"
#include "../../Stats/HealthPool.h"
#include "../../NPC/NpcType.h"
#include "../../NPC/NpcSpawnId.h"
#include <optional>

class Monster : public Entity, public Combatant
{
public:
    Monster(
        int id,
        int x,
        int y,
        const CombatRatings &ratings,
        RewardTableType rewardTableType =
            RewardTableType::NONE,
        std::optional<MonsterAggressionDefinition> aggressionDefinition =
            std::nullopt,
        std::optional<MonsterRespawnDefinition> respawnDefinition =
            std::nullopt,
        NpcType npcType = NpcType::NONE,
        int attackDurationTicks = 5,
        NpcSpawnId npcSpawnId = NpcSpawnId::NONE,
        int wanderRadius = 0,
        int wanderIntervalTicks = 0);

    void Update(World &world) override;

    CombatRatings GetCombatRatings() const override;

    int GetCurrentHealth() const override;
    int GetMaximumHealth() const override;
    bool IsAlive() const override;

    int ApplyDamage(int amount) override;
    void RestoreHealthToFull();

    // Private lesson targets have a session-local owner. World must check
    // both endpoints at admission and completion before resolving combat.
    std::optional<int> GetIntroductoryOwnerID() const { return introductoryOwnerID; }
    bool AllowsCombatWith(int peerID) const
    {
        return !introductoryOwnerID || *introductoryOwnerID == peerID;
    }

    RewardTableType GetRewardTableType() const;
    bool HasRespawnDefinition() const;
    std::optional<MonsterRespawnDefinition> GetRespawnDefinition() const;
    bool HasAggressionDefinition() const;
    std::optional<MonsterAggressionDefinition> GetAggressionDefinition() const;

    static constexpr int InvalidAggressionTargetEntityID = -1;
    int GetAggressionTargetEntityID() const;
    void SetAggressionTargetEntityID(int targetEntityID);
    void ClearAggressionTargetEntityID();

    int GetOriginalSpawnX() const;
    int GetOriginalSpawnY() const;
    NpcType GetNpcType() const;
    int GetAttackDurationTicks() const;
    NpcSpawnId GetNpcSpawnId() const;
    int GetWanderRadius() const;
    int GetWanderIntervalTicks() const;

private:
    friend class EntityManager;
    // Set exactly once by the private factory before registration.
    std::optional<int> introductoryOwnerID;
    CombatRatings combatRatings;
    HealthPool healthPool;
    RewardTableType rewardTableType;
    std::optional<MonsterAggressionDefinition> aggressionDefinition;
    std::optional<MonsterRespawnDefinition> respawnDefinition;
    int aggressionTargetEntityID =
        InvalidAggressionTargetEntityID;
    const int originalSpawnX;
    const int originalSpawnY;
    const NpcType npcType;
    const int attackDurationTicks;
    const NpcSpawnId npcSpawnId;
    const int wanderRadius;
    const int wanderIntervalTicks;
};
