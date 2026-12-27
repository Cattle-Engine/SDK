#pragma once

#include <filesystem>
#include <string>

namespace CESDK {
    // The registry and messages use UTF-8; path::string() is not UTF-8 on Windows.
    inline std::string ToUtf8(const std::filesystem::path& path) {
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
    }

    inline std::filesystem::path FromUtf8(const std::string& text) {
        return std::filesystem::path(std::u8string(text.begin(), text.end()));
    }
}
