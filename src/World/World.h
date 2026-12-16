#pragma once
#include <memory>
#include <queue>
#include "../Movement/MovementRequest.h"
#include "../Entity/Manager/EntityManager.h"
#include "Map.h"
#include "Object/Manager/ObjectManager.h"
#include "Event/ActionLifecycleEvent.h"
#include "Event/EntityDiedEvent.h"
#include "../Action/ActionManager.h"
#include "../Action/ActionCancelReason.h"
#include "../Action/ActionValidationResult.h"
#include "../Movement/MovementDestinationRequest.h"
#include "../Movement/MovementSystem.h"
#include "../Equipment/EquipmentSlotType.h"
#include "../Recipe/RecipeType.h"
#include <map>
#include "../Combat/CombatService.h"
#include "../Combat/MeleeCombatFeedback.h"
#include "../Combat/MeleeAttackPresentation.h"
#include "../Combat/MeleeEngagementSystem.h"
#include "../Reward/ItemReward.h"
#include "../Reward/RewardTableRoller.h"
#include "../Reward/RewardTableType.h"
#include "../Stats/CombatRatings.h"
#include "../Entity/Monster/MonsterAggressionDefinition.h"
#include "../StatusEffect/StatusEffectDefinition.h"
#include "../StatusEffect/StatusEffectType.h"
#include "../Entity/Monster/MonsterRespawnDefinition.h"
#include "../NPC/NpcSpawnManager.h"
#include "../NPC/NpcInteractionType.h"
#include "../NPC/NpcTalkEvent.h"
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "../Command/CommandProcessingResult.h"
#include "../Command/ServerCommandQueue.h"
#include "../Scheduling/TickScheduler.h"
#include "../AI/MonsterAIIntent.h"
#include "../Interaction/InteractionSystem.h"
#include "../Gathering/GatheringSystem.h"
#include "../Gathering/GatheringRewardEvent.h"
#include "../Recipe/RecipeActionSystem.h"
#include "../Recipe/CraftingSessionSystem.h"
#include "../Dialogue/DialogueSystem.h"
#include "../Shop/ShopOpenedEvent.h"
#include "../Shop/ShopSystem.h"
#include "../Shop/ShopTransactionEvent.h"
#include "../Persistence/WorldPlayerPersistenceResult.h"
#include <filesystem>
#include "GroundItem.h"
#include "PlayerRecoveryPile.h"
#include "../Tutorial/EmergencyToolRecovery.h"
#include "../Bank/BankSession.h"
#include "../Content/Export/StarterWorldSnapshot.h"

class RandomSource;
class Monster;
struct NpcSpawnDefinition;
struct DialogueNodeDefinition;
enum class NpcType;
struct WorldTestAccess;
struct PlayerSaveRevision;

class World
{
public:
    World();
    explicit World(const StarterWorldExport::Snapshot &snapshot);
    explicit World(const std::optional<StarterWorldExport::Snapshot> &snapshot);
    World(
        const StarterWorldExport::Snapshot &snapshot,
        unsigned int combatSeed,
        unsigned int rewardSeed = 7331U,
        unsigned int gatheringSeed = 9001U);
    explicit World(
        unsigned int combatSeed,
        unsigned int rewardSeed = 7331U,
        unsigned int gatheringSeed = 9001U);
    explicit World(std::unique_ptr<RandomSource> combatRandomSource);
    World(
        std::unique_ptr<RandomSource> combatRandomSource,
        std::unique_ptr<RandomSource> rewardRandomSource);
    World(
        std::unique_ptr<RandomSource> combatRandomSource,
        std::unique_ptr<RandomSource> rewardRandomSource,
        std::unique_ptr<RandomSource> gatheringRandomSource);

    void Update();

    std::uint64_t EnqueueCommand(
        ServerCommandData command);

    const std::vector<CommandProcessingResult> &
    GetCommandProcessingResults() const;

    const CraftingSessionSnapshot *GetCraftingSession(int actorEntityID) const;
    const ActiveBankSession *GetBankSession(int actorEntityID) const;

    Map &GetMap();

