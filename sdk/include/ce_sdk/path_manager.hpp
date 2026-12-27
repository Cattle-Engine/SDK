#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace CESDK {
    // A toolchain on PATH, with the UTF-8 directories that were added for it.
    struct PathEntry {
        std::string version;
        std::string platform;
        std::vector<std::string> directories;
    };

    // Reads <toolchain>/path.yaml and resolves its entries to directories.
    bool ReadPathFile(const std::filesystem::path& toolchain, std::vector<std::string>& directories, std::string& error);

    bool LoadPathEntries(const std::filesystem::path& data_dir, std::vector<PathEntry>& entries, std::string& error);

    // Saves the new list and updates the user's PATH to match it.
    bool UpdatePath(
        const std::filesystem::path& data_dir,
        const std::vector<PathEntry>& before,
        const std::vector<PathEntry>& after,
        std::string& error
    );
}
