#include "PlayerSaveFileStore.h"

#include "PlayerSaveTextCodec.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <utility>

#ifdef GAMEENGINE_PLAYER_SAVE_CRASH_TEST
// Linked exclusively by the standalone interruption probe.
void PlayerSaveTestBoundary(const char *phase);
#endif

namespace
{
    constexpr std::size_t READ_CHUNK_BYTES = 4096;

    std::filesystem::path Sidecar(const std::filesystem::path &target, const char *suffix)
    {
        std::filesystem::path result = target;
        result += suffix;
        return result;
    }

    enum class ReadStatus { SUCCESS, OPEN_FAILED, TOO_LARGE, READ_FAILED };
    struct ReadResult { ReadStatus status; std::string bytes; std::error_code systemError; };

    ReadResult ReadBounded(const std::filesystem::path &path)
    {
        std::ifstream input(path, std::ios::binary | std::ios::in);
        if (!input.is_open())
            return {ReadStatus::OPEN_FAILED, {}, std::make_error_code(std::errc::io_error)};
        std::string bytes;
        bytes.reserve(READ_CHUNK_BYTES);
        std::array<char, READ_CHUNK_BYTES> chunk{};
        while (input)
        {
            input.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            const std::streamsize count = input.gcount();
            if (count > 0)
            {
                if (bytes.size() + static_cast<std::size_t>(count) > MAX_PLAYER_SAVE_TEXT_BYTES)
                    return {ReadStatus::TOO_LARGE, {}, {}};
                bytes.append(chunk.data(), static_cast<std::size_t>(count));
            }
        }
        if (input.bad())
            return {ReadStatus::READ_FAILED, {}, std::make_error_code(std::errc::io_error)};
        return {ReadStatus::SUCCESS, std::move(bytes), {}};
    }

    bool Exists(const std::filesystem::path &path, std::error_code &error)
    {
        error.clear();
        return std::filesystem::exists(path, error);
    }