    int CreatePlayer(PlayerInitializationMode initializationMode =
        PlayerInitializationMode::DEVELOPMENT_DEFAULTS);
    WorldPlayerLoadResult LoadOrCreatePlayerFromFile(
        const std::filesystem::path &savePath,
        PlayerInitializationMode newPlayerMode = PlayerInitializationMode::DEVELOPMENT_DEFAULTS);
    // Validate an explicitly selected file in a disposable World, without
    // reconciling any of its neighbours or creating a missing character.
    WorldPlayerLoadResult StagePlayerCopy(const PlayerSaveFileLoadResult &candidate);
    WorldPlayerSaveResult SavePlayerToFile(
        int playerEntityID,
        const std::filesystem::path &savePath,
        PlayerSaveRevision *expected = nullptr) const;
    // Lower-level compatibility seam used by focused tests and ad-hoc
    // runtime fixtures. Built-in content must use the NpcType overload.
    int CreateMonster(
        int x,
        int y,
        const CombatRatings &ratings,
        RewardTableType rewardTableType =
            RewardTableType::NONE,
        std::optional<MonsterRespawnDefinition> respawnDefinition =
            std::nullopt,
        std::optional<MonsterAggressionDefinition> aggressionDefinition =
            std::nullopt);
    int CreateMonster(
        NpcType npcType,
        const NpcSpawnDefinition &spawn);
    int CreateNpc(NpcType npcType, const NpcSpawnDefinition &spawn);
    Entity *GetEntityByID(int id);
    const std::vector<std::unique_ptr<Entity>> &
    GetEntities() const;

    const std::vector<ResourceNode> &
    GetResources() const;
    ResourceNode *GetResourceAt(int x, int y);

    const std::vector<CraftingStation> &
    GetStations() const;
    const std::vector<GroundItem> &GetGroundItems() const;
    const GroundItem *GetGroundItemByID(int id) const;
    const GroundItem *GetGroundItemAt(int x, int y) const;
    const PlayerRecoveryPile *GetPlayerRecoveryPile(
        int playerEntityID) const;
    // Read-only preflight; does not authorize a grant or mutate ownership.
    EmergencyToolRecovery::Preflight InspectEmergencyTool(
        int actorEntityID, ToolType family) const;

    CraftingStation *GetStationAt(
        int x,
        int y);

    void QueueMovementRequest(
        const MovementRequest &request);
    void QueueMovementDestination(
        const MovementDestinationRequest &request);
    bool ClearMovementPath(int entityID);
    bool HasActiveMovementPath(int entityID) const;
    std::optional<Position> GetMovementDestination(int entityID) const;
    void QueueResourceInteraction(
        int entityID,
        int resourceID);
    void QueueStationInteraction(
        int entityID,
        int stationID);
    bool QueueMeleeEngagementRequest(
        int attackerEntityID,
        int defenderEntityID,
        int durationTicks,
        bool instantOpeningAttack = false);
    void CancelActionsForEntity(
        int entityID,
        ActionCancelReason reason =
            ActionCancelReason::NONE);
    void CloseStationInteraction(
        int entityID);
    void ClearPendingResourceInteraction(
        int entityID);
    void ClearPendingStationInteraction(
        int entityID);

    bool ConsumeOpenedStation(
        int entityID,
        StationType &stationType);

    bool HasActiveStation(
        int entityID) const;

    bool IsStationUsableForRecipeValidation(
        int entityID,
        StationType requiredStationType) const;

    const Action *GetActionForEntity(
        int entityID) const;

    bool TryEquipInventoryItem(
        int entityID,
        int slotIndex);

    bool TryConsumeFood(
        int playerEntityID,
        int inventorySlotIndex);

    bool TryUnequipItem(
        int entityID,
        EquipmentSlotType equipmentSlot);

    bool TryStartRecipeAction(
        int entityID,
        RecipeType recipeType);

    bool TryStartMeleeAttack(
        int attackerEntityID,
        int defenderEntityID,
        int durationTicks);

    bool TryStartMeleeEngagement(
        int attackerEntityID,
        int defenderEntityID,
        int durationTicks,
        bool instantOpeningAttack = false);

