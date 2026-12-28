#include "platforms.hpp"

#include <mach-o/dyld.h>

#include <cstdint>
#include <vector>

namespace Platforms {
    std::string GetExecutablePath() {
        std::uint32_t size = 0;
        _NSGetExecutablePath(nullptr, &size);  // reports the size needed
        std::vector<char> buffer(size);
        if (_NSGetExecutablePath(buffer.data(), &size) != 0) return {};
        return std::string(buffer.data());
    }
}
