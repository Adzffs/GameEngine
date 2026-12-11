#include "WorldPlayerPersistenceLifecycle.h"

#include "../World/World.h"
#include "../Player/Player.h"

#include <utility>

WorldPlayerPersistenceLifecycle::WorldPlayerPersistenceLifecycle(
    std::filesystem::path savePath, PlayerInitializationMode newPlayerMode)
    : savePath(std::move(savePath)), newPlayerMode(newPlayerMode)
{
}

WorldPlayerPersistenceStartupResult WorldPlayerPersistenceLifecycle::Start(World &world, TimePoint now,
    const PlayerSaveRevision *selection)
{
    WorldPlayerPersistenceStartupResult result;
    if (state != WorldPlayerPersistenceLifecycleState::NOT_STARTED)
    {
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::ALREADY_STARTED,
                        "Player persistence lifecycle has already been started");
        return result;
    }
    if (savePath.empty())
    {
        state = WorldPlayerPersistenceLifecycleState::FAILED;
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::INVALID_SAVE_PATH,
                        "Player persistence save path must not be empty");
        return result;
    }

    auto owner = std::make_unique<PlayerSaveSlot>();
    const auto claim = owner->Acquire(savePath);
    if (claim != PlayerSaveSlot::Claim::ACQUIRED)
    {
        state = WorldPlayerPersistenceLifecycleState::FAILED;
        const bool busy = claim == PlayerSaveSlot::Claim::BUSY;
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        busy ? WorldPlayerPersistenceLifecycleIssueCode::SLOT_BUSY
                             : WorldPlayerPersistenceLifecycleIssueCode::SLOT_UNAVAILABLE,
                        busy ? "This character is already open. Close the other game or try without saving."
                             : "Cannot reserve this save. Choose a writable folder and a different slot name.");
        return result;
    }
    savePath = owner->Path();
    // The menu is a read-only preview. Repeat the decision under ownership.
    if (selection)
    {
        const auto current = PlayerSaveFileStore::Select(savePath);
        const bool matches = selection->bytes ?
            current.IsSuccess() && current.SourceBytes() == *selection->bytes :
            current.IsNotFound() && owner->IsUnused();
        if (!matches)
        {
            state = WorldPlayerPersistenceLifecycleState::FAILED;
            result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                            WorldPlayerPersistenceLifecycleIssueCode::SAVE_CONFLICT,
                            "The selected slot changed. Return to character selection and check its contents.");
            return result;
        }
    }
    WorldPlayerLoadResult worldResult = world.LoadOrCreatePlayerFromFile(savePath, newPlayerMode);
    const bool loaded = worldResult.WasLoadedFromFile();
    const bool created = worldResult.WasCreatedNew();
    const int runtimeID = worldResult.GetPlayerEntityID();
    const bool worldSucceeded = worldResult.IsSuccess();
    result.SetWorldLoadResult(std::move(worldResult));
    if (!worldSucceeded)
    {
        state = WorldPlayerPersistenceLifecycleState::FAILED;
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::STARTUP_LOAD_OR_CREATE_FAILED,
                        "World could not load or create the development Player");
        return result;
    }
    if (runtimeID <= 0)
    {
        state = WorldPlayerPersistenceLifecycleState::FAILED;
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::TRACKED_PLAYER_INVALID,
                        "World returned an invalid runtime Player ID");
        return result;
    }
    if (!loaded && !created)
    {
        state = WorldPlayerPersistenceLifecycleState::FAILED;
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::STARTUP_LOAD_OR_CREATE_FAILED,
                        "World returned an unexpected Player load status");
        return result;
    }

    result.SetPlayerEntityID(runtimeID);
    result.SetStatus(loaded ? WorldPlayerPersistenceStartupStatus::LOADED_EXISTING
                            : WorldPlayerPersistenceStartupStatus::CREATED_NEW);
    if (loaded) revision.bytes = result.GetWorldLoadResult().GetFileLoadResult().SourceBytes();
    slot = std::move(owner);
    playerEntityID = runtimeID;
    state = WorldPlayerPersistenceLifecycleState::ACTIVE;
    nextAutosave = now + AutosaveInterval;
    return result;
}

WorldPlayerPersistenceOperationResult WorldPlayerPersistenceLifecycle::SaveActivePlayer(
    const World &world)
{
    WorldPlayerPersistenceOperationResult result;
    if (state != WorldPlayerPersistenceLifecycleState::ACTIVE)
    {
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::NOT_ACTIVE,
                        "Player persistence lifecycle is not active");
        return result;
    }
    if (!playerEntityID.has_value() || *playerEntityID <= 0)
    {
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::TRACKED_PLAYER_INVALID,
                        "Tracked runtime Player ID is invalid");
        return result;
    }

    const int runtimeID = *playerEntityID;
    if (conflict)
    {
        result.SetPlayerEntityID(runtimeID);
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        WorldPlayerPersistenceLifecycleIssueCode::SAVE_CONFLICT,
                        "Save changed on disk. Save this session as a separate copy.");
        return result;
    }
    WorldPlayerSaveResult worldResult = world.SavePlayerToFile(runtimeID, savePath, &revision);
    const bool saved = worldResult.IsSuccess();
    conflict = worldResult.GetFileSaveResult().Contains(PlayerSaveFileIssueCode::SAVE_CONFLICT);
    result.SetWorldSaveResult(std::move(worldResult));
    result.SetPlayerEntityID(runtimeID);
    if (!saved)
    {
        result.AddIssue(WorldPlayerPersistenceLifecycleIssueSeverity::ERROR,
                        conflict ? WorldPlayerPersistenceLifecycleIssueCode::SAVE_CONFLICT
                                 : WorldPlayerPersistenceLifecycleIssueCode::SAVE_FAILED,
                        conflict ? "Save changed on disk. Save this session as a separate copy."
                                 : "World could not save the tracked development Player");
        return result;
    }
    result.SetStatus(WorldPlayerPersistenceOperationStatus::SAVED);
    return result;
}

WorldPlayerPersistenceOperationResult WorldPlayerPersistenceLifecycle::SaveNow(const World &world, TimePoint now)
{
    auto result = SaveActivePlayer(world);
    if (conflict) nextAutosave.reset();
    else if (state == WorldPlayerPersistenceLifecycleState::ACTIVE)
        nextAutosave = now + (result.IsSuccess() ? AutosaveInterval : RetryInterval);
    return result;
}

PlayerAutosaveResult WorldPlayerPersistenceLifecycle::PollAutosave(const World &world, TimePoint now)
{
    if (state != WorldPlayerPersistenceLifecycleState::ACTIVE || !nextAutosave)
        return {};
    if (now < *nextAutosave)
        return {PlayerAutosaveStatus::NOT_DUE, std::nullopt};

    // Death is a normal transient state, not a failed file write. Leave the
    // deadline due so the first completed respawn tick can checkpoint the pile.
    for (const auto &entity : world.GetEntities())
        if (playerEntityID && entity->GetID() == *playerEntityID)
            if (const auto *player = dynamic_cast<const Player *>(entity.get());
                player != nullptr && !player->IsAlive())
                return {PlayerAutosaveStatus::WAITING_FOR_RESPAWN, std::nullopt};

    auto result = SaveNow(world, now);
    const auto status = result.IsSuccess() ? PlayerAutosaveStatus::SAVED : PlayerAutosaveStatus::FAILED;
    return {status, std::move(result)};
}

WorldPlayerPersistenceOperationResult WorldPlayerPersistenceLifecycle::Shutdown(const World &world, TimePoint now)
{
    if (state == WorldPlayerPersistenceLifecycleState::SHUT_DOWN)
    {
        WorldPlayerPersistenceOperationResult result;
        result.SetStatus(WorldPlayerPersistenceOperationStatus::ALREADY_SHUT_DOWN);
        if (playerEntityID.has_value()) result.SetPlayerEntityID(*playerEntityID);
        return result;
    }

    WorldPlayerPersistenceOperationResult result = SaveNow(world, now);
    if (result.IsSuccess())
    {
        state = WorldPlayerPersistenceLifecycleState::SHUT_DOWN;
        nextAutosave.reset();
        slot.reset();
    }
    return result;
}

bool WorldPlayerPersistenceLifecycle::SaveCopyAndClose(
    const World &world, const std::filesystem::path &destination)
{
    if (state != WorldPlayerPersistenceLifecycleState::ACTIVE || !conflict || !playerEntityID) return false;
    PlayerSaveSlot copy;
    if (copy.Acquire(destination) != PlayerSaveSlot::Claim::ACQUIRED || !copy.IsUnused()) return false;
    PlayerSaveRevision empty;
    if (!world.SavePlayerToFile(*playerEntityID, copy.Path(), &empty).IsSuccess()) return false;
    const auto verified = PlayerSaveFileStore::Inspect(copy.Path());
    if (!verified.IsSuccess() || verified.SourceBytes() != empty.bytes) return false;
    state = WorldPlayerPersistenceLifecycleState::SHUT_DOWN;
    nextAutosave.reset();
    slot.reset();
    return true;
}
