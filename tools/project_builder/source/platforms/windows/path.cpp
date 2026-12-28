#include "platforms.hpp"

#include <windows.h>

#include <cstddef>
#include <vector>

namespace Platforms {
    std::string GetExecutablePath() {
        std::vector<wchar_t> buffer(512);
        while (true) {
            const DWORD length = GetModuleFileNameW(
                nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
            if (length == 0) return {};
            if (static_cast<std::size_t>(length) < buffer.size()) {
                const int required = WideCharToMultiByte(
                    CP_UTF8, 0, buffer.data(), static_cast<int>(length),
                    nullptr, 0, nullptr, nullptr);
                if (required <= 0) return {};

                std::string result(static_cast<std::size_t>(required), '\0');
                if (WideCharToMultiByte(
                        CP_UTF8, 0, buffer.data(), static_cast<int>(length),
                        result.data(), required, nullptr, nullptr) <= 0) {
                    return {};
                }
                return result;
            }
            buffer.resize(buffer.size() * 2);
        }
    }
}
