#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>

#include "ce_sdk/toolchain.hpp"
#include "ce_sdk/constants.hpp"
#include "ce_sdk/installed_toolchains.hpp"
#include "ce_sdk/distribution_manifest.hpp"

#ifdef _WIN32
    #include <windows.h>
#elif defined(__linux__)
    #include <unistd.h>
#endif

namespace CESDK {
    namespace {
        std::filesystem::path GetUserDataDir() {
#ifdef _WIN32
            const char* app_data = std::getenv("LOCALAPPDATA");

            if (!app_data || !*app_data) {
                throw std::runtime_error("LOCALAPPDATA is not defined");
            }

            return std::filesystem::path(app_data) / Constants::kApplicationDirName;

#elif defined(__linux__)
            const char* xdg_data = std::getenv("XDG_DATA_HOME");

            if (xdg_data && *xdg_data) {
                return std::filesystem::path(xdg_data) / "ce-sdk";
            }

            const char* home = std::getenv("HOME");

            if (!home || !*home) {
                throw std::runtime_error("HOME is not defined");
            }

            return std::filesystem::path(home) / ".local" / "share" / Constants::kApplicationName;

#else
            throw std::runtime_error("Unsupported platform");
#endif
        }

        std::filesystem::path GetFullToolChainDir() {
            return GetUserDataDir() / Constants::kToolchainDirName;
        }
    }

    int ListAvaibleToolchains(const CLI::Arguments& args, CLI::Output& out) {
        bool available = args.HasFlag("available");
        bool installed = args.HasFlag("installed");

        // Default to installed if neither was specified.
        if (!available && !installed) {
            installed = true;
        }

        if (installed) {
            std::vector<InstalledToolchain> toolchains;
            std::string error;

            bool worked = LoadInstalledToolchains(toolchains, error, GetUserDataDir() / Constants::kLocalManifest);
            if (!worked) {
                out.Error(error);
                out.Flush(false);
                return 2;
            }

            if (toolchains.empty()) {
                out.Log("No locally installed toolchains");
            } else {
                out.Log("Installed toolchains");
                for (const auto& item : toolchains) {
                    out.Row({
                    {"Platform", item.platform},
                    {"Version", item.version},
                    {"Install_Dir", item.install_path},
                    });
                }
            }
        }

        if (available) {
            auto manifest = CESDK::FetchDistributionManifest(
                args.Get<std::string>("manifest_url")
            );

            if (!manifest.first) {
                out.Error("Failed to get update manifest: " + manifest.second);
                out.Flush(false);
                return 1;
            }

            out.Log("Available online toolchains");

            for (const auto& item : manifest.first->entries) {
                out.Row({
                    {"Platform", item.platform},
                    {"Version", item.version},
                    {"URL", item.url},
                    {"Status", "Available"},
                });
            }
        }

        out.Flush(true);
        return 0;
    }

    int InstallToolChain(const CLI::Arguments& args, CLI::Output& out) {

    }
}