#include "TestSupport.h"
#include "Content/Import/StarterWorldRuntimeInput.h"
#include "Graphics/Graphics.h"
#include "Persistence/WorldPlayerPersistenceLifecycle.h"
#include "Player/CharacterAppearance.h"
#include "Player/Player.h"
#include "Tools/RiverCrossingLauncher.h"
#include "World/World.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace
{
    namespace fs = std::filesystem;
    struct Fixture
    {
        fs::path root = fs::temp_directory_path() /
            ("embervale menu " + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        Fixture()
        {
            if (!fs::create_directory(root)) throw std::runtime_error("Test directory collision");
        }
        ~Fixture() { std::error_code error; fs::remove_all(root, error); }
    };

    void Key(SDL_Scancode scancode)
    {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.scancode = scancode;
        SDL_PushEvent(&e);
    }
    void Click(float x, float y)
    {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        SDL_PushEvent(&e);
    }
}

int main()
{
    TestContext test;
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    Graphics graphics;
    if (!graphics.Initialize()) return 1;
    Fixture temp;
    const auto snapshot = fs::path("content/worlds/river-crossing.blockout.json");
    fs::create_directories((temp.root / snapshot).parent_path());
    fs::copy_file(snapshot, temp.root / snapshot);
    const auto saves = temp.root / "saves";
    const auto slot = saves / "river-crossing.save";
    const auto choose = [&](bool recover = false, const fs::path &retry = {}) {
        // Bound every interaction even if a keyboard binding regresses.
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quit);
        auto result = RiverCrossingLauncher::Choose(graphics, temp.root, recover, "", retry);
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
        return result;
    };
    Key(SDL_SCANCODE_ESCAPE);
    test.Expect(choose().cancelled, "Close the launcher without reserving a slot");
    Key(SDL_SCANCODE_DOWN);
    Key(SDL_SCANCODE_RETURN);
    const auto temporary = choose();
    test.Expect(!temporary.cancelled && temporary.slot.empty() && !fs::exists(saves), "Temporary mode never reserves a slot");
    Key(SDL_SCANCODE_2);
    Key(SDL_SCANCODE_RETURN);
    const auto second = choose();
    test.Expect(second.slot == saves / "river-crossing-2.save" && !second.revision.bytes, "Select a second slot by keyboard");
    Key(SDL_SCANCODE_RETURN);
    test.Expect(choose(false, second.slot).slot == second.slot, "Retry keeps the selected slot");
    Click(1100, 180);
    Click(900, 410);
    test.Expect(choose().slot == saves / "river-crossing-3.save" && !fs::exists(saves), "Select by mouse without creating data");

    Key(SDL_SCANCODE_RETURN);
    auto create = choose();
    test.Expect(create.slot == slot && !create.revision.bytes, "Slot one retains its original name");
    if (create.slot != slot) return test.Finish();
    const std::array keys{SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3};
    const std::array paths{slot, saves / "river-crossing-2.save", saves / "river-crossing-3.save"};
    // Write all three before reopening any, so aliases cannot hide behind
    // an immediate save/load round trip of the last-written character.
    for (bool restoring : {false, true})
        for (int i = 0; i < 3; ++i)
        {
            Key(keys[i]);
            Key(SDL_SCANCODE_RETURN);
            const auto selection = choose();
            test.Expect(selection.slot == paths[i] && selection.revision.bytes.has_value() == restoring,
                "Fresh and occupied launcher slots are independent");
            if (selection.slot != paths[i]) return test.Finish();
            World world(StarterWorldImport::LoadFile(snapshot));
            WorldPlayerPersistenceLifecycle owner(paths[i], PlayerInitializationMode::FRESH_START);
            auto start = owner.Start(world, WorldPlayerPersistenceLifecycle::Clock::now(), &selection.revision);
            test.Expect(start.IsSuccess() && start.WasLoadedFromFile() == restoring, "Open chosen player");
            if (!start.IsSuccess()) return test.Finish();
            auto &player = dynamic_cast<Player &>(*world.GetEntityByID(owner.GetTrackedPlayerEntityID().value()));
            AppearanceProfile profile(paths[i]);
            const CharacterAppearance look{{1+i, i, 2, 3+i, 2, 1}};
            if (!restoring)
            {
                test.Expect(player.GetInventory().AddItem(ItemType::COINS, 10+i) && profile.Apply(look),
                    "Assign distinct inventory and outfit");
                World other(StarterWorldImport::LoadFile(snapshot));
                WorldPlayerPersistenceLifecycle contender(paths[i], PlayerInitializationMode::FRESH_START);
                test.Expect(!contender.Start(other).IsSuccess(), "Reject a second writer to a busy player");
            }
            else
                test.Expect(profile.Current() == look && player.GetInventory().GetItemAmount(ItemType::COINS) == 10+i,
                    "Reopening restores the correct outfit and coin stack");
            test.Expect(owner.Shutdown(world).IsSuccess(), "Save and release the selected player");
        }
    Key(SDL_SCANCODE_RETURN);
    auto resume = choose();
    test.Expect(resume.slot == slot && resume.revision.bytes &&
        *resume.revision.bytes == PlayerSaveFileStore::Inspect(slot).SourceBytes(), "Continue pins the previewed player");
    auto interrupted = slot;
    interrupted += ".tmp";
    fs::copy_file(slot, interrupted);
    std::ofstream(slot, std::ios::binary) << "damaged";
    Click(900, 410);
    test.Expect(choose().cancelled && fs::file_size(slot) == 7, "A damaged slot cannot create a new character");
    Key(SDL_SCANCODE_R);
    Key(SDL_SCANCODE_RETURN);
    Key(SDL_SCANCODE_RETURN);
    auto recovered = choose();
    auto copy = slot;
    copy += ".recovered.save";
    test.Expect(recovered.slot == copy && recovered.revision.bytes == resume.revision.bytes &&
        fs::file_size(slot) == 7 && PlayerSaveFileStore::Inspect(interrupted).IsSuccess(),
        "Recover into a verified separate slot and keep both originals");
    Key(SDL_SCANCODE_RETURN);
    test.Expect(choose(true).slot == copy, "Recovery shortcut resumes the existing copy");
    return test.Finish();
}