    bool ValidPath(const std::filesystem::path &target, PlayerSaveFileSaveResult &result)
    {
        const auto filename = target.filename();
        if (target.empty() || filename.empty() || filename == "." || filename == "..")
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            target, {}, "Target path must name a file");
            return false;
        }
        std::error_code error;
        const bool targetExists = Exists(target, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            target, error, "Could not inspect target path");
            return false;
        }
        if (targetExists && std::filesystem::is_directory(target, error))
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TARGET_IS_DIRECTORY,
                            target, error, "Target path is a directory");
            return false;
        }
        const auto parent = target.parent_path();
        const bool parentExists = !parent.empty() && Exists(parent, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            parent, error, "Could not inspect target parent");
            return false;
        }
        const bool parentIsDirectory = !parentExists || std::filesystem::is_directory(parent, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            parent, error, "Could not inspect target parent type");
            return false;
        }
        if (parentExists && !parentIsDirectory)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::PARENT_PATH_IS_NOT_DIRECTORY,
                            parent, error, "Target parent is not a directory");
            return false;
        }
        return true;
    }

    bool ValidPath(const std::filesystem::path &target, PlayerSaveFileLoadResult &result)
    {
        const auto filename = target.filename();
        if (target.empty() || filename.empty() || filename == "." || filename == "..")
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            target, {}, "Target path must name a file");
            return false;
        }
        std::error_code error;
        const bool targetExists = Exists(target, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            target, error, "Could not inspect target path");
            return false;
        }
        if (targetExists && std::filesystem::is_directory(target, error))
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TARGET_IS_DIRECTORY,
                            target, error, "Target path is a directory");
            return false;
        }
        const auto parent = target.parent_path();
        const bool parentExists = !parent.empty() && Exists(parent, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            parent, error, "Could not inspect target parent");
            return false;
        }
        const bool parentIsDirectory = !parentExists || std::filesystem::is_directory(parent, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                            parent, error, "Could not inspect target parent type");
            return false;
        }
        if (parentExists && !parentIsDirectory)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::PARENT_PATH_IS_NOT_DIRECTORY,
                            parent, error, "Target parent is not a directory");
            return false;
        }
        return true;
    }

    template <typename Result>
    bool RemoveArtifact(const std::filesystem::path &path, Result &result,
                        PlayerSaveFileIssueCode code, PlayerSaveFileIssueSeverity severity,
                        const char *message)
    {
        std::error_code error;
        if (!Exists(path, error))
        {
            if (!error) return true;
            result.AddIssue(severity, code, path, error, message);
            return severity == PlayerSaveFileIssueSeverity::WARNING;
        }
        const bool regularFile = std::filesystem::is_regular_file(path, error);
        if (error || !regularFile)
        {
            result.AddIssue(severity, code, path, error,
                            "Transaction sidecar is not a removable regular file");
            return severity == PlayerSaveFileIssueSeverity::WARNING;
        }
        if (!std::filesystem::remove(path, error))
        {
            result.AddIssue(severity, code, path, error, message);
            return severity == PlayerSaveFileIssueSeverity::WARNING;
        }
        return true;
    }

    bool Missing(const std::filesystem::path &path)
    {
        std::error_code error;
        return std::filesystem::symlink_status(path, error).type() == std::filesystem::file_type::not_found &&
               (!error || error == std::errc::no_such_file_or_directory);
    }

    bool Regular(const std::filesystem::path &path, std::error_code &error)
    {
        const auto status = std::filesystem::symlink_status(path, error);
        return !error && std::filesystem::is_regular_file(status) &&
               std::filesystem::hard_link_count(path, error) == 1 && !error;
    }

    bool Matches(const std::filesystem::path &target, const PlayerSaveRevision *expected,
                 PlayerSaveFileSaveResult &result)
    {
        if (!expected) return true;
        if (Missing(target))
        {
            if (!expected->bytes) return true;
        }
        else
        {
            std::error_code error;
            const bool regular = Regular(target, error);
            if (!regular && error)
            {
                result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::FILE_OPEN_FAILED,
                                target, error, "Cannot check the current player save");
                return false;
            }
            if (expected->bytes && regular)
            {
                const auto read = ReadBounded(target);
                if (read.status == ReadStatus::SUCCESS && read.bytes == *expected->bytes) return true;
                if (read.status == ReadStatus::READ_FAILED || read.status == ReadStatus::OPEN_FAILED)
                {
                    result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::FILE_READ_FAILED,
                                    target, read.systemError, "Cannot verify the current player save");
                    return false;
                }
            }
        }
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::SAVE_CONFLICT,
                        target, {}, "Save changed outside this session. Keep the original and save a separate copy.");
        return false;
    }

    // Only a verified primary makes retirement safe. Preserve different bytes
    // under a fixed, create-only name. Never overwrite an earlier recovery copy.
    void Retire(const std::filesystem::path &path, PlayerSaveFileLoadResult &selected,
                PlayerSaveFileIssueCode failure)
    {
        if (Missing(path)) return;
        std::error_code error;
        if (Regular(path, error))
        {
            const auto read = ReadBounded(path);
            if (read.status == ReadStatus::SUCCESS)
            {
                bool safe = read.bytes == selected.SourceBytes();
                if (!safe)
                {
                    const auto retained = Sidecar(path, ".retained");
                    if (Missing(retained))
                        std::filesystem::copy_file(path, retained, std::filesystem::copy_options::none, error);
                    if (!error && Regular(retained, error))
                    {
                        const auto check = ReadBounded(retained);
                        safe = check.status == ReadStatus::SUCCESS && check.bytes == read.bytes;
                    }
                    if (safe)
                        selected.AddIssue(PlayerSaveFileIssueSeverity::WARNING,
                            PlayerSaveFileIssueCode::RECOVERY_RETAINED, retained, {},
                            "Preserved different recovery bytes in a separate file");
                }
                if (safe)
                {
                    RemoveArtifact(path, selected, failure, PlayerSaveFileIssueSeverity::WARNING,
                                   "Could not retire verified transaction file");
                    return;
                }
            }
        }
        selected.AddIssue(PlayerSaveFileIssueSeverity::WARNING, failure, path, error,
                          "Unresolved recovery file preserved. Move it to safety before saving.");
    }

    void CleanupTemporary(const std::filesystem::path &temporary, PlayerSaveFileSaveResult &result)
    {
        RemoveArtifact(temporary, result, PlayerSaveFileIssueCode::TEMP_REMOVE_FAILED,
                       PlayerSaveFileIssueSeverity::ERROR, "Could not clean temporary save");
    }
}

