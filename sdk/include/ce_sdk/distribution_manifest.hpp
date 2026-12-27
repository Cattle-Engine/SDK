#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <yaml-cpp/yaml.h>

#include "ce_sdk/result.hpp"

namespace CESDK {
    struct Toolchain {
        std::string version;
        std::string platform;
        std::string url;
    };

    struct DistributionManifest {
        uint32_t manifest_version;
        std::vector<Toolchain> entries;
    };

    Result<DistributionManifest> FetchDistributionManifest(const std::string& url);
}

namespace YAML {
    template <>
    struct convert<CESDK::Toolchain> {
        static bool decode(const Node& node, CESDK::Toolchain& rhs) {
            if (!node.IsMap() || node.size() != 3) {
                return false;
            }

            const Node version = node["version"];
            const Node platform = node["platform"];
            const Node url = node["url"];

            if (!version || !platform || !url) {
                return false;
            }

            if (!version.IsScalar() || !platform.IsScalar() || !url.IsScalar()) {
                return false;
            }

            rhs.version = version.as<std::string>();
            rhs.platform = platform.as<std::string>();
            rhs.url = url.as<std::string>();

            return !rhs.version.empty()
                && !rhs.platform.empty()
                && !rhs.url.empty()
                && rhs.url.starts_with("https://");
        }
    };

    template <>
    struct convert<CESDK::DistributionManifest> {
        static bool decode(const Node& node, CESDK::DistributionManifest& rhs) {
            if (!node.IsMap() || node.size() != 2) {
                return false;
            }

            const Node manifest_version = node["manifest_version"];
            const Node releases = node["releases"];

            if (!manifest_version || !releases) {
                return false;
            }

            if (!manifest_version.IsScalar() || !releases.IsSequence()) {
                return false;
            }

            rhs.manifest_version = manifest_version.as<uint32_t>();

            if (releases.size() == 0) {
                return false;
            }

            rhs.entries = releases.as<std::vector<CESDK::Toolchain>>();

            return true;
        }
    };
}