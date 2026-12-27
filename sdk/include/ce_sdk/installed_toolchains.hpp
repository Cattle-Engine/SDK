#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>

#include <yaml-cpp/yaml.h>

namespace CESDK {
    struct InstalledToolchain {
        std::string version;
        std::string platform;
        std::string install_path;
    };

    struct InstallationManifest {
        uint32_t manifest_version = 1;
        std::vector<InstalledToolchain> toolchains;
    };

    bool LoadInstalledToolchains(
        std::vector<InstalledToolchain>& toolchains,
        std::string& error,
        std::filesystem::path manifest_path
    );

    bool SaveInstalledToolchains(
        const std::vector<InstalledToolchain>& toolchains,
        std::string& error,
        const std::filesystem::path& manifest_path
    );
}

namespace YAML {
    template <>
    struct convert<CESDK::InstalledToolchain> {
        static bool decode(const Node& node, CESDK::InstalledToolchain& rhs) {
            if (!node.IsMap() || node.size() != 3) {
                return false;
            }

            const Node version = node["version"];
            const Node platform = node["platform"];
            const Node install_path = node["install_path"];

            if (!version || !platform || !install_path) {
                return false;
            }

            if (!version.IsScalar() || !platform.IsScalar() || !install_path.IsScalar()) {
                return false;
            }

            rhs.version = version.as<std::string>();
            rhs.platform = platform.as<std::string>();
            rhs.install_path = install_path.as<std::string>();

            return !rhs.version.empty()
                && !rhs.platform.empty()
                && !rhs.install_path.empty();
        }
    };

    template <>
    struct convert<CESDK::InstallationManifest> {
        static bool decode(const Node& node, CESDK::InstallationManifest& rhs) {
            if (!node.IsMap() || node.size() != 2) {
                return false;
            }

            const Node manifest_version = node["manifest_version"];
            const Node toolchains = node["toolchains"];

            if (!manifest_version || !toolchains) {
                return false;
            }

            if (!manifest_version.IsScalar() || !toolchains.IsSequence()) {
                return false;
            }

            rhs.manifest_version = manifest_version.as<uint32_t>();
            rhs.toolchains = toolchains.as<std::vector<CESDK::InstalledToolchain>>();

            return true;
        }
    };
}