#pragma once

#include "PlayerSaveData.h"
#include "PlayerSaveFileResult.h"

#include <filesystem>

// Exact bounded bytes including line endings. An unset value means the slot
// was positively observed empty, distinct from a caller with no precondition.
struct PlayerSaveRevision
{
    std::optional<std::string> bytes;
};

// This store provides logical replacement, rollback, and sidecar recovery during
// normal process execution. It does not force file data or directory entries to
// physical storage: portable C++ has no fsync or Windows write-through guarantee.
// Abrupt power loss at rename boundaries, adversarial concurrent mutation, and
// symlink hardening remain outside this trusted local-development boundary.
class PlayerSaveFileStore
{
public:
    static PlayerSaveFileSaveResult Save(
        const std::filesystem::path &targetPath,
        const PlayerSaveData &saveData,
        PlayerSaveRevision *expected = nullptr);

    // Inspect one named file without recovery. Select chooses a committed
    // candidate. World defers FinishLoad until reconstruction and spawn checks.
    static PlayerSaveFileLoadResult Inspect(const std::filesystem::path &path);
    static PlayerSaveFileLoadResult Select(const std::filesystem::path &path);
    static bool FinishLoad(const std::filesystem::path &path, PlayerSaveFileLoadResult &selected);

    static PlayerSaveFileLoadResult Load(
        const std::filesystem::path &targetPath);
};
