#include "TestSupport.h"
#include "Player/CharacterAppearance.h"
#include <chrono>
#include <fstream>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

int main()
{
    TestContext t;
    const auto root = fs::temp_directory_path() /
        ("embervale-looks-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) return 2;
    const auto save = root / "player.save", look = root / "player.save.look";
    auto read = [](const fs::path &p) { std::ifstream f(p, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), {}); };
    std::ofstream(save) << "unchanged gameplay bytes";
    const CharacterAppearance chosen{{4,2,3,5,2,1}}, other{{2,1,1,2,3,0}};
    AppearanceProfile temp;
    t.Expect(temp.Apply(chosen) && temp.Current() == chosen && !temp.Persistent(), "Temporary choice");
    t.Expect(!fs::exists(look) && AppearanceProfile().Current() == CharacterAppearance{}, "Temporary isolation");
    AppearanceProfile profile(save);
    t.Expect(!profile.ReadOnly() && profile.Current() == CharacterAppearance{}, "Existing save without cosmetics");
    t.Expect(profile.Apply(chosen) && read(look) == "EMBERVALE_LOOK_1 423521\n", "Stable cosmetic IDs");
    AppearanceProfile stale(save);
    t.Expect(stale.Current() == chosen && profile.Apply(other), "Restore and replace profile");
    t.Expect(!stale.Apply({}) && AppearanceProfile(save).Current() == other, "Reject stale edits");
    t.Expect(AppearanceProfile(root / "other.save").Current() == CharacterAppearance{}, "Profile isolation");
    const auto original = read(look);
    for (int field = 0; field < CharacterAppearance::Count; ++field)
        for (int invalid : {-1, CharacterAppearance::Sizes[field], 1000000})
        {
            auto bad = chosen;
            bad.ids[field] = invalid;
            t.Expect(!profile.Apply(bad) && profile.Current() == other && read(look) == original, "Bound every field");
        }
    const auto staging = root / "player.save.look.pending";
    fs::create_directory(staging);
    std::ofstream(staging / "appearance") << "another writer";
    t.Expect(!profile.Apply(chosen) && profile.Current() == other && read(look) == original &&
             read(staging / "appearance") == "another writer", "Keep live, stored and other writer values on failure");
    fs::remove(staging / "appearance");
    fs::remove(staging);
    for (const std::string &bad : std::array<std::string,7>{"", "EMBERVALE_LOOK_2 000000\n",
        "EMBERVALE_LOOK_1 001000\nX", "EMBERVALE_LOOK_1 900000\n", "EMBERVALE_LOOK_1 10000\n",
        "EMBERVALE_LOOK_1 00000a\n", std::string(50000, '0')})
    {
        std::ofstream(look, std::ios::binary) << bad;
        AppearanceProfile invalid(save);
        t.Expect(invalid.ReadOnly() && invalid.Current() == CharacterAppearance{} &&
                 !invalid.Apply(chosen) && read(look) == bad, "Preserve corrupt and future profiles");
    }
    // Presence is part of the observed revision, even when the look is all zeros.
    fs::remove(look);
    AppearanceProfile missing(save), creator(save);
    t.Expect(creator.Apply({}), "Create a valid default look externally");
    const auto defaultBytes = read(look);
    t.Expect(!missing.Apply(chosen) && missing.Current() == CharacterAppearance{} &&
             read(look) == defaultBytes && !fs::exists(staging), "Absent snapshot rejects external creation");
    AppearanceProfile deleted(save);
    fs::remove(look);
    t.Expect(!deleted.Apply(chosen) && deleted.Current() == CharacterAppearance{} &&
             !fs::exists(look) && !fs::exists(staging), "Present snapshot rejects external deletion");

    AppearanceProfile beforeDirectory(save);
    fs::create_directory(look);
    const auto marker = look / "keep";
    std::ofstream(marker) << "not a cosmetic profile";
    AppearanceProfile directory(save);
    t.Expect(directory.ReadOnly() && !directory.Apply(chosen) && !beforeDirectory.Apply(chosen) &&
             read(marker) == "not a cosmetic profile" && !fs::exists(staging), "Reject directory replacement without cleanup of foreign files");
    fs::remove(marker);
    fs::remove(look);

    const auto foreign = root / "foreign.look";
    std::ofstream(foreign, std::ios::binary) << defaultBytes;
    std::error_code linkError;
    AppearanceProfile beforeHardLink(save);
    fs::create_hard_link(foreign, look, linkError);
    if (!linkError)
    {
        AppearanceProfile linked(save);
        t.Expect(linked.ReadOnly() && !linked.Apply(chosen) && !beforeHardLink.Apply(chosen) &&
                 fs::equivalent(foreign, look) && read(foreign) == defaultBytes && !fs::exists(staging),
                 "Reject hard-linked cosmetic targets without changing either name");
        fs::remove(look);
    }
    else std::cout << "[SKIP] Hard-link fixture unavailable: " << linkError.message() << '\n';

    linkError.clear();
    AppearanceProfile beforeSymlink(save);
    fs::create_symlink(foreign, look, linkError);
    if (!linkError)
    {
        AppearanceProfile linked(save);
        t.Expect(linked.ReadOnly() && !linked.Apply(chosen) && !beforeSymlink.Apply(chosen) &&
                 fs::is_symlink(look) && read(foreign) == defaultBytes && !fs::exists(staging),
                 "Reject symbolic cosmetic targets without changing the target");
        fs::remove(look);
        const auto absent = root / "absent.look";
        AppearanceProfile beforeDangling(save);
        fs::create_symlink(absent, look, linkError);
        if (!linkError)
        {
            AppearanceProfile dangling(save);
            t.Expect(dangling.ReadOnly() && !dangling.Apply(chosen) && !beforeDangling.Apply(chosen) &&
                     fs::is_symlink(look) && !fs::exists(absent) && !fs::exists(staging), "Reject dangling symbolic targets");
            fs::remove(look);
        }
        else std::cout << "[SKIP] Dangling-link fixture unavailable: " << linkError.message() << '\n';
    }
    else std::cout << "[SKIP] Symbolic-link fixture unavailable: " << linkError.message() << '\n';
    fs::remove(foreign);
    AppearanceProfile reopened(save);
    t.Expect(reopened.Apply(other) && AppearanceProfile(save).Current() == other &&
             !fs::exists(staging), "Fresh profile can save after external conflicts are resolved");
    t.Expect(read(save) == "unchanged gameplay bytes", "Never write player save");
    fs::remove(look);
    fs::remove(save);
    fs::remove(root);
    return t.Finish();
}
