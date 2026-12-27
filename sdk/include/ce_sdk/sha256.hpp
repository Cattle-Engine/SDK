#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace CESDK {
    // Lowercase hex digest, or nullopt if the file could not be hashed.
    std::optional<std::string> Sha256File(const std::filesystem::path& path);
}