bool PlayerSaveFileSaveResult::IsSuccess() const
{
    return committed && std::none_of(issues.begin(), issues.end(), [](const auto &issue)
    { return issue.severity == PlayerSaveFileIssueSeverity::ERROR; });
}
bool PlayerSaveFileSaveResult::WasCommitted() const { return committed; }
const std::vector<PlayerSaveFileIssue> &PlayerSaveFileSaveResult::GetIssues() const { return issues; }
bool PlayerSaveFileSaveResult::Contains(PlayerSaveFileIssueCode code) const
{ return std::any_of(issues.begin(), issues.end(), [code](const auto &issue) { return issue.code == code; }); }
const PlayerSaveValidationReport &PlayerSaveFileSaveResult::GetValidationReport() const { return validationReport; }
void PlayerSaveFileSaveResult::AddIssue(PlayerSaveFileIssueSeverity severity, PlayerSaveFileIssueCode code,
    std::filesystem::path path, std::error_code systemError, std::string message)
{ issues.push_back({severity, code, std::move(path), systemError, std::move(message)}); }
void PlayerSaveFileSaveResult::SetCommitted() { committed = true; }
void PlayerSaveFileSaveResult::SetValidationReport(PlayerSaveValidationReport report) { validationReport = std::move(report); }

bool PlayerSaveFileLoadResult::IsSuccess() const
{
    return status == PlayerSaveFileLoadStatus::SUCCESS &&
        std::none_of(issues.begin(), issues.end(), [](const auto &issue)
        { return issue.severity == PlayerSaveFileIssueSeverity::ERROR; });
}
bool PlayerSaveFileLoadResult::IsNotFound() const { return status == PlayerSaveFileLoadStatus::NOT_FOUND; }
PlayerSaveFileLoadStatus PlayerSaveFileLoadResult::GetStatus() const { return status; }
const std::optional<PlayerSaveData> &PlayerSaveFileLoadResult::GetSaveData() const { return saveData; }
const std::vector<PlayerSaveFileIssue> &PlayerSaveFileLoadResult::GetIssues() const { return issues; }
bool PlayerSaveFileLoadResult::Contains(PlayerSaveFileIssueCode code) const
{ return std::any_of(issues.begin(), issues.end(), [code](const auto &issue) { return issue.code == code; }); }
const std::optional<PlayerSaveTextDecodeResult> &PlayerSaveFileLoadResult::GetDecodeResult() const { return decodeResult; }
void PlayerSaveFileLoadResult::AddIssue(PlayerSaveFileIssueSeverity severity, PlayerSaveFileIssueCode code,
    std::filesystem::path path, std::error_code systemError, std::string message)
{ issues.push_back({severity, code, std::move(path), systemError, std::move(message)}); }
void PlayerSaveFileLoadResult::SetNotFound() { status = PlayerSaveFileLoadStatus::NOT_FOUND; saveData.reset(); }
void PlayerSaveFileLoadResult::SetFailure() { status = PlayerSaveFileLoadStatus::FAILURE; saveData.reset(); }
void PlayerSaveFileLoadResult::SetDecodeFailure(PlayerSaveTextDecodeResult decoded)
{ status = PlayerSaveFileLoadStatus::FAILURE; saveData.reset(); decodeResult = std::move(decoded); }
void PlayerSaveFileLoadResult::SetLoaded(PlayerSaveData data, PlayerSaveTextDecodeResult decoded,
                                         std::string bytes)
{
    status = PlayerSaveFileLoadStatus::SUCCESS;
    saveData = std::move(data);
    decodeResult = std::move(decoded);
    sourceBytes = std::move(bytes);
}