    bool TryApplyStatusEffect(
        int playerEntityID,
        const StatusEffectDefinition &definition);

    bool TryRemoveStatusEffect(
        int playerEntityID,
        StatusEffectType type);

    bool HasPendingMeleeEngagement(
        int attackerEntityID) const;

    std::optional<int> GetMeleeTargetEntityID(
        int attackerEntityID) const;

    int GetCurrentTick() const;

    // Temporary global seam used by tests and manual debugging.
    // This is not intended as the long-term per-entity combat event model.
    const std::optional<MeleeAttackResult> &
    GetLastMeleeAttackResult() const;

    const std::map<int, MeleeCombatFeedback> &
    GetMeleeCombatFeedbacks() const;
    // Per-tick committed outcomes survive display cleanup on a fatal hit.
    const std::vector<MeleeCombatFeedback> &GetMeleeCombatEvents() const { return meleeCombatEvents; }
    const std::map<int, MeleeAttackPresentation> &
    GetMeleeAttackPresentations() const;

    const std::vector<EntityDiedEvent> &
    GetEntityDiedEvents() const;

    struct PlayerDeathRecovery
    {
        int playerEntityID;
        int killerEntityID;
        int deathX;
        int deathY;
        int respawnTick;
    };

    const PlayerDeathRecovery *GetPlayerDeathRecovery(
        int playerEntityID) const;

    const std::vector<ActionLifecycleEvent> &
    GetActionLifecycleEvents() const;
    const std::vector<GatheringRewardEvent> &GetGatheringRewardEvents() const { return gatheringRewardEvents; }

    int GetScheduledMonsterRespawnCount() const;
    bool HasScheduledMonsterRespawn(
        int monsterEntityID) const;
    std::optional<int> GetScheduledMonsterRespawnTick(
        int monsterEntityID) const;
    const NpcSpawnManager &GetNpcSpawnManager() const;
    const std::vector<NpcTalkEvent> &GetNpcTalkEvents() const;
    const ActiveDialogueSession *GetActiveDialogueSession(int actorEntityID) const;
    const ActiveShopSession *GetActiveShopSession(int actorEntityID) const;
    const std::vector<ShopOpenedEvent> &GetShopOpenedEvents() const;
    const std::vector<ShopTransactionEvent> &GetShopTransactionEvents() const;

private:
    std::vector<MeleeCombatFeedback> meleeCombatEvents;
    friend struct WorldTestAccess;

    World(
        const std::optional<StarterWorldExport::Snapshot> &snapshot,
        std::unique_ptr<RandomSource> combatRandomSource,
        std::unique_ptr<RandomSource> rewardRandomSource,
        std::unique_ptr<RandomSource> gatheringRandomSource);

    // Validation happens before Map or any runtime population is constructed.
    const std::optional<StarterWorldExport::Snapshot> importedStarterSnapshot;
    std::map<NpcSpawnId, NpcSpawnDefinition> importedStarterSpawns;
    const NpcSpawnDefinition *TryGetStarterSpawn(NpcSpawnId spawnId) const;
    Position GetStarterPlayerSpawn() const;
    bool IsStarterSpawnReachableFrom(int x, int y);
    void CreateImportedPlacements(StarterWorldExport::InitializationStage stage);
    bool importedDelayedPlacementsCreated = false;

    using PlayerReconstructionFunction = std::unique_ptr<Player> (*)(
        int,
        const PlayerSaveData &,
        PlayerSaveValidationReport &);

    WorldPlayerLoadResult TryRegisterLoadedPlayer(
        PlayerSaveFileLoadResult fileLoadResult,
        const PlayerSaveData &saveData,
        PlayerReconstructionFunction reconstructPlayer,
        const std::filesystem::path &recoveryTarget = {});

    EntityManager entityManager;

    NpcSpawnManager npcSpawnManager;

    ObjectManager objectManager;

    ActionManager actionManager;

    CombatService combatService;

    std::unique_ptr<RandomSource>
        rewardRandomSource;

    std::unique_ptr<RandomSource>
        gatheringRandomSource;

