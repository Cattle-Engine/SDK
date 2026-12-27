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
        std::string sha256;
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
            if (!node.IsMap() || node.size() != 4) {
                return false;
            }

            const Node version = node["version"];
            const Node platform = node["platform"];
            const Node url = node["url"];
            const Node sha256 = node["sha256"];

            if (!version || !platform || !url || !sha256) {
                return false;
            }

            if (!version.IsScalar() || !platform.IsScalar() || !url.IsScalar() || !sha256.IsScalar()) {
                return false;
            }

            rhs.version = version.as<std::string>();
            rhs.platform = platform.as<std::string>();
            rhs.url = url.as<std::string>();
            rhs.sha256 = sha256.as<std::string>();

            return !rhs.version.empty()
                && !rhs.platform.empty()
                && !rhs.url.empty()
                && rhs.url.starts_with("https://")
                && rhs.sha256.size() == 64
                && rhs.sha256.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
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