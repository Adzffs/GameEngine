#include "TestSupport.h"

#include "../src/Persistence/PlayerSaveFileStore.h"
#include "../src/Persistence/PlayerSaveState.h"
#include "../src/Persistence/PlayerSaveTextCodec.h"
#include "../src/Player/Player.h"
#include "../src/StatusEffect/StatusEffectDefinition.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace
{
    class TemporaryDirectory
    {
    public:
        TemporaryDirectory()
        {
            static std::atomic<unsigned long long> counter{0};
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            path = std::filesystem::temp_directory_path() /
                ("gameengine_player_save_store_" + std::to_string(stamp) + "_" +
                 std::to_string(counter.fetch_add(1)));
            std::error_code error;
            std::filesystem::remove_all(path, error);
            std::filesystem::create_directories(path);
        }

        ~TemporaryDirectory()
        {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }

        const std::filesystem::path &GetPath() const { return path; }

    private:
        std::filesystem::path path;
    };

    class CurrentPathGuard
    {
    public:
        explicit CurrentPathGuard(const std::filesystem::path &path)
            : previous(std::filesystem::current_path())
        { std::filesystem::current_path(path); }
        ~CurrentPathGuard()
        {
            std::error_code error;
            std::filesystem::current_path(previous, error);
        }
    private:
        std::filesystem::path previous;
    };

    PlayerSaveData ValidSave()
    {
        Player player(1, PlayerInitializationMode::EMPTY);
        PlayerSaveData save = PlayerSaveState::Capture(player);
        save.positionX = -12;
        save.positionY = 34;
        save.currentHealth = 73;
        save.inventorySlots[0] = {ItemType::COINS, 900};
        save.inventorySlots[7] = {ItemType::BRONZE_AXE, 1};
        save.skills[0].xp = 100;
        save.skills[2].xp = 1200;
        save.equipment[3].itemType = ItemType::BRONZE_SWORD;
        save.equipment[4].itemType = ItemType::WOODEN_SHIELD;
        return save;
    }

    std::string Encode(const PlayerSaveData &save)
    {
        std::string text;
        PlayerSaveValidationReport report;
        PlayerSaveTextCodec::TryEncode(save, text, report);
        return text;
    }

    void WriteBytes(const std::filesystem::path &path, const std::string &bytes)
    {
        std::ofstream output(path, std::ios::binary | std::ios::out | std::ios::trunc);
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }

    std::string ReadBytes(const std::filesystem::path &path)
    {
        std::ifstream input(path, std::ios::binary | std::ios::in);
        return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }

    bool SameEntries(const std::vector<SavedBankEntry> &left,
                     const std::vector<SavedBankEntry> &right)
    {
        return std::equal(left.begin(), left.end(), right.begin(), right.end(),
            [](const SavedBankEntry &a, const SavedBankEntry &b)
            { return a.itemType == b.itemType && a.quantity == b.quantity; });
    }

    bool SameSave(const PlayerSaveData &left, const PlayerSaveData &right)
    {
        if (left.version != right.version || left.positionX != right.positionX ||
            left.positionY != right.positionY || left.currentHealth != right.currentHealth ||
            left.skills.size() != right.skills.size() || left.equipment.size() != right.equipment.size() ||
            left.tutorialStep != right.tutorialStep || left.tutorialSkipped != right.tutorialSkipped ||
            left.introductoryEncounterHealth != right.introductoryEncounterHealth ||
            left.combatStyle != right.combatStyle || !SameEntries(left.bank, right.bank) ||
            !std::is_permutation(left.knownRecipes.begin(), left.knownRecipes.end(),
                                 right.knownRecipes.begin(), right.knownRecipes.end()) ||
            !std::is_permutation(left.quests.begin(), left.quests.end(), right.quests.begin(), right.quests.end(),
                [](const SavedQuestRecord &a, const SavedQuestRecord &b)
                { return a.id == b.id && a.state == b.state && a.progress == b.progress; })) return false;
        const auto &a = left.recoveryPile;
        const auto &b = right.recoveryPile;
        if (a.active != b.active || a.positionX != b.positionX || a.positionY != b.positionY ||
            a.remainingTicks != b.remainingTicks || !SameEntries(a.items, b.items)) return false;
        for (std::size_t i = 0; i < left.inventorySlots.size(); ++i)
            if (left.inventorySlots[i].itemType != right.inventorySlots[i].itemType ||
                left.inventorySlots[i].quantity != right.inventorySlots[i].quantity) return false;
        for (std::size_t i = 0; i < left.skills.size(); ++i)
            if (left.skills[i].skillType != right.skills[i].skillType || left.skills[i].xp != right.skills[i].xp) return false;
        for (std::size_t i = 0; i < left.equipment.size(); ++i)
            if (left.equipment[i].slotType != right.equipment[i].slotType ||
                left.equipment[i].itemType != right.equipment[i].itemType) return false;
        return true;
    }

    void ExpectEncodeFailurePreserves(TestContext &test, const std::filesystem::path &target,
                                      const PlayerSaveData &invalid, const std::string &name)
    {
        const std::string before = ReadBytes(target);
        const auto result = PlayerSaveFileStore::Save(target, invalid);
        test.Expect(!result.IsSuccess() && result.Contains(PlayerSaveFileIssueCode::ENCODE_FAILED), name + " rejects");
        test.ExpectEqual(ReadBytes(target), before, name + " preserves existing target");
    }
}