    std::unique_ptr<RewardTableRoller>
        rewardTableRoller;

    Map map;

    MovementSystem movementSystem;

    MeleeEngagementSystem meleeEngagementSystem;

    InteractionSystem interactionSystem;
    DialogueSystem dialogueSystem;
    ShopSystem shopSystem;

    GatheringSystem gatheringSystem;

    RecipeActionSystem recipeActionSystem;
    CraftingSessionSystem craftingSessionSystem;

    void CreateResource(
        ResourceType resourceType,
        int x,
        int y);

    void CreateStation(
        StationType stationType,
        int x,
        int y);
    void EnsureAdvancedStarterMonsters();
    void EnsureStarterSupportingCharacters();
    bool advancedStarterMonstersCreated = false;
    bool starterSupportingCharactersCreated = false;

    void ProcessMovementRequests();
    void ProcessQueuedCommands();
    void ProcessMovementSystem();
    void ProcessGroundItemPickups();
    void ProcessPlayerRecoveryPiles();
    void ProcessTutorialProgress();
    void ProcessInteractionSystem();
    bool PublishDialogueNode(const ActiveDialogueSession &session,
                             const DialogueNodeDefinition &node);
    bool TryOpenShop(const InteractionIntent &intent);
    bool TryProcessShopTransaction(int actorEntityID, ShopSessionId sessionId,
        ItemType itemType, int quantity, ShopTransactionType transactionType);
    const ActiveShopSession *ValidateActiveShopSession(
        int actorEntityID, ShopSessionId sessionId, bool closeLifecycleFailure);
    void ProcessMeleeEngagementSystem();
    void ProcessCompletedActions(
        const std::vector<Action> &completedActions);
    bool TryReplaceCraftingSessionState(
        const ReplaceCraftingSessionStateCommand &command);
    bool TryReplaceCraftingInteractionState(
        const ReplaceCraftingInteractionStateCommand &command);
    bool TrySettleCraftingSession(int actorEntityID);
    void RevalidateCraftingSessions();
    MeleeCompletionContext BuildMeleeCompletionContext(
        int attackerEntityID,
        int defenderEntityID) const;
    void ProcessAggressiveMonsters();
    void TryProcessIdleWander(Monster &monster);
    void ExecuteMonsterAIIntent(
        const MonsterAIIntent &intent);
    void PublishActionLifecycleEvents();
    void RecordActionStartedEvent(
        const ActionStartedSnapshot &snapshot);
    void RecordActionCompletedEvent(
        const Action &action);
    void RecordActionCancelledEvent(
        const CancelledActionSnapshot &snapshot);
    void StartAction(
        const Action &action);
    void RestartAction(
        const Action &action);
    ActionValidationResult ValidateGatheringAction(
        int entityID,
        int resourceID,
        bool checkInventorySpace);
    ActionValidationResult ValidateRecipeAction(
        int entityID,
        RecipeType recipeType);
    ActionValidationResult ValidateMeleeAttackAction(
        int attackerEntityID,
        int defenderEntityID);
    ActionValidationResult ValidateMeleeStartAction(
        int attackerEntityID,
        int defenderEntityID,
        int durationTicks);
    bool TryStartMeleeAction(
        int attackerEntityID,
        int defenderEntityID,
        int durationTicks,
        bool repeating,
        bool instantOpeningAttack = false);
    bool IsValidMonsterAggressionTarget(
        const Monster &monster,
        int targetEntityID);
    std::optional<std::pair<int, int>> FindMeleeApproachTile(
        int attackerX,
        int attackerY,
        int defenderX,
        int defenderY);
    void CancelGatheringForToolChange(
        int entityID);
    bool IsStationUsable(
        int entityID,
        StationType requiredStationType) const;
    void CleanupInvalidActiveStationEntry(
        int entityID,
        StationType requiredStationType);
    ActionValidationResult ValidateRecipeActionReadOnly(
        int entityID,
        RecipeType recipeType) const;
    bool CanUseStation(
        int entityID,
        StationType requiredStationType);
    std::queue<MovementRequest> movementRequests;