PlayerSaveFileSaveResult PlayerSaveFileStore::Save(
    const std::filesystem::path &targetPath, const PlayerSaveData &saveData, PlayerSaveRevision *expected)
{
    PlayerSaveFileSaveResult result;
    if (!ValidPath(targetPath, result)) return result;

    std::string encoded;
    PlayerSaveValidationReport validation;
    if (!PlayerSaveTextCodec::TryEncode(saveData, encoded, validation))
    {
        result.SetValidationReport(std::move(validation));
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::ENCODE_FAILED,
                        targetPath, {}, "Player save data could not be encoded");
        return result;
    }
    if (encoded.size() > MAX_PLAYER_SAVE_TEXT_BYTES)
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::ENCODED_TEXT_TOO_LARGE,
                        targetPath, {}, "Encoded player save exceeds file limit");
        return result;
    }

    const auto parent = targetPath.parent_path();
    if (!parent.empty())
    {
        std::error_code error;
        std::filesystem::create_directories(parent, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::CREATE_DIRECTORY_FAILED,
                            parent, error, "Could not create save parent directory");
            return result;
        }
    }
    if (!Matches(targetPath, expected, result)) return result;

    const auto temporary = Sidecar(targetPath, ".tmp");
    const auto backup = Sidecar(targetPath, ".bak");
    // An interrupted or externally created file belongs to recovery, never
    // to this new write. Only the load path selects or retires candidates.
    if (!Missing(temporary) || !Missing(backup))
    {
        const bool hasTemp = !Missing(temporary);
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR,
                        hasTemp ? PlayerSaveFileIssueCode::TEMP_REMOVE_FAILED
                                : PlayerSaveFileIssueCode::STALE_BACKUP_CLEANUP_FAILED,
                        hasTemp ? temporary : backup, {}, "Unresolved recovery file blocks a new save");
        return result;
    }
    if (!expected && !Missing(targetPath) && !Inspect(targetPath).IsSuccess())
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::RECOVERY_REQUIRED,
                        targetPath, {}, "Cannot replace an unreadable player save");
        return result;
    }

    std::ofstream output(temporary, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!output.is_open())
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TEMP_OPEN_FAILED,
                        temporary, std::make_error_code(std::errc::io_error), "Could not open temporary save");
        return result;
    }
#ifdef GAMEENGINE_PLAYER_SAVE_CRASH_TEST
    const auto half = encoded.size() / 2;
    output.write(encoded.data(), static_cast<std::streamsize>(half));
    output.flush();
    PlayerSaveTestBoundary("partial");
    output.write(encoded.data() + half, static_cast<std::streamsize>(encoded.size() - half));
#else
    output.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
#endif
    if (!output)
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TEMP_WRITE_FAILED,
                        temporary, std::make_error_code(std::errc::io_error), "Could not write complete temporary save");
        output.close(); CleanupTemporary(temporary, result); return result;
    }
    output.flush();
    if (!output)
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TEMP_FLUSH_FAILED,
                        temporary, std::make_error_code(std::errc::io_error), "Could not flush temporary save");
        output.close(); CleanupTemporary(temporary, result); return result;
    }
    output.close();
    if (output.fail())
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TEMP_CLOSE_FAILED,
                        temporary, std::make_error_code(std::errc::io_error), "Could not close temporary save");
        CleanupTemporary(temporary, result); return result;
    }

#ifdef GAMEENGINE_PLAYER_SAVE_CRASH_TEST
    PlayerSaveTestBoundary("closed");
