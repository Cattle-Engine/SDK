#pragma once

#include <filesystem>
#include <string>

namespace CESDK {
    // Extracts any format libarchive understands into an existing directory.
    bool ExtractArchive(
        const std::filesystem::path& archive_path,
        const std::filesystem::path& destination,
        std::string& error
    );
}
