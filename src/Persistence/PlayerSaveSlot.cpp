#include "PlayerSaveSlot.h"

#include "PlayerSaveFileStore.h"
#include "../World/World.h"
#include "../Player/CharacterAppearance.h"
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace
{
    namespace fs = std::filesystem;

    bool Missing(fs::path path, const char *suffix)
    {
        path += suffix;
        std::error_code error;
        return fs::symlink_status(path, error).type() == fs::file_type::not_found &&
               (!error || error == std::errc::no_such_file_or_directory);
    }

    bool SlotName(const fs::path &name)
    {
        if (name.empty() || name == "." || name == "..") return false;
        auto text = name.native();
#ifdef _WIN32
        // Win32 can silently strip dots/spaces or select an alternate stream.
        if (text.back() == L'.' || text.back() == L' ' || text.find(L':') != text.npos)
            return false;
#endif
        for (auto &c : text)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        for (const char *suffix : {".tmp", ".bak", ".look", ".look.pending", ".lock", ".retained"})
            if (text.ends_with(fs::path(suffix).native())) return false;
        return true;
    }
}

PlayerSaveSlot::~PlayerSaveSlot()
{
    // Never unlink. A contender may have opened this same inode already.
#ifdef _WIN32
    if (handle) CloseHandle(handle);
#else
    if (descriptor >= 0) close(descriptor);
#endif
}

PlayerSaveSlot::Claim PlayerSaveSlot::Acquire(const fs::path &requested)
{
    if (!path.empty() || !SlotName(requested.filename())) return Claim::UNAVAILABLE;
    std::error_code error;
    auto absolute = fs::absolute(requested, error);
    if (error) return Claim::UNAVAILABLE;
    fs::create_directories(absolute.parent_path(), error);
    if (error) return Claim::UNAVAILABLE;
    const auto parent = fs::canonical(absolute.parent_path(), error);
    if (error) return Claim::UNAVAILABLE;
    auto resolved = parent / absolute.filename();
#ifdef _WIN32
    // Refuse a short-name alias which would produce a different sibling lock.
    if (fs::exists(resolved, error))
    {
        const auto canonical = fs::canonical(resolved, error);
        if (error || CompareStringOrdinal(canonical.filename().c_str(), -1,
            resolved.filename().c_str(), -1, TRUE) != CSTR_EQUAL) return Claim::UNAVAILABLE;
    }
    if (error) return Claim::UNAVAILABLE;
#endif
    auto sibling = resolved;
    sibling += ".lock";
#ifdef _WIN32
    const HANDLE file = CreateFileW(sibling.c_str(), GENERIC_READ | GENERIC_WRITE, 0,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_SHARING_VIOLATION ? Claim::BUSY : Claim::UNAVAILABLE;
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(file, &info) || GetFileType(file) != FILE_TYPE_DISK ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
        info.nNumberOfLinks != 1 || info.nFileSizeHigh != 0 || info.nFileSizeLow != 0)
    {
        CloseHandle(file);
        return Claim::UNAVAILABLE;
    }
    handle = file;
#else
    const int file = open(sibling.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK, 0600);
    if (file < 0) return Claim::UNAVAILABLE;
    struct stat info{};
    if (fstat(file, &info) || !S_ISREG(info.st_mode) || info.st_nlink != 1 || info.st_size != 0)
    {
        close(file);
        return Claim::UNAVAILABLE;
    }
    if (flock(file, LOCK_EX | LOCK_NB))
    {
        const bool busy = errno == EWOULDBLOCK || errno == EAGAIN;
        close(file);
        return busy ? Claim::BUSY : Claim::UNAVAILABLE;
    }
    descriptor = file;
#endif
    path = std::move(resolved);
    return Claim::ACQUIRED;
}

bool PlayerSaveSlot::IsUnused() const
{
    if (path.empty()) return false;
    for (const char *suffix : {"", ".tmp", ".bak", ".tmp.retained", ".bak.retained", ".look", ".look.pending"})
        if (!Missing(path, suffix)) return false;
    return true;
}

fs::path PlayerSaveSlot::SourceSlot(fs::path candidate)
{
    if (candidate.extension() == ".retained") candidate.replace_extension();
    if (candidate.extension() == ".tmp" || candidate.extension() == ".bak")
        candidate.replace_extension();
    return candidate;
}

bool PlayerSaveSlot::RecoverCopy(World &staging, const fs::path &candidate, const fs::path &destination,
                                 bool copyLook, std::string &message, const std::string *expected)
{
    PlayerSaveSlot source, copy;
    std::error_code error;
    message = "Cannot reserve the source slot. Check the path and close any game using it.";
    if ((!candidate.parent_path().empty() && !fs::is_directory(candidate.parent_path(), error)) ||
        source.Acquire(SourceSlot(candidate)) != Claim::ACQUIRED) return false;

    const auto selected = PlayerSaveFileStore::Inspect(candidate);
    if (expected && (!selected.IsSuccess() || selected.SourceBytes() != *expected))
    {
        message = "Recovery file changed. Refresh the list and select it again.";
        return false;
    }
    message = "The selected file cannot restore a character in this world. The original files are unchanged.";
    if (!selected.IsSuccess() || !staging.StagePlayerCopy(selected).IsSuccess()) return false;
    message = "Choose a different, unused destination with no existing progress, appearance or recovery files.";
    if (copy.Acquire(destination) != Claim::ACQUIRED || !copy.IsUnused()) return false;

    message = "Cannot verify a new player copy. Keep the originals and inspect the destination before retrying.";
    if (!fs::copy_file(candidate, copy.Path(), fs::copy_options::none, error)) return false;
    const auto reopened = PlayerSaveFileStore::Inspect(copy.Path());
    if (!reopened.IsSuccess() || reopened.SourceBytes() != selected.SourceBytes()) return false;

    message = "Verified a new player copy. Original files preserved.";
    if (copyLook && (!Missing(source.Path(), ".look") || !Missing(source.Path(), ".look.pending")))
    {
        AppearanceProfile original(source.Path());
        AppearanceProfile recovered(copy.Path());
        if (!Missing(source.Path(), ".look.pending") || original.ReadOnly() ||
            !Missing(copy.Path(), ".look") || !recovered.Apply(original.Current()))
            message += " Appearance could not be copied safely. The player copy remains usable.";
        else message += " Copied the source slot's saved appearance.";
    }
    return true;
}