#endif
    const ReadResult verification = ReadBounded(temporary);
    if (verification.status != ReadStatus::SUCCESS)
    {
        const auto code = verification.status == ReadStatus::OPEN_FAILED ?
            PlayerSaveFileIssueCode::TEMP_VERIFY_OPEN_FAILED : PlayerSaveFileIssueCode::TEMP_VERIFY_READ_FAILED;
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, code, temporary, verification.systemError,
                        "Could not verify temporary save");
        CleanupTemporary(temporary, result); return result;
    }
    if (verification.bytes != encoded)
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TEMP_VERIFY_MISMATCH,
                        temporary, {}, "Temporary save bytes did not match encoded text");
        CleanupTemporary(temporary, result); return result;
    }

    std::error_code error;
    const bool hadTarget = Exists(targetPath, error);
    if (error)
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::INVALID_PATH,
                        targetPath, error, "Could not inspect target before replacement");
        CleanupTemporary(temporary, result);
        return result;
    }
    if (!Matches(targetPath, expected, result))
    {
        CleanupTemporary(temporary, result);
        return result;
    }
    if (hadTarget)
    {
        if (!Missing(backup))
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::BACKUP_REMOVE_FAILED,
                            backup, {}, "A backup appeared during the save");
            CleanupTemporary(temporary, result);
            return result;
        }
        std::filesystem::rename(targetPath, backup, error);
        if (error)
        {
            result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TARGET_TO_BACKUP_FAILED,
                            targetPath, error, "Could not move committed save to backup");
            CleanupTemporary(temporary, result); return result;
        }
#ifdef GAMEENGINE_PLAYER_SAVE_CRASH_TEST
        PlayerSaveTestBoundary("backup");
#endif
    }
    std::filesystem::rename(temporary, targetPath, error);
    if (error)
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::TEMP_TO_TARGET_FAILED,
                        temporary, error, "Could not commit temporary save");
        if (hadTarget)
        {
            std::error_code rollbackError;
            std::filesystem::rename(backup, targetPath, rollbackError);
            if (rollbackError)
            {
                result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::ROLLBACK_FAILED,
                                backup, rollbackError, "Could not restore previous committed save. Both files retained.");
                return result;
            }
        }
        CleanupTemporary(temporary, result); return result;
    }
#ifdef GAMEENGINE_PLAYER_SAVE_CRASH_TEST
    PlayerSaveTestBoundary("promoted");
#endif
    result.SetCommitted();
    if (expected) expected->bytes = std::move(encoded);
#ifdef GAMEENGINE_PLAYER_SAVE_CRASH_TEST
    PlayerSaveTestBoundary("cleanup");
#endif
    if (hadTarget)
        RemoveArtifact(backup, result, PlayerSaveFileIssueCode::BACKUP_REMOVE_FAILED,
                       PlayerSaveFileIssueSeverity::WARNING, "Committed save but could not remove backup");
    return result;
}

PlayerSaveFileLoadResult PlayerSaveFileStore::Inspect(const std::filesystem::path &targetPath)
{
    PlayerSaveFileLoadResult result;
    if (!ValidPath(targetPath, result)) return result;
    std::error_code error;
    if (Missing(targetPath))
    {
        result.SetNotFound();
        result.AddIssue(PlayerSaveFileIssueSeverity::WARNING, PlayerSaveFileIssueCode::FILE_NOT_FOUND,
                        targetPath, {}, "Player save file was not found");
        return result;
    }
    if (!Regular(targetPath, error))
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::FILE_OPEN_FAILED,
                        targetPath, error, "Player save must be a readable regular file without aliases");
        return result;
    }
    auto read = ReadBounded(targetPath);
    if (read.status != ReadStatus::SUCCESS)
    {
        const auto code = read.status == ReadStatus::OPEN_FAILED ? PlayerSaveFileIssueCode::FILE_OPEN_FAILED :
            read.status == ReadStatus::TOO_LARGE ? PlayerSaveFileIssueCode::FILE_TOO_LARGE :
            PlayerSaveFileIssueCode::FILE_READ_FAILED;
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, code, targetPath, read.systemError,
                        "Could not read bounded player save file");
        return result;
    }
    PlayerSaveTextDecodeResult decoded = PlayerSaveTextCodec::Decode(read.bytes);
    if (!decoded.IsSuccess())
    {
        result.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::DECODE_FAILED,
                        targetPath, {}, "Player save file text could not be decoded");
        result.SetDecodeFailure(std::move(decoded));
        return result;
    }
    PlayerSaveData save = *decoded.GetSaveData();
    result.SetLoaded(std::move(save), std::move(decoded), std::move(read.bytes));
    return result;
}

