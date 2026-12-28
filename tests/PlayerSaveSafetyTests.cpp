#include "TestSupport.h"
#include "../src/Persistence/WorldPlayerPersistenceLifecycle.h"
#include "../src/Player/Player.h"
#include "../src/World/World.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using Lifecycle = WorldPlayerPersistenceLifecycle;
using Issue = WorldPlayerPersistenceLifecycleIssueCode;

namespace
{
    struct Fixture
    {
        fs::path path = fs::temp_directory_path() /
            ("embervale slots " + std::to_string(Lifecycle::Clock::now().time_since_epoch().count()));
        Fixture() { fs::create_directories(path); }
        ~Fixture() { std::error_code error; fs::remove_all(path, error); }
    };

    std::string Bytes(const fs::path &path)
    {
        std::ifstream in(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    int Probe(const std::string &command, const fs::path &path)
    {
        World world;
        Lifecycle owner(path, PlayerInitializationMode::EMPTY);
        const Lifecycle::TimePoint start{};
        const auto opened = owner.Start(world, start);
        if (command == "busy")
            return opened.Contains(Issue::SLOT_BUSY) && world.GetEntityByID(4) == nullptr &&
                owner.PollAutosave(world, start + 1h).status == PlayerAutosaveStatus::INACTIVE &&
                !owner.Shutdown(world).IsSuccess() ? 0 : 2;
        if (!opened.IsSuccess()) return 3;
        auto *player = dynamic_cast<Player *>(world.GetEntityByID(opened.GetPlayerEntityID()));
        if (!player) return 4;
        if (command == "verify")
            return opened.WasLoadedFromFile() && player->GetInventory().GetItemAmount(ItemType::COINS) == 71 ? 0 : 5;
        player->GetInventory().AddItem(ItemType::COINS, 71);
        if (command == "seed") return owner.Shutdown(world).IsSuccess() ? 0 : 6;
        if (command != "hold") return 7;
        std::cout << "reserved" << std::endl;
        if (std::cin.get() != 's') return 8;
        world.Update();
        if (owner.PollAutosave(world, start + 60s).status != PlayerAutosaveStatus::SAVED) return 9;
        std::cout << "checkpoint" << std::endl;
        if (std::cin.get() != 'q') return 10;
        return owner.Shutdown(world).IsSuccess() ? 0 : 11;
    }
}

int main(int argc, char **argv)
{
    if (argc == 3) return Probe(argv[1], argv[2]);
    TestContext test;
    Fixture fixture;
    const auto root = fixture.path;
    const auto seed = root / "original.save";
    test.Expect(Probe("seed", seed) == 0, "seed a canonical character");
    const auto original = Bytes(seed);
    const Lifecycle::TimePoint start{};
    {
        World world;
        const PlayerSaveRevision blank{};
        Lifecycle occupied(seed);
        test.Expect(occupied.Start(world, start, &blank).Contains(Issue::SAVE_CONFLICT) &&
            Bytes(seed) == original, "A slot filled after preview cannot be treated as new");
        const PlayerSaveRevision selected{original};
        const auto deleted = root / "deleted-since-preview.save";
        Lifecycle vanished(deleted);
        test.Expect(vanished.Start(world, start, &selected).Contains(Issue::SAVE_CONFLICT) &&
            !fs::exists(deleted), "A missing Continue target cannot create a fresh character");
        const auto replacement = root / "different.save";
        auto other = original;
        const auto pos = other.find("position_x=0");
        if (pos == std::string::npos) return 13;
        other[pos + 11] = '1';
        std::ofstream(replacement, std::ios::binary) << other;
        Lifecycle changed(replacement);
        test.Expect(changed.Start(world, start, &selected).Contains(Issue::SAVE_CONFLICT) &&
            Bytes(replacement) == other, "Continue rechecks the previewed contents under the slot lock");
        const auto copy = root / "stale-recovery.save";
        std::string message;
        test.Expect(!PlayerSaveSlot::RecoverCopy(world, replacement, copy, false, message, &original) &&
            message.find("changed") != std::string::npos && !fs::exists(copy),
            "A replaced recovery candidate must be inspected again");
        Lifecycle stable(seed);
        test.Expect(stable.Start(world, start, &selected).WasLoadedFromFile(),
            "Unchanged selection opens normally after refused starts");
    }
    for (const std::string change : {"created", "deleted", "edited"})
    {
        const auto path = root / (change + ".save");
        if (change != "created") fs::copy_file(seed, path);
        World world;
        Lifecycle owner(path, PlayerInitializationMode::EMPTY);
        const auto opened = owner.Start(world, start);
        test.Expect(opened.IsSuccess(), "start owner for " + change);
        if (!opened.IsSuccess()) continue;
        if (change == "deleted") fs::remove(path);
        else if (change == "created") fs::copy_file(seed, path);
        else
        {
            auto changed = original;
            const auto at = changed.find("position_x=0");
            if (at == std::string::npos) return 12;
            changed[at + 11] = '1';
            std::ofstream(path, std::ios::binary) << changed;
            test.Expect(PlayerSaveFileStore::Inspect(path).IsSuccess(), "external change is another valid save");
        }
        const auto before = Bytes(path);
        std::ofstream(path.string() + ".tmp", std::ios::binary) << "unknown";
        const auto result = owner.PollAutosave(world, start + 60s);
        test.Expect(result.status == PlayerAutosaveStatus::FAILED && result.operation &&
                    result.operation->Contains(Issue::SAVE_CONFLICT) && owner.HasConflict(),
                    "detect external file " + change + " before touching sidecars");
        test.Expect(owner.PollAutosave(world, start + 1h).status == PlayerAutosaveStatus::INACTIVE &&
                    !owner.SaveNow(world).IsSuccess() && !owner.Shutdown(world).IsSuccess() &&
                    Bytes(path) == before && fs::exists(path) == (change != "deleted") &&
                    Bytes(path.string() + ".tmp") == "unknown", "no stale retry or shutdown write");
        test.Expect(Probe("busy", path) == 0, "conflicted session still owns the slot");
        test.Expect(!owner.SaveCopyAndClose(world, seed) && Bytes(seed) == original,
                    "save a copy refuses existing progress");
        const auto copy = root / (change + "-new.save");
        test.Expect(owner.SaveCopyAndClose(world, copy) && PlayerSaveFileStore::Inspect(copy).IsSuccess() &&
                    Bytes(path) == before && fs::exists(path) == (change != "deleted"),
                    "copy current progress without touching the changed path");
        PlayerSaveSlot released;
        test.Expect(released.Acquire(path) == PlayerSaveSlot::Claim::ACQUIRED,
                    "verified live copy releases original session");
    }

    for (auto suffix : {".look", ".look.pending", ".tmp.retained", ".bak.retained"})
    {
        const auto path = root / (std::string("orphan") + suffix + ".save");
        std::ofstream(path.string() + suffix) << "orphan evidence";
        World world;
        Lifecycle owner(path);
        test.Expect(!owner.Start(world).IsSuccess() && !fs::exists(path) &&
                    Bytes(path.string() + suffix) == "orphan evidence", "orphan cannot start unrelated character");
        PlayerSaveSlot retry;
        test.Expect(retry.Acquire(path) == PlayerSaveSlot::Claim::ACQUIRED, "failed startup releases lock");
    }

    for (auto suffix : {".tmp", ".BAK", ".look", ".look.pending", ".lock", ".tmp.retained"})
    {
        PlayerSaveSlot alias;
        test.Expect(alias.Acquire(seed.string() + suffix) == PlayerSaveSlot::Claim::UNAVAILABLE,
                    "cannot play directly on a reserved sidecar path");
    }
    const auto unknown = root / "unrecognised.save";
    std::ofstream(unknown.string() + ".lock") << "unrelated lock";
    World world;
    Lifecycle refused(unknown);
    test.Expect(refused.Start(world).Contains(Issue::SLOT_UNAVAILABLE) &&
                Bytes(unknown.string() + ".lock") == "unrelated lock", "do not truncate an unknown lock");
    const auto linked = root / "linked.save";
    std::error_code error;
    fs::create_hard_link(seed, linked, error);
    if (!error)
    {
        Lifecycle link(linked);
        test.Expect(!link.Start(world).IsSuccess() && Bytes(linked) == original, "reject a hardlinked player");
    }
    // Exercise the slot primitive directly, independently of world loading.
    {
        using Claim = PlayerSaveSlot::Claim;
        const auto slot = root / "direct-owner.save";
        const auto lock = fs::path(slot.string() + ".lock");
        {
            PlayerSaveSlot owner, contender;
            test.Expect(!owner.IsUnused(), "unclaimed slot is not unused");
            test.Expect(owner.Acquire(slot) == Claim::ACQUIRED && owner.IsUnused(),
                        "fresh slot is reserved before writing player data");
            test.Expect(contender.Acquire(root / "." / slot.filename()) == Claim::BUSY,
                        "equivalent path cannot acquire a second owner");
            test.Expect(owner.Acquire(root / "other-direct.save") == Claim::UNAVAILABLE,
                        "owner cannot replace its existing reservation");
            for (const auto *suffix : {"", ".tmp", ".bak", ".tmp.retained", ".bak.retained", ".look", ".look.pending"})
            {
                const auto artifact = fs::path(slot.string() + suffix);
                std::ofstream(artifact, std::ios::binary) << "evidence";
                test.Expect(!owner.IsUnused() && Bytes(artifact) == "evidence",
                            std::string("occupied destination preserves artifact: ") + suffix);
                fs::remove(artifact);
                test.Expect(owner.IsUnused(), "removed artifact leaves a reserved empty destination");
            }
        }
        test.Expect(fs::is_regular_file(lock) && fs::file_size(lock) == 0 && !fs::exists(slot),
                    "release leaves the stable empty lock and no player file");
        PlayerSaveSlot reopened;
        test.Expect(reopened.Acquire(slot) == Claim::ACQUIRED && reopened.IsUnused(),
                    "existing empty lock can be reused after release");
    }
    {
        using Claim = PlayerSaveSlot::Claim;
        const auto slot = root / "obstructed-direct.save";
        const auto lock = fs::path(slot.string() + ".lock");
        const auto target = root / "unrelated-lock-target";
        std::ofstream(target, std::ios::binary).close();
        fs::create_directory(lock);
        {
            PlayerSaveSlot refused;
            test.Expect(refused.Acquire(slot) == Claim::UNAVAILABLE && fs::is_directory(lock),
                        "directory lock is rejected without replacement");
        }
        fs::remove(lock);
        std::error_code linkError;
        fs::create_hard_link(target, lock, linkError);
        if (!linkError)
        {
            PlayerSaveSlot refused;
            test.Expect(refused.Acquire(slot) == Claim::UNAVAILABLE && fs::is_regular_file(target) && fs::file_size(target) == 0 &&
                        fs::equivalent(lock, target), "hardlinked lock is preserved and rejected");
            fs::remove(lock);
        }
        linkError.clear();
        fs::create_symlink(target, lock, linkError);
        if (!linkError)
        {
            PlayerSaveSlot refused;
            test.Expect(refused.Acquire(slot) == Claim::UNAVAILABLE && fs::is_symlink(lock) &&
                        fs::is_regular_file(target) && fs::file_size(target) == 0, "symbolic lock is preserved and rejected");
            fs::remove(lock);
        }
        test.Expect(!fs::exists(slot) && fs::is_regular_file(target) && fs::file_size(target) == 0,
                    "lock obstruction checks never create player progress or modify unrelated bytes");
    }
    return test.Finish();
}
