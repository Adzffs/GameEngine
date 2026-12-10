#include "TestSupport.h"
#include "Player/CharacterAppearance.h"
#include <chrono>
#include <fstream>
#include <string>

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
    t.Expect(read(save) == "unchanged gameplay bytes", "Never write player save");
    fs::remove(look);
    fs::remove(save);
    fs::remove(root);
    return t.Finish();
}
