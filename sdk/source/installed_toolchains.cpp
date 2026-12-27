#include <filesystem>
#include <fstream>

#include "ce_sdk/installed_toolchains.hpp"

namespace CESDK {
    bool LoadInstalledToolchains(
        std::vector<InstalledToolchain>& toolchains,
        std::string& error,
        std::filesystem::path manifest_path
    ) {
        std::error_code ec;

        if (!std::filesystem::exists(manifest_path, ec)) {
            if (ec) {
                error = "Failed to check installed toolchains manifest: " + ec.message();
                return false;
            }

            // No registry means no toolchains are installed.
            toolchains.clear();
            return true;
        }

        try {
            std::ifstream input(manifest_path);

            if (!input) {
                error = "Failed to open installed toolchains manifest";
                return false;
            }

            YAML::Node node = YAML::Load(input);
            InstallationManifest manifest = node.as<InstallationManifest>();

            if (manifest.manifest_version != 1) {
                error = "Unsupported installed toolchains manifest version";
                return false;
            }

            toolchains = std::move(manifest.toolchains);
            return true;
        }
        catch (const std::exception& e) {
            error = "Failed to load installed toolchains: " + std::string(e.what());
            return false;
        }
    }

    bool SaveInstalledToolchains(
        const std::vector<InstalledToolchain>& toolchains,
        std::string& error,
        const std::filesystem::path& manifest_path
    ) {
        YAML::Node list(YAML::NodeType::Sequence);

        for (const auto& item : toolchains) {
            YAML::Node node;
            node["version"] = item.version;
            node["platform"] = item.platform;
            node["install_path"] = item.install_path;
            list.push_back(node);
        }

        YAML::Node root;
        root["manifest_version"] = 1;
        root["toolchains"] = list;

        // Write a temporary file and rename it, so a crash cannot truncate the registry.
        std::filesystem::path temporary = manifest_path;
        temporary += ".tmp";

        std::error_code ec;
        std::ofstream file(temporary, std::ios::trunc);
        file << YAML::Dump(root) << '\n';
        file.close();

        if (!file) {
            error = "Failed to write installed toolchains manifest";
            std::filesystem::remove(temporary, ec);
            return false;
        }

        std::filesystem::rename(temporary, manifest_path, ec);

        if (ec) {
            error = "Failed to replace installed toolchains manifest: " + ec.message();
            std::filesystem::remove(temporary, ec);
            return false;
        }

        return true;
    }
}
