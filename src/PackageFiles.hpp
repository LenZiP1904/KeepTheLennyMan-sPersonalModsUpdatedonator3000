#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#ifdef _WIN32
#include <Windows.h>
#endif

namespace updater::files {
namespace fs = std::filesystem;

// The incoming file is copied beside the destination before replacement. Both
// rename implementations therefore operate on one volume and preserve the old
// file if replacement fails. Temporary files never have a .geode extension.
inline std::error_code replace(fs::path const& incoming, fs::path const& target) {
    std::error_code ec;
    auto temporary = target;
    temporary += ".personal-updater-tmp";
    fs::copy_file(incoming, temporary, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        return ec;
    }
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), target.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        ec = std::error_code(GetLastError(), std::system_category());
#else
    fs::rename(temporary, target, ec);
#endif
    if (ec) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
    }
    return ec;
}

inline std::error_code write(fs::path const& path, std::string const& data) {
    auto temporary = path;
    temporary += ".writing";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        stream.write(data.data(), static_cast<std::streamsize>(data.size()));
        stream.flush();
        if (!stream) return std::make_error_code(std::errc::io_error);
    }
    auto ec = replace(temporary, path);
    std::error_code ignored;
    fs::remove(temporary, ignored);
    return ec;
}
} // namespace updater::files
