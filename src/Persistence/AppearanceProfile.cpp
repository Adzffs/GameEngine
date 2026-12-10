#include "../Player/CharacterAppearance.h"
#include <fstream>
#include <string>
#include <system_error>

namespace
{
    namespace fs = std::filesystem;
    constexpr std::string_view prefix = "EMBERVALE_LOOK_1 ";
    constexpr auto size = prefix.size() + CharacterAppearance::Count + 1;
    static_assert([]{ for (int n : CharacterAppearance::Sizes) if (n < 1 || n > 10) return false; return true; }());

    std::string Encode(const CharacterAppearance &value)
    {
        std::string bytes(prefix);
        for (int v : value.ids) bytes.push_back(static_cast<char>('0' + v));
        return bytes + '\n';
    }

    bool Read(const fs::path &path, CharacterAppearance &value, bool &present)
    {
        std::error_code error;
        const auto status = fs::symlink_status(path, error);
        present = status.type() != fs::file_type::not_found;
        if (!present) return !error || error == std::errc::no_such_file_or_directory;
        if (error || !fs::is_regular_file(status) || fs::hard_link_count(path, error) != 1 || error)
            return false;
        std::ifstream input(path, std::ios::binary);
        std::array<char, size + 1> bytes{};
        input.read(bytes.data(), bytes.size());
        if (input.bad() || !input.eof() || input.gcount() != size ||
            std::string_view(bytes.data(), prefix.size()) != prefix || bytes[size-1] != '\n')
            return false;
        CharacterAppearance decoded;
        for (int i = 0; i < CharacterAppearance::Count; ++i)
            decoded.ids[i] = bytes[prefix.size() + i] - '0';
        if (!decoded.Valid()) return false;
        value = decoded;
        return true;
    }
}

AppearanceProfile::AppearanceProfile(std::optional<fs::path> save) : target(std::move(save))
{
    if (!target) return;
    *target += ".look";
    readable = Read(*target, current, existed);
}

bool AppearanceProfile::Apply(const CharacterAppearance &value)
{
    if (!value.Valid() || !readable) return false;
    if (target)
    {
        std::error_code error;
        if (!target->parent_path().empty()) fs::create_directories(target->parent_path(), error);
        if (error) return false;
        // A directory created by this writer reserves staging exclusively. Never
        // truncate, promote or clean up another writer's files after a crash.
        auto staging = *target;
        staging += ".pending";
        if (!fs::create_directory(staging, error)) return false;
        const auto pending = staging / "appearance";
        bool success = false;
        CharacterAppearance previous;
        bool present = false;
        if (Read(*target, previous, present) && present == existed && previous == current)
        {
            std::ofstream file(pending, std::ios::binary);
            file << Encode(value);
            file.close();
            CharacterAppearance verified;
            bool written = false;
            if (file && Read(pending, verified, written) && written && verified == value)
            {
                fs::rename(pending, *target, error);
                success = !error;
            }
        }
        if (!success) fs::remove(pending, error);
        fs::remove(staging, error);
        if (!success) return false;
        existed = true;
    }
    current = value;
    return true;
}