int main()
{
    TestContext test;
    TemporaryDirectory fixture;
    const auto root = fixture.GetPath();
    const auto target = root / "nested" / "player.save";
    const auto temporary = std::filesystem::path(target.string() + ".tmp");
    const auto backup = std::filesystem::path(target.string() + ".bak");
    const PlayerSaveData original = ValidSave();
    const std::string canonical = Encode(original);

    auto saveResult = PlayerSaveFileStore::Save(target, original);
    test.Expect(saveResult.IsSuccess() && saveResult.WasCommitted(), "valid save commits");
    test.Expect(std::filesystem::is_directory(target.parent_path()), "nested parent directories created");
    test.ExpectEqual(ReadBytes(target), canonical, "target contains exact canonical bytes");
    test.Expect(canonical.back() == '\n' && canonical.find('\r') == std::string::npos, "stored canonical bytes retain LF and final newline");
    test.Expect(!std::filesystem::exists(temporary) && !std::filesystem::exists(backup), "successful first save leaves no sidecars");
    test.Expect(canonical.find("entity") == std::string::npos, "runtime entity ID absent from file");

    PlayerSaveData replacement = original;
    replacement.positionX = 77;
    replacement.inventorySlots[0].quantity = 901;
    const std::string replacementText = Encode(replacement);
    saveResult = PlayerSaveFileStore::Save(target, replacement);
    test.Expect(saveResult.IsSuccess(), "repeated save replaces target");
    test.ExpectEqual(ReadBytes(target), replacementText, "previous contents replaced");
    test.Expect(!std::filesystem::exists(temporary) && !std::filesystem::exists(backup), "replacement cleans sidecars");
    test.Expect(PlayerSaveFileStore::Save(target, replacement).IsSuccess() && ReadBytes(target) == replacementText,
                "identical repeated save remains byte-identical");

    PlayerSaveData invalid = original; invalid.version = 1;
    ExpectEncodeFailurePreserves(test, target, invalid, "unsupported version");
    invalid = original; invalid.currentHealth = 0;
    ExpectEncodeFailurePreserves(test, target, invalid, "invalid health");
    invalid = original; invalid.inventorySlots[0] = {ItemType::NONE, 1};
    ExpectEncodeFailurePreserves(test, target, invalid, "invalid inventory");
    invalid = original; invalid.skills.pop_back();
    ExpectEncodeFailurePreserves(test, target, invalid, "invalid skills");
    invalid = original; invalid.equipment[0].itemType = ItemType::BRONZE_SWORD;
    ExpectEncodeFailurePreserves(test, target, invalid, "invalid equipment");
    const auto absentParent = root / "must_not_exist" / "player.save";
    invalid = original; invalid.currentHealth = 0;
    test.Expect(!PlayerSaveFileStore::Save(absentParent, invalid).IsSuccess(), "invalid save to absent parent fails");
    test.Expect(!std::filesystem::exists(absentParent.parent_path()), "encoding failure creates no parent directory");

    test.Expect(PlayerSaveFileStore::Save({}, original).Contains(PlayerSaveFileIssueCode::INVALID_PATH), "empty path rejects");
    test.Expect(PlayerSaveFileStore::Save(".", original).Contains(PlayerSaveFileIssueCode::INVALID_PATH), "dot filename rejects");
    test.Expect(PlayerSaveFileStore::Save("..", original).Contains(PlayerSaveFileIssueCode::INVALID_PATH), "dot-dot filename rejects");
    test.Expect(PlayerSaveFileStore::Save(root / "trailing" / "", original).Contains(PlayerSaveFileIssueCode::INVALID_PATH),
                "path with trailing separator rejects");
    test.Expect(PlayerSaveFileStore::Save(root.root_path(), original).Contains(PlayerSaveFileIssueCode::INVALID_PATH),
                "root-only path rejects");
    const auto parentFile = root / "parent-file"; WriteBytes(parentFile, "x");
    test.Expect(PlayerSaveFileStore::Save(parentFile / "player.save", original).Contains(PlayerSaveFileIssueCode::PARENT_PATH_IS_NOT_DIRECTORY),
                "parent path that is a file rejects");
    const auto directoryTarget = root / "directory-target"; std::filesystem::create_directory(directoryTarget);
    test.Expect(PlayerSaveFileStore::Save(directoryTarget, original).Contains(PlayerSaveFileIssueCode::TARGET_IS_DIRECTORY),
                "directory target rejects");

    PlayerSaveFileSaveResult relativeResult;
    {
        CurrentPathGuard currentPath(root);
        relativeResult = PlayerSaveFileStore::Save("relative.save", original);
    }
    test.Expect(relativeResult.IsSuccess() && std::filesystem::exists(root / "relative.save"), "relative filename works in caller-selected directory");

    const auto suffixTarget = root / "already.tmp";
    test.Expect(PlayerSaveFileStore::Save(suffixTarget, original).IsSuccess(), "target already ending tmp uses appended tmp sidecar deterministically");
    test.Expect(!std::filesystem::exists(std::filesystem::path(suffixTarget.string() + ".tmp")), "appended temporary sidecar is cleaned");

    WriteBytes(temporary, "sidecar-before-invalid"); WriteBytes(backup, "backup-before-invalid");
    invalid = original; invalid.currentHealth = 0;
    const auto invalidWithSidecars = PlayerSaveFileStore::Save(target, invalid);
    test.Expect(!invalidWithSidecars.IsSuccess() && ReadBytes(temporary) == "sidecar-before-invalid" &&
                ReadBytes(backup) == "backup-before-invalid", "encoding failure leaves transaction sidecars byte-identical");
    std::filesystem::remove(temporary); std::filesystem::remove(backup);

    WriteBytes(temporary, "stale");
    test.Expect(!PlayerSaveFileStore::Save(target, original).IsSuccess() && ReadBytes(temporary) == "stale" &&
                ReadBytes(target) == replacementText, "uninspected temporary file blocks direct replacement");
    std::filesystem::remove(temporary);
    test.Expect(PlayerSaveFileStore::Save(target, original).IsSuccess(), "save succeeds once the obstacle is cleared");
    std::filesystem::create_directories(temporary / "child");
    WriteBytes(temporary / "child" / "block", "x");
    const std::string beforeTempFailure = ReadBytes(target);
    auto tempFailure = PlayerSaveFileStore::Save(target, replacement);
    test.Expect(!tempFailure.IsSuccess() && tempFailure.Contains(PlayerSaveFileIssueCode::TEMP_REMOVE_FAILED),
                "non-removable temporary path fails safely");
    test.ExpectEqual(ReadBytes(target), beforeTempFailure, "temporary preparation failure preserves target");
    std::filesystem::remove_all(temporary);

    for (bool nonempty : {false, true})
    {
        std::filesystem::create_directories(temporary);
        if (nonempty) WriteBytes(temporary / "block", "x");
        const std::string authoritative = ReadBytes(target);
        const auto directoryResult = PlayerSaveFileStore::Save(target, replacement);
        test.Expect(!directoryResult.IsSuccess() && directoryResult.Contains(PlayerSaveFileIssueCode::TEMP_REMOVE_FAILED),
                    std::string(nonempty ? "nonempty" : "empty") + " temporary directory rejects Save");
        test.Expect(std::filesystem::is_directory(temporary), "temporary sidecar directory is never deleted");
        test.ExpectEqual(ReadBytes(target), authoritative, "temporary sidecar directory preserves target");
        std::filesystem::remove_all(temporary);
    }

    for (bool nonempty : {false, true})
    {
        std::filesystem::create_directories(backup);
        if (nonempty) WriteBytes(backup / "block", "x");
        const std::string authoritative = ReadBytes(target);
        const auto directoryResult = PlayerSaveFileStore::Save(target, replacement);
        test.Expect(!directoryResult.IsSuccess() && directoryResult.Contains(PlayerSaveFileIssueCode::STALE_BACKUP_CLEANUP_FAILED),
                    std::string(nonempty ? "nonempty" : "empty") + " backup directory rejects Save");
        test.Expect(std::filesystem::is_directory(backup), "backup sidecar directory is never deleted");
        test.ExpectEqual(ReadBytes(target), authoritative, "backup sidecar directory preserves target");
        test.Expect(!std::filesystem::exists(temporary), "stale backup failure occurs before temporary writing");
        std::filesystem::remove_all(backup);
    }

    auto loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && loadResult.GetSaveData().has_value(), "valid file loads");
    test.Expect(loadResult.GetSaveData() && SameSave(*loadResult.GetSaveData(), original), "loaded persistent fields match exactly");
    for (const auto &sidecar : {temporary, backup})
    {
        std::filesystem::create_directory(sidecar);
        loadResult = PlayerSaveFileStore::Load(target);
        const auto expectedCode = sidecar == temporary ? PlayerSaveFileIssueCode::STALE_TEMP_CLEANUP_FAILED :
                                                        PlayerSaveFileIssueCode::STALE_BACKUP_CLEANUP_FAILED;
        test.Expect(loadResult.IsSuccess() && loadResult.Contains(expectedCode), "Load retains target with sidecar-directory warning");
        test.Expect(std::filesystem::is_directory(sidecar), "Load never deletes empty sidecar directory");
        std::filesystem::remove(sidecar);
    }
    const auto missing = root / "missing" / "player.save";
    loadResult = PlayerSaveFileStore::Load(missing);
    test.Expect(loadResult.IsNotFound() && loadResult.Contains(PlayerSaveFileIssueCode::FILE_NOT_FOUND), "missing load is distinct NOT_FOUND");
    test.Expect(!std::filesystem::exists(missing.parent_path()), "missing load creates no directories");
    const auto corrupt = root / "corrupt.save"; WriteBytes(corrupt, "");
    loadResult = PlayerSaveFileStore::Load(corrupt);
    test.Expect(!loadResult.IsSuccess() && !loadResult.IsNotFound() && loadResult.Contains(PlayerSaveFileIssueCode::DECODE_FAILED), "empty file fails decoding");
    test.Expect(loadResult.GetDecodeResult().has_value() && !loadResult.GetSaveData().has_value(), "corrupt load retains codec result and no save");
    WriteBytes(corrupt, "not-a-save\n");
    test.Expect(PlayerSaveFileStore::Load(corrupt).Contains(PlayerSaveFileIssueCode::DECODE_FAILED), "corrupt file fails");
    WriteBytes(corrupt, std::string(MAX_PLAYER_SAVE_TEXT_BYTES + 1, 'x'));
    test.Expect(PlayerSaveFileStore::Load(corrupt).Contains(PlayerSaveFileIssueCode::FILE_TOO_LARGE), "file one byte over limit rejects in reader");
    WriteBytes(corrupt, std::string(MAX_PLAYER_SAVE_TEXT_BYTES, 'x'));
    loadResult = PlayerSaveFileStore::Load(corrupt);
    test.Expect(!loadResult.Contains(PlayerSaveFileIssueCode::FILE_TOO_LARGE) && loadResult.Contains(PlayerSaveFileIssueCode::DECODE_FAILED),
                "file exactly at limit reaches decoder");
    WriteBytes(corrupt, canonical.substr(0, 20) + std::string(1, '\0') + canonical.substr(21));
    loadResult = PlayerSaveFileStore::Load(corrupt);
    test.Expect(loadResult.Contains(PlayerSaveFileIssueCode::DECODE_FAILED) &&
                loadResult.GetDecodeResult()->Contains(PlayerSaveTextIssueCode::EMBEDDED_NULL), "embedded NUL reaches codec");
    WriteBytes(corrupt, std::string(4095, 'x') + "\nmore");
    test.Expect(PlayerSaveFileStore::Load(corrupt).Contains(PlayerSaveFileIssueCode::DECODE_FAILED), "chunk-boundary bytes read completely into decoder");

    std::string crlf; for (char value : canonical) { if (value == '\n') crlf.push_back('\r'); crlf.push_back(value); }
    WriteBytes(corrupt, crlf);
    test.Expect(PlayerSaveFileStore::Load(corrupt).IsSuccess(), "CRLF valid file loads");
    WriteBytes(corrupt, canonical.substr(0, canonical.size() - 1));
    test.Expect(PlayerSaveFileStore::Load(corrupt).IsSuccess(), "valid file without final newline loads");
    std::string unsupportedVersion = canonical;
    const std::string currentVersion =
        "version=" + std::to_string(CURRENT_PLAYER_SAVE_VERSION);
    const std::size_t versionPosition = unsupportedVersion.find(currentVersion);
    test.Expect(versionPosition != std::string::npos,
                "unsupported-version fixture finds canonical version record");
    if (versionPosition != std::string::npos)
        unsupportedVersion.replace(versionPosition, currentVersion.size(),
            "version=" + std::to_string(CURRENT_PLAYER_SAVE_VERSION + 1));
    WriteBytes(corrupt, unsupportedVersion);
    test.Expect(PlayerSaveFileStore::Load(corrupt).Contains(PlayerSaveFileIssueCode::DECODE_FAILED), "unsupported file version fails through codec");

    // A validated primary wins. Distinct alternatives remain available for explicit copies.
    const auto retainedTemp = std::filesystem::path(temporary.string() + ".retained");
    const auto retainedBackup = std::filesystem::path(backup.string() + ".retained");
    WriteBytes(target, canonical); WriteBytes(temporary, replacementText);
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && SameSave(*loadResult.GetSaveData(), original) && !std::filesystem::exists(temporary),
                "target alone remains authoritative over stale temporary");
    WriteBytes(backup, replacementText);
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && SameSave(*loadResult.GetSaveData(), original) && !std::filesystem::exists(backup),
                "target alone remains authoritative over stale backup");
    test.Expect(ReadBytes(retainedTemp) == replacementText && ReadBytes(retainedBackup) == replacementText,
                "alternative recovery bytes survive primary validation");
    WriteBytes(target, canonical); WriteBytes(temporary, "stale-temp"); WriteBytes(backup, replacementText);
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && SameSave(*loadResult.GetSaveData(), original), "existing target remains authoritative over sidecars");
    test.Expect(loadResult.Contains(PlayerSaveFileIssueCode::STALE_TEMP_CLEANUP_FAILED) &&
                ReadBytes(temporary) == "stale-temp" && ReadBytes(retainedTemp) == replacementText &&
                !std::filesystem::exists(backup), "retained name collision preserves both distinct alternatives");
    test.Expect(!PlayerSaveFileStore::Save(target, replacement).IsSuccess() && ReadBytes(target) == canonical &&
                ReadBytes(temporary) == "stale-temp", "a new save cannot consume an unresolved sidecar");
    WriteBytes(target, "corrupt"); WriteBytes(backup, canonical);
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.Contains(PlayerSaveFileIssueCode::DECODE_FAILED), "corrupt existing target does not fall back to backup");
    test.ExpectEqual(ReadBytes(backup), canonical, "failed load preserves the committed backup for recovery");

    const std::array<std::string, 3> unreadableSaves{
        "not-a-player-save\n",
        canonical.substr(0, canonical.size() / 2),
        std::string(MAX_PLAYER_SAVE_TEXT_BYTES + 1, 'x')};
    for (const auto &invalidBytes : unreadableSaves)
    {
        WriteBytes(target, invalidBytes);
        WriteBytes(backup, canonical);
        WriteBytes(temporary, replacementText);
        loadResult = PlayerSaveFileStore::Load(target);
        test.Expect(!loadResult.IsSuccess() && !loadResult.IsNotFound(),
                    "invalid primary reports failure without selecting a different save");
        test.ExpectEqual(ReadBytes(target), invalidBytes,
                         "failed load leaves the primary byte-identical");
        test.ExpectEqual(ReadBytes(backup), canonical,
                         "failed load leaves the backup byte-identical");
        test.ExpectEqual(ReadBytes(temporary), replacementText,
                         "failed load leaves the temporary byte-identical");
    }

    std::filesystem::remove(target); WriteBytes(backup, canonical);
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && std::filesystem::exists(target) && !std::filesystem::exists(backup), "backup alone restores and loads target");
    std::filesystem::remove(target); WriteBytes(backup, canonical); WriteBytes(temporary, replacementText);
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && SameSave(*loadResult.GetSaveData(), original), "backup wins over temporary during recovery");
    test.Expect(!std::filesystem::exists(temporary) && !std::filesystem::exists(backup), "backup recovery consumes sidecars");

    test.Expect(ReadBytes(retainedTemp) == replacementText && ReadBytes(target) == canonical,
                "verified backup restored before retiring the distinct interrupted write");
    std::filesystem::remove(target);
    std::filesystem::remove(retainedTemp);
    std::filesystem::remove(retainedBackup);
    for (const auto &bad : {std::string{}, std::string{"not-a-valid-player-backup"}, unsupportedVersion,
                           canonical.substr(0, 20), std::string(MAX_PLAYER_SAVE_TEXT_BYTES + 1, 'x')})
    {
        WriteBytes(backup, bad);
        WriteBytes(temporary, replacementText);
        for (int reopen = 0; reopen < 2; ++reopen)
        {
            const auto rejected = PlayerSaveFileStore::Load(target);
            test.Expect(!rejected.IsSuccess() && !rejected.IsNotFound() &&
                        rejected.Contains(PlayerSaveFileIssueCode::RECOVERY_REQUIRED) &&
                        !std::filesystem::exists(target) && ReadBytes(temporary) == replacementText &&
                        std::filesystem::exists(backup) && ReadBytes(backup) == bad,
                        "bad backup cannot replace or erase the only usable temporary save");
        }
        test.Expect(!PlayerSaveFileStore::Save(target, original).IsSuccess() &&
                    !std::filesystem::exists(target) && ReadBytes(temporary) == replacementText &&
                    ReadBytes(backup) == bad, "direct save cannot bypass recovery");
    }
    std::filesystem::remove(backup);
    for (const auto &candidate : {replacementText, std::string{"invalid"}})
    {
        WriteBytes(temporary, candidate);
        loadResult = PlayerSaveFileStore::Load(target);
        test.Expect(loadResult.Contains(PlayerSaveFileIssueCode::RECOVERY_REQUIRED) &&
                    !loadResult.IsNotFound() && !std::filesystem::exists(target) &&
                    ReadBytes(temporary) == candidate, "a lone interrupted save requires an explicit choice");
    }
    std::filesystem::remove(temporary);
    test.Expect(PlayerSaveFileStore::Save(target, original).IsSuccess(), "fresh slot works after manual recovery");

    // A non-empty backup directory induces a portable cleanup warning on load.
    std::filesystem::create_directories(backup / "child"); WriteBytes(backup / "child" / "block", "x");
    loadResult = PlayerSaveFileStore::Load(target);
    test.Expect(loadResult.IsSuccess() && loadResult.Contains(PlayerSaveFileIssueCode::STALE_BACKUP_CLEANUP_FAILED),
                "load success may retain machine-readable cleanup warning");
    test.Expect(!loadResult.GetIssues().empty() && loadResult.GetIssues().front().severity == PlayerSaveFileIssueSeverity::WARNING,
                "cleanup warning does not erase loaded state");
    std::filesystem::remove_all(backup);

    std::filesystem::create_directories(backup / "child"); WriteBytes(backup / "child" / "block", "x");
    const std::string beforeReplacementFailure = ReadBytes(target);
    auto replacementFailure = PlayerSaveFileStore::Save(target, replacement);
    test.Expect(!replacementFailure.IsSuccess() && replacementFailure.Contains(PlayerSaveFileIssueCode::STALE_BACKUP_CLEANUP_FAILED),
                "portable stale-backup failure is structured before replacement");
    test.ExpectEqual(ReadBytes(target), beforeReplacementFailure, "replacement-stage failure preserves authoritative target");
    test.Expect(!std::filesystem::exists(temporary), "replacement-stage failure cleans temporary file");
    std::filesystem::remove_all(backup);

    std::filesystem::remove(target);
    WriteBytes(temporary, "invalid");
    test.Expect(!PlayerSaveFileStore::Save(target, original).IsSuccess() &&
                ReadBytes(temporary) == "invalid" && !std::filesystem::exists(target),
                "a new save cannot silently discard an invalid interrupted first save");
    std::filesystem::remove(temporary);

    Player runtimePlayer(50, PlayerInitializationMode::EMPTY);
    runtimePlayer.GetPosition().SetPosition(19, -8);
    auto runtimeSlots = runtimePlayer.GetInventory().GetSlots();
    runtimeSlots[4].SetItem(ItemType::COINS, 12345);
    runtimePlayer.GetInventory().TryReplaceSlotsAtomically(runtimeSlots);
    runtimePlayer.GetSkills().AddXP(SkillType::ATTACK, 777);
    const PlayerSaveData captured = PlayerSaveState::Capture(runtimePlayer);
    const auto roundTripTarget = root / "round-trip.save";
    test.Expect(PlayerSaveFileStore::Save(roundTripTarget, captured).IsSuccess(), "Player capture saves to file");
    auto roundTripLoad = PlayerSaveFileStore::Load(roundTripTarget);
    PlayerSaveValidationReport restoreReport;
    auto restored = PlayerSaveState::TryCreatePlayer(999, *roundTripLoad.GetSaveData(), restoreReport);
    test.Expect(restored && restored->GetID() == 999, "loaded data reconstructs with separate runtime ID");
    test.Expect(restored && SameSave(PlayerSaveState::Capture(*restored), captured), "full stable Player file round-trip preserves persistent state");
    test.Expect(restored && restored->GetStatusEffectManager().GetActiveEffects().empty(), "status effects remain excluded");

    Player boosted(51, PlayerInitializationMode::EMPTY);
    const StatusEffectDefinition boost{StatusEffectType::MAX_HEALTH_BOOST, 10, StatusEffectModifiers{0,0,0,50}};
    boosted.GetStatusEffectManager().Apply(boost, 0); boosted.RefreshDerivedState(); boosted.Heal(50);
    const PlayerSaveData boostedCapture = PlayerSaveState::Capture(boosted);
    const auto boostedTarget = root / "boosted.save";
    PlayerSaveFileStore::Save(boostedTarget, boostedCapture);
    auto boostedLoad = PlayerSaveFileStore::Load(boostedTarget);
    test.Expect(ReadBytes(boostedTarget).find("current_health=150\n") != std::string::npos,
                "temporary over-maximum health is stored verbatim in canonical file");
    test.Expect(boostedLoad.IsSuccess() && boostedLoad.GetSaveData()->currentHealth == 150, "file load preserves temporary over-maximum captured health");
    auto normalized = PlayerSaveState::TryCreatePlayer(1000, *boostedLoad.GetSaveData(), restoreReport);
    test.Expect(normalized && normalized->GetCurrentHealth() == 100, "Player reconstruction normalizes temporary over-maximum health");
    test.Expect(ReadBytes(boostedTarget).find("current_health=150\n") != std::string::npos,
                "Load and reconstruction do not rewrite stored temporary health");

    // Exercise non-default v14 fields through the file store, independently of
    // the codec's own golden-text fixture and the World encounter lifecycle.
    PlayerSaveData progress = ValidSave();
    progress.tutorialStep = TutorialStep::SAFE_COMBAT;
    progress.introductoryEncounterHealth = 1;
    progress.combatStyle = CombatStyle::DEFENSIVE;
    progress.bank = {{ItemType::COINS, 42}};
    progress.knownRecipes.push_back(RecipeType::IRON_BAR);
    progress.recoveryPile = {true, 17, 9, 412,
        {{ItemType::COAL, 7}, {ItemType::BRONZE_AXE, 1}}};
    const auto gathering = std::find_if(progress.quests.begin(), progress.quests.end(),
        [](const SavedQuestRecord &record) { return record.id == QuestId::GATHERING_BASICS; });
    test.Expect(gathering != progress.quests.end(), "progress fixture has gathering quest");
    if (gathering == progress.quests.end()) return test.Finish();
    gathering->state = QuestState::ACTIVE;
    gathering->progress = 3;

    // Self-check the comparison oracle: previously these differences were
    // invisible even when a file-store round-trip claimed full equality.
    const auto rejectsChange = [&](auto change, const char *name)
    {
        auto changed = progress;
        change(changed);
        test.Expect(!SameSave(progress, changed) && !SameSave(changed, progress), name);
    };
    rejectsChange([](auto &s) { s.tutorialStep = TutorialStep::LOOT_AND_BANK; }, "comparison sees tutorial step");
    rejectsChange([](auto &s) { s.tutorialSkipped = true; }, "comparison sees skipped flag");
    rejectsChange([](auto &s) { s.introductoryEncounterHealth = 10; }, "comparison sees practice health reset");
    rejectsChange([](auto &s) { s.combatStyle = CombatStyle::ACCURATE; }, "comparison sees combat style");
    rejectsChange([](auto &s) { s.quests.front().id = QuestId::NONE; }, "comparison sees quest identity");
    rejectsChange([](auto &s) { s.quests.front().state = QuestState::UNAVAILABLE; }, "comparison sees quest state");
    rejectsChange([](auto &s) { ++s.quests.front().progress; }, "comparison sees quest progress");
    rejectsChange([](auto &s) { s.quests.pop_back(); }, "comparison sees missing quest");
    rejectsChange([](auto &s) { s.bank.front().itemType = ItemType::COAL; }, "comparison sees bank item");
    rejectsChange([](auto &s) { ++s.bank.front().quantity; }, "comparison sees bank quantity");
    rejectsChange([](auto &s) { s.bank.clear(); }, "comparison sees missing bank entry");
    rejectsChange([](auto &s) { s.knownRecipes.pop_back(); }, "comparison sees missing recipe");
    rejectsChange([](auto &s) { s.knownRecipes.front() = s.knownRecipes.back(); }, "comparison sees duplicate recipe");
    rejectsChange([](auto &s) { s.recoveryPile.active = false; }, "comparison sees recovery active flag");
    rejectsChange([](auto &s) { ++s.recoveryPile.positionX; }, "comparison sees recovery x");
    rejectsChange([](auto &s) { ++s.recoveryPile.positionY; }, "comparison sees recovery y");
    rejectsChange([](auto &s) { --s.recoveryPile.remainingTicks; }, "comparison sees recovery expiry");
    rejectsChange([](auto &s) { s.recoveryPile.items.front().itemType = ItemType::COINS; }, "comparison sees recovery item");
    rejectsChange([](auto &s) { ++s.recoveryPile.items.front().quantity; }, "comparison sees recovery quantity");
    rejectsChange([](auto &s) { s.recoveryPile.items.pop_back(); }, "comparison sees missing recovery item");
    auto reordered = progress;
    std::reverse(reordered.quests.begin(), reordered.quests.end());
    std::reverse(reordered.knownRecipes.begin(), reordered.knownRecipes.end());
    test.Expect(SameSave(progress, reordered), "unordered quest and recipe records compare semantically");

    const auto progressTarget = root / "progress-v14.save";
    const auto progressBackup = std::filesystem::path(progressTarget.string() + ".bak");
    const auto progressTemp = std::filesystem::path(progressTarget.string() + ".tmp");
    const auto progressRetained = std::filesystem::path(progressTemp.string() + ".retained");
    const std::string progressBytes = Encode(progress);
    test.Expect(!progressBytes.empty(), "non-default progress encodes");
    const auto progressSaved = PlayerSaveFileStore::Save(progressTarget, progress);
    test.Expect(progressSaved.IsSuccess(), "non-default progress saves");
    if (!progressSaved.IsSuccess()) return test.Finish();
    const auto progressLoaded = PlayerSaveFileStore::Load(progressTarget);
    test.Expect(progressLoaded.IsSuccess() && progressLoaded.GetSaveData() &&
                SameSave(*progressLoaded.GetSaveData(), progress), "file round-trip preserves every progress field");

    // Model an interrupted replacement: the older committed one-HP lesson is
    // authoritative, while the distinct temporary candidate must survive.
    auto skipped = progress;
    skipped.tutorialStep = TutorialStep::COMPLETE;
    skipped.tutorialSkipped = true;
    skipped.introductoryEncounterHealth = IntroductoryEncounterState::MaximumHealth;
    const std::string skippedBytes = Encode(skipped);
    test.Expect(!skippedBytes.empty() && skippedBytes != progressBytes, "skipped tutorial candidate encodes distinctly");
    std::error_code moveError;
    std::filesystem::rename(progressTarget, progressBackup, moveError);
    test.Expect(!moveError, "simulate interrupted replacement after backup");
    if (moveError) return test.Finish();
    WriteBytes(progressTemp, skippedBytes);
    const auto recovered = PlayerSaveFileStore::Load(progressTarget);
    test.Expect(recovered.IsSuccess() && recovered.GetSaveData() &&
                SameSave(*recovered.GetSaveData(), progress), "backup recovery preserves committed one-HP progress");
    test.ExpectEqual(ReadBytes(progressTarget), progressBytes, "recovered primary has exact committed bytes");
    test.ExpectEqual(ReadBytes(progressRetained), skippedBytes, "distinct interrupted candidate remains recoverable");
    const auto retained = PlayerSaveFileStore::Inspect(progressRetained);
    test.Expect(retained.IsSuccess() && retained.GetSaveData() &&
                SameSave(*retained.GetSaveData(), skipped), "retained candidate keeps skipped tutorial and other progress");
    const auto reopened = PlayerSaveFileStore::Load(progressTarget);
    test.Expect(reopened.IsSuccess() && reopened.GetSaveData() &&
                SameSave(*reopened.GetSaveData(), progress), "second reopen does not reset recovered progress");

    // World reconstructs a staged player between Select and FinishLoad.
    // Sequential external changes must not publish a stale character or
    // promote different backup bytes, even with no transaction sidecars.
    for (int scenario = 0; scenario < 7; ++scenario)
    {
        const auto stagedTarget = root / ("staged-" + std::to_string(scenario) + ".save");
        const auto stagedBackup = std::filesystem::path(stagedTarget.string() + ".bak");
        const auto stagedTemp = std::filesystem::path(stagedTarget.string() + ".tmp");
        const bool fromBackup = scenario >= 4;
        WriteBytes(fromBackup ? stagedBackup : stagedTarget, canonical);
        auto selected = PlayerSaveFileStore::Select(stagedTarget);
        test.Expect(selected.IsSuccess() && selected.FromBackup() == fromBackup,
                    "staged selection succeeds from expected candidate");
        if (!selected.IsSuccess()) continue;
        if (scenario == 1 || scenario == 3) WriteBytes(stagedTarget, replacementText);
        if (scenario == 2) std::filesystem::remove(stagedTarget);
        if (scenario == 3) WriteBytes(stagedTemp, "pending external evidence");
        if (scenario == 5) WriteBytes(stagedBackup, replacementText);
        if (scenario == 6) std::filesystem::remove(stagedBackup);

        const bool expectSuccess = scenario == 0 || scenario == 4;
        test.Expect(PlayerSaveFileStore::FinishLoad(stagedTarget, selected) == expectSuccess,
                    "staged finish accepts only unchanged candidate");
        test.Expect(selected.IsSuccess() == expectSuccess, "staged result matches finish status");
        if (!expectSuccess)
            test.Expect(selected.Contains(PlayerSaveFileIssueCode::SAVE_CONFLICT),
                        "stale staged candidate reports save conflict");
        if (scenario == 1 || scenario == 3)
            test.ExpectEqual(ReadBytes(stagedTarget), replacementText, "external primary remains unchanged");
        if (scenario == 2 || scenario == 5 || scenario == 6)
            test.Expect(!std::filesystem::exists(stagedTarget), "stale candidate does not create a primary");
        if (scenario == 3)
            test.ExpectEqual(ReadBytes(stagedTemp), std::string("pending external evidence"), "pending evidence retained");
        if (scenario == 5)
            test.ExpectEqual(ReadBytes(stagedBackup), replacementText, "external backup remains unchanged");
        if (expectSuccess)
            test.ExpectEqual(ReadBytes(stagedTarget), canonical, "unchanged candidate retains committed bytes");
    }

    return test.Finish();
}
