#include "../src/Persistence/WorldPlayerPersistenceLifecycle.h"
#include "../src/Player/Player.h"
#include "../src/World/World.h"

#include <cstdlib>
#include <string_view>

namespace { std::string_view stop; }

void PlayerSaveTestBoundary(const char *phase)
{
    if (stop == phase) std::_Exit(86); // Simulated process death. Skip destructors.
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    stop = argv[1];
    World world;
    WorldPlayerPersistenceLifecycle owner(argv[2], PlayerInitializationMode::EMPTY);
    const auto result = owner.Start(world);
    if (stop == "blocked")
        return !result.IsSuccess() && result.GetWorldLoadResult().GetFileLoadResult().Contains(
            PlayerSaveFileIssueCode::RECOVERY_REQUIRED) ? 0 : 3;
    if (!result.IsSuccess()) return 4;
    auto *player = dynamic_cast<Player *>(world.GetEntityByID(result.GetPlayerEntityID()));
    if (!player) return 5;
    if (stop == "one" || stop == "two")
        return result.WasLoadedFromFile() && player->GetInventory().GetItemAmount(ItemType::COINS) ==
            (stop == "one" ? 1 : 2) ? 0 : 6;
    player->GetInventory().AddItem(ItemType::COINS, 1);
    return owner.Shutdown(world).IsSuccess() ? 0 : 7;
}
