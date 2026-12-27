#include <filesystem>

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
            YAML::Node node = YAML::LoadFile(manifest_path.string());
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
}