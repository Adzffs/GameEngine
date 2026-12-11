#pragma once

#include "../Persistence/PlayerSaveFileStore.h"
#include <filesystem>
#include <string>

class Graphics;

class RiverCrossingLauncher
{
public:
    struct Choice
    {
        bool cancelled = true;
        // An empty path explicitly selects temporary play.
        std::filesystem::path slot;
        PlayerSaveRevision revision;
    };
    static Choice Choose(Graphics &graphics, const std::filesystem::path &root,
                         bool recovery, const std::string &error,
                         const std::filesystem::path &retrySlot = {});
};