PlayerSaveFileLoadResult PlayerSaveFileStore::Select(const std::filesystem::path &target)
{
    auto primary = Inspect(target);
    if (primary.IsSuccess()) return primary;
    const auto backup = Sidecar(target, ".bak");
    const auto temporary = Sidecar(target, ".tmp");
    auto previous = Inspect(backup);
    auto interrupted = Inspect(temporary);
    if (primary.IsNotFound() && previous.IsSuccess())
    {
        previous.SelectBackup();
        return previous;
    }
    if (primary.IsNotFound() && previous.IsNotFound() && interrupted.IsNotFound() &&
        Missing(Sidecar(target, ".look")) && Missing(Sidecar(target, ".look.pending")) &&
        Missing(Sidecar(temporary, ".retained")) && Missing(Sidecar(backup, ".retained")))
        return primary;

    // A failed primary, bad backup or uncommitted first checkpoint must
    // never be treated as permission to start a new character.
    primary.SetFailure();
    primary.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::RECOVERY_REQUIRED,
        target, {}, previous.IsSuccess() ? "Backup decodes. Use --recover-copy with the .bak file and a new --save path." :
        interrupted.IsSuccess() ? "Interrupted save decodes. Use --recover-copy with the .tmp file and a new --save path." :
        "No usable committed save. Preserve the entire folder and choose another save path.");
    return primary;
}

bool PlayerSaveFileStore::FinishLoad(const std::filesystem::path &target, PlayerSaveFileLoadResult &selected)
{
    if (!selected.IsSuccess()) return false;
    const auto backup = Sidecar(target, ".bak");
    const auto temporary = Sidecar(target, ".tmp");
    // World stages reconstruction between Select and FinishLoad. Recheck the
    // selected bytes even when no transaction sidecars exist. A changed backup
    // must not be promoted merely because it was valid during selection.
    if (selected.FromBackup())
    {
        const auto check = Inspect(backup);
        if (!check.IsSuccess() || check.SourceBytes() != selected.SourceBytes())
        {
            selected.SetFailure();
            selected.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::SAVE_CONFLICT,
                              backup, {}, "Selected backup changed before recovery. All candidates retained.");
            return false;
        }
    }
    std::error_code error;
    if (selected.FromBackup() &&
        !std::filesystem::copy_file(backup, target, std::filesystem::copy_options::none, error))
    {
        selected.SetFailure();
        selected.AddIssue(PlayerSaveFileIssueSeverity::ERROR, PlayerSaveFileIssueCode::RECOVERY_BACKUP_RESTORE_FAILED,
                          backup, error, "Could not create primary. All recovery candidates retained.");
        return false;
    }
    const auto check = Inspect(target);
    if (!check.IsSuccess() || check.SourceBytes() != selected.SourceBytes())
    {
        selected.SetFailure();
        selected.AddIssue(PlayerSaveFileIssueSeverity::ERROR,
                          selected.FromBackup() ? PlayerSaveFileIssueCode::RECOVERY_BACKUP_RESTORE_FAILED
                                                : PlayerSaveFileIssueCode::SAVE_CONFLICT,
                          target, {}, "Primary verification failed. All recovery candidates retained.");
        return false;
    }
    Retire(temporary, selected, PlayerSaveFileIssueCode::STALE_TEMP_CLEANUP_FAILED);
    Retire(backup, selected, PlayerSaveFileIssueCode::STALE_BACKUP_CLEANUP_FAILED);
    return true;
}

PlayerSaveFileLoadResult PlayerSaveFileStore::Load(const std::filesystem::path &target)
{
    auto result = Select(target);
    if (result.IsSuccess()) FinishLoad(target, result);
    return result;
}
