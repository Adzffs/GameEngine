#include "GameView.h"
#include "Content/Import/StarterWorldRuntimeInput.h"
#include "Core/Engine.h"
#include <iostream>

int main(int argc, char **argv)
{
    try
    {
        const char *base = SDL_GetBasePath();
        if (!base) throw std::runtime_error(SDL_GetError());
        auto file = std::filesystem::path(reinterpret_cast<const char8_t *>(base)) /
                    "river-crossing.districts.json";
        EngineConfiguration config;
        config.starterWorldSnapshot = StarterWorldImport::LoadFile(file);
        config.newPlayerMode = PlayerInitializationMode::FRESH_START;
        SDL_SetHint(SDL_HINT_GPU_DRIVER,"direct3d12");
        auto view = std::make_unique<preview::GameView>(*config.starterWorldSnapshot);
        Engine game(std::move(config));
        game.SetWorldView(std::move(view));
        if (!game.Run()) throw std::runtime_error(SDL_GetError());
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << std::endl;
        if (argc==1) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
            "Embervale 3D requires Direct3D 12. The 2D game is still available.",e.what(),nullptr);
        return 1;
    }
}