    std::map<int, StationType> openedStations;
    std::map<int, int> activeStations;
    std::map<int, ActiveBankSession> activeBankSessions;
    BankSessionId nextBankSessionId = 1;

    std::optional<MeleeAttackResult>
        lastMeleeAttackResult;

    std::vector<ActionLifecycleEvent>
        pendingActionLifecycleEvents;

    std::vector<ActionLifecycleEvent>
        publishedActionLifecycleEvents;

    ServerCommandQueue serverCommandQueue;

    std::vector<GroundItem> groundItems;
    int nextGroundItemID = 1;
    std::map<int, int> pendingGroundItemPickups;
    std::map<int, PlayerRecoveryPile> playerRecoveryPiles;
    std::set<int> bankDepositorsThisTick;
    static constexpr int PlayerRecoveryPileLifetimeTicks = 600;

    std::vector<CommandProcessingResult>
        pendingCommandProcessingResults;

    std::vector<CommandProcessingResult>
        publishedCommandProcessingResults;

    std::vector<NpcTalkEvent> pendingNpcTalkEvents;
    std::vector<NpcTalkEvent> publishedNpcTalkEvents;
    std::vector<ShopOpenedEvent> pendingShopOpenedEvents;
    std::vector<ShopOpenedEvent> publishedShopOpenedEvents;
    std::vector<ShopTransactionEvent> pendingShopTransactionEvents;
    std::vector<ShopTransactionEvent> publishedShopTransactionEvents;

    int currentTick = 0;
    std::vector<GatheringRewardEvent> gatheringRewardEvents;

    std::map<int, MeleeCombatFeedback>
        meleeCombatFeedbacks;
    std::map<int, MeleeAttackPresentation> meleeAttackPresentations;

    static constexpr int MeleeCombatFeedbackLifetimeTicks = 3;

    void UpdateMeleeCombatFeedback();
    void UpdateMeleeAttackPresentations();
    void RecordMeleeCombatFeedback(
        int attackerEntityID,
        int defenderEntityID,
        const MeleeAttackResult &result);
    void AwardMeleeStyleExperience(
        int attackerEntityID,
        const MeleeAttackResult &result);

    void TryStartMonsterRetaliation(
        int monsterEntityID,
        int playerEntityID);

    void CancelMeleeActionsTargetingEntity(
        int targetEntityID,
        ActionCancelReason reason =
            ActionCancelReason::ENTITY_DIED);

    void ClearPendingMeleeInteractionsInvolvingEntity(
        int entityID);

    void ClearPendingMovementForEntity(
        int entityID);

    void HandleCombatantDeath(
        int deadEntityID,
        int killerEntityID =
            EntityDiedEvent::InvalidKillerEntityID);

    void RecordEntityDiedEvent(
        int deadEntityID,
        int killerEntityID);

    void ProcessDeadCombatantCleanup();
    void ProcessPlayerRespawns();
    void ProcessEntityDeathRewards();
    void TickPlayerStatusEffects();
    void ScheduleMonsterRespawnsFromDeathEvents();
    void ProcessScheduledEvents();
    void HandleScheduledEvent(
        const MonsterRespawnScheduledEvent &event,
        std::uint64_t eventID);
    bool TryCalculateRespawnTick(
        int delayTicks,
        int &respawnTick) const;
    bool ScheduleMonsterRespawn(
        int monsterEntityID,
        int respawnTick);
    bool RemoveEntity(int entityID);
    void ExecuteMonsterRespawn(
        Monster &monster);
    void ClearCombatFeedbackInvolvingEntity(
        int entityID);

    static bool TryBuildLootReceiptMessage(
        const std::vector<ItemReward> &rewards,
        std::string &message);

    std::set<int> processedDeathEntityIDs;
    std::vector<EntityDiedEvent> entityDiedEvents;
    std::map<int, PlayerDeathRecovery> playerDeathRecoveries;
    static constexpr int PlayerRespawnDelayTicks = 4;
    TickScheduler tickScheduler;
    std::unordered_map<int, std::uint64_t>
        monsterRespawnEventIDs;

    std::set<int>
        respawnedMonsterEntityIDsThisTick;
};
