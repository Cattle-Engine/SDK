#pragma once

#include <string>
#include <vector>

#include <ce_cli/application.hpp>

namespace CESDK {
    struct DistributionManifest {
        struct ReleaseEntry {
            std::string version;
            std::string platform;
            std::string url;
        };

        std::vector<ReleaseEntry> entries;
    };

     
}