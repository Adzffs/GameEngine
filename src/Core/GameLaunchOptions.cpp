#include "GameLaunchOptions.h"
#include "../Persistence/PlayerSaveSlot.h"

#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

GameLaunchOptions ParseGameLaunchOptions(std::span<const std::string_view> arguments)
{
    GameLaunchOptions options;
    bool compiledWorld = false;
    bool noSave = false;
    bool profileSelected = false;
    if (arguments.size() == 1 && (arguments.front() == "--launcher" || arguments.front() == "--launcher-recovery"))
    {
        options.launcher = true;
        options.openRecovery = arguments.front() == "--launcher-recovery";
        return options;
    }
    if (arguments.size() == 1 && arguments.front() == "--help")
    {
        options.showHelp = true;
        return options;
    }
    for (std::size_t i = 0; i < arguments.size(); ++i)
    {
        const auto argument = arguments[i];
        if (argument == "--compiled-world")
        {
            if (compiledWorld || options.worldSnapshotPath || options.worldVersionManifestPath)
                throw std::invalid_argument("select exactly one world source");
            compiledWorld = true;
        }
        else if (argument == "--character-playtest")
        {
            if (options.characterPlaytest)
                throw std::invalid_argument("duplicate --character-playtest");
            options.characterPlaytest = true;
        }
        else if (argument == "--custom-character")
        {
            if (options.customCharacter)
                throw std::invalid_argument("duplicate --custom-character");
            options.customCharacter = true;
        }
        else if (argument == "--no-save")
        {
            if (noSave || options.playerSavePath)
                throw std::invalid_argument("select either --save or --no-save");
            noSave = true;
        }
        else if (argument == "--profile")
        {
            if (profileSelected)
                throw std::invalid_argument("select exactly one player profile");
            if (i + 1 == arguments.size())
                throw std::invalid_argument("missing profile after --profile (fresh or development)");
            const auto profile = arguments[++i];
            if (profile == "fresh")
                options.newPlayerMode = PlayerInitializationMode::FRESH_START;
            else if (profile == "development")
                options.newPlayerMode = PlayerInitializationMode::DEVELOPMENT_DEFAULTS;
            else
                throw std::invalid_argument("unknown player profile: " + std::string(profile));
            profileSelected = true;
        }
        else if (argument == "--world" || argument == "--world-version" || argument == "--save" ||
                 argument == "--recover-copy")
        {
            if (i + 1 == arguments.size() || arguments[i + 1].empty() ||
                arguments[i + 1].starts_with("--"))
                throw std::invalid_argument("missing path after " + std::string(argument));
            const std::filesystem::path path{arguments[++i]};
            if (argument == "--recover-copy")
            {
                if (options.recoverySource) throw std::invalid_argument("choose one recovery file");
                options.recoverySource = path;
            }
            else if (argument == "--world" || argument == "--world-version")
            {
                if (compiledWorld || options.worldSnapshotPath || options.worldVersionManifestPath)
                    throw std::invalid_argument("select exactly one world source");
                if (argument == "--world") options.worldSnapshotPath = path;
                else options.worldVersionManifestPath = path;
            }
            else
            {
                if (noSave || options.playerSavePath)
                    throw std::invalid_argument("select either --save or --no-save");
                options.playerSavePath = path;
            }
        }
        else
            throw std::invalid_argument("unknown argument: " + std::string(argument));
    }
    if (options.recoverySource && (!options.playerSavePath || options.characterPlaytest || profileSelected))
        throw std::invalid_argument("--recover-copy requires an explicit new --save path and no creation profile");
    if (options.customCharacter && options.characterPlaytest)
        throw std::invalid_argument("select one character mode");
    if (options.customCharacter && !profileSelected)
        options.newPlayerMode = PlayerInitializationMode::FRESH_START;
    if (options.characterPlaytest)
    {
        if (options.playerSavePath || (profileSelected && options.newPlayerMode != PlayerInitializationMode::FRESH_START))
            throw std::invalid_argument("--character-playtest requires a fresh, temporary player");
        options.newPlayerMode = PlayerInitializationMode::FRESH_START;
    }
    if (!options.playerSavePath && !noSave && !options.worldSnapshotPath && !options.worldVersionManifestPath &&
        options.newPlayerMode == PlayerInitializationMode::DEVELOPMENT_DEFAULTS)
        options.playerSavePath = std::filesystem::path{"saves"} / "development-player.save";
    return options;
}

std::filesystem::path ResolveLauncher(GameLaunchOptions &options,
    const std::filesystem::path &executableDirectory, bool noArguments)
{
    namespace fs = std::filesystem;
    if (!options.launcher && !noArguments) return {};
    if (executableDirectory.empty()) throw std::invalid_argument("Cannot locate the game folder");
    const auto world = fs::path{"content"} / "worlds" / "river-crossing.blockout.json";
    const bool packaged = fs::exists(executableDirectory / "Embervale.playtest") ||
                          fs::exists(executableDirectory / world);
    if (!options.launcher && !packaged) return {};
    const auto root = packaged ? executableDirectory : fs::current_path();
    options.launcher = true;
    options.customCharacter = true;
    options.newPlayerMode = PlayerInitializationMode::FRESH_START;
    options.playerSavePath.reset();
    options.worldSnapshotPath = root / world;
    return root;
}

