#pragma once

#include <filesystem>
#include <string>

class World;

// The open OS handle, never the existence of a file, identifies an owner.
// Lock the stable sibling because a checkpoint replaces the player file.
class PlayerSaveSlot
{
public:
    enum class Claim { ACQUIRED, BUSY, UNAVAILABLE };

    PlayerSaveSlot() = default;
    ~PlayerSaveSlot();
    PlayerSaveSlot(const PlayerSaveSlot &) = delete;
    PlayerSaveSlot &operator=(const PlayerSaveSlot &) = delete;

    Claim Acquire(const std::filesystem::path &requested);
    const std::filesystem::path &Path() const { return path; }
    bool IsUnused() const;
    static std::filesystem::path SourceSlot(std::filesystem::path candidate);
    // Stage in a throwaway world. Do not run normal startup on either path.
    static bool RecoverCopy(World &staging, const std::filesystem::path &candidate,
                            const std::filesystem::path &destination, bool copyLook,
                            std::string &message, const std::string *expected = nullptr);

private:
    std::filesystem::path path;
#ifdef _WIN32
    void *handle = nullptr;
#else
    int descriptor = -1;
#endif
};
