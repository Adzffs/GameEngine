#include <cstdlib>
#include <filesystem>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>
#include "Core/Engine.h"
#include "Core/ContentStartupValidation.h"
#include "Core/GameLaunchOptions.h"
#include "Content/Import/StarterWorldRuntimeInput.h"
#include "Content/Publication/WorldPublication.h"

int main(int argc, char **argv)
{
    GameLaunchOptions options;
    std::filesystem::path launcherRoot;
    try
    {
        std::vector<std::string_view> arguments;
        for (int i = 1; i < argc; ++i) arguments.emplace_back(argv[i]);
        options = ParseGameLaunchOptions(arguments);
        if (argc == 1 || options.launcher)
        {
            const auto *base = SDL_GetBasePath();
            launcherRoot = ResolveLauncher(options,
                base ? std::filesystem::path{reinterpret_cast<const char8_t *>(base)} : std::filesystem::path{},
                argc == 1);
        }
        ValidateGameLaunchPaths(options);
    }
    catch (const std::invalid_argument &error)
    {
        std::cerr << error.what() << '\n' << GameLaunchUsage();
        return 2;
    }
    if (options.showHelp)
    {
        std::cout << GameLaunchUsage();
        return EXIT_SUCCESS;
    }

    if (!ContentStartupValidation::ValidateAndLog()) return EXIT_FAILURE;

    try
    {
        EngineConfiguration configuration;
        configuration.newPlayerMode = options.newPlayerMode;
        configuration.characterPlaytest = options.characterPlaytest;
        configuration.customCharacter = options.customCharacter;
        if (options.worldVersionManifestPath)
        {
            auto loaded = WorldPublication::Load(*options.worldVersionManifestPath);
            std::cout << "Published world: " << loaded.manifest.revision << " | SHA-256: "
                << loaded.manifest.validation.worldSha256 << std::endl;
            configuration.starterWorldSnapshot = std::move(loaded.snapshot);
        }
        else if (options.worldSnapshotPath)
        {
            configuration.starterWorldSnapshot =
                StarterWorldImport::LoadFile(*options.worldSnapshotPath);
        }
        if (options.recoverySource)
        {
            World staging(configuration.starterWorldSnapshot);
            std::string message;
            const bool recovered = PlayerSaveSlot::RecoverCopy(staging, *options.recoverySource,
                *options.playerSavePath, options.customCharacter, message);
            (recovered ? std::cout : std::cerr) << message << " Destination " << *options.playerSavePath << '\n';
            return recovered ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if (options.launcher)
        {
            configuration.launcherRoot = launcherRoot;
            configuration.openRecovery = options.openRecovery;
        }
        else if (options.customCharacter)
            std::cout << "F4 opens appearance. " << (options.playerSavePath ? "Persistent character.\n" : "Temporary character.\n");
        else if (options.characterPlaytest)
            std::cout << "Character playtest: temporary progress. F7 changes trouser length.\n";
        else if ((options.worldSnapshotPath || options.worldVersionManifestPath) && !options.playerSavePath)
            std::cout << "World playtest: player progress is temporary. Use --save <player.save> to keep it.\n";
        configuration.developmentPlayerSavePath = options.playerSavePath;
        Engine engine(configuration);

        return engine.Run() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Game startup failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