void ValidateGameLaunchPaths(const GameLaunchOptions &options)
{
    if (!options.playerSavePath) return;
    if (options.recoverySource)
    {
        auto source = options;
        source.playerSavePath = PlayerSaveSlot::SourceSlot(*options.recoverySource);
        source.recoverySource.reset();
        ValidateGameLaunchPaths(source);
    }
    std::vector<std::filesystem::path> inputs;
    if (options.worldSnapshotPath) inputs.push_back(*options.worldSnapshotPath);
    if (options.worldVersionManifestPath)
    {
        inputs.push_back(*options.worldVersionManifestPath);
        inputs.push_back(options.worldVersionManifestPath->parent_path() / "world.json");
    }
    if (inputs.empty()) return;
    std::error_code error;
    for (const char *suffix : {"", ".tmp", ".bak", ".lock", ".tmp.retained", ".bak.retained", ".look", ".look.pending"})
    {
        if (!options.customCharacter && std::string_view(suffix).starts_with(".look")) continue;
        auto destination = *options.playerSavePath;
        destination += suffix;
        const auto resolved = std::filesystem::weakly_canonical(destination, error);
        if (error) throw std::invalid_argument("cannot resolve selected save path");
        if (options.worldVersionManifestPath)
        {
            const auto library = std::filesystem::weakly_canonical(
                options.worldVersionManifestPath->parent_path().parent_path().empty() ? "." :
                options.worldVersionManifestPath->parent_path().parent_path(), error);
            if (error) throw std::invalid_argument("cannot resolve version library");
            auto part = resolved.begin();
            bool within = true;
            for (auto directory = library.begin(); directory != library.end(); ++directory, ++part)
                if (part == resolved.end() || *part != *directory) { within = false; break; }
            if (within) throw std::invalid_argument("player saves must stay outside the published version library");
            // Existing directory identities also catch case aliases on Windows
            // and alternate paths to the same library directory.
            auto ancestor = resolved.parent_path();
            while (!ancestor.empty())
            {
                const bool sameDirectory = std::filesystem::equivalent(ancestor, library, error);
                if (!error && sameDirectory)
                    throw std::invalid_argument("player saves must stay outside the published version library");
                if (error && error != std::errc::no_such_file_or_directory)
                    throw std::invalid_argument("cannot compare save and version library directories");
                error.clear();
                const auto next = ancestor.parent_path();
                if (next == ancestor) break;
                ancestor = next;
            }
        }
        const bool destinationExists = std::filesystem::exists(destination, error);
        if (error) throw std::invalid_argument("cannot inspect selected save path");
        for (const auto &input : inputs)
        {
            const auto world = std::filesystem::weakly_canonical(input, error);
            if (error) throw std::invalid_argument("cannot resolve selected world path");
            if (resolved == world)
                throw std::invalid_argument("player save and its recovery files must be separate from world content");
            if (!destinationExists) continue;
            const bool sameFile = std::filesystem::equivalent(input, destination, error);
            if (!error && sameFile)
                throw std::invalid_argument("player save must not alias selected world content");
            // A missing input is diagnosed by the bounded content loader.
            if (error && error != std::errc::no_such_file_or_directory)
                throw std::invalid_argument("cannot compare selected world and save paths");
            error.clear();
        }
    }
}

std::string_view GameLaunchUsage()
{
    return "Usage: GameEngine [--world <snapshot.json> | --world-version <manifest.json> | --compiled-world] "
        "[--save <player.save> | --no-save] [--profile fresh|development] [--character-playtest | --custom-character]\n"
        "       GameEngine --recover-copy <candidate> --save <unused.save> [--custom-character] [world selection]\n"
        "       GameEngine [--launcher | --launcher-recovery]\n"
        "       GameEngine --help\n"
        "\n"
        "No arguments: installed playtests open River Crossing. Ordinary builds use the development save.\n"
        "--launcher: River Crossing character selection. --launcher-recovery opens its recovery page.\n"
        "--compiled-world --profile development: explicitly run the development character.\n"
        "--world: validate and load the selected starter snapshot; a bad file fails startup.\n"
        "--world-version: verify and revalidate an immutable published version manifest before startup.\n"
        "Published-version play keeps progress temporary unless --save outside the version library is supplied.\n"
        "Imported-world playtests keep progress temporary unless --save is supplied.\n"
        "--compiled-world: explicitly select the original starter content.\n"
        "--profile fresh: new characters get normal starting skills and bronze tools, with no developer equipment.\n"
        "Fresh starts keep progress temporary unless --save is supplied.\n"
        "--profile development: use the existing boosted development defaults (the default profile).\n"
        "Profiles apply only when creating a character; an existing selected save retains its progress.\n"
        "--character-playtest: try the fitted character with the starting axe, pickaxe and shield. F7 changes trousers.\n"
        "--custom-character: F4 opens appearance. Fresh by default. Use --save for persistent progress and looks.\n"
        "--save: reserve one player slot for this session. Close the other game if the slot is busy.\n"
        "--recover-copy: verify one player file (.save, .bak or .tmp), copy to a new slot and exit.\n"
        "With --custom-character, also try to copy the source slot's saved appearance.\n"
        "--no-save: do not read or write a player save.\n";
}
