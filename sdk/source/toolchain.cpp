#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <format>

#include "ce_sdk/toolchain.hpp"
#include "ce_sdk/constants.hpp"
#include "ce_sdk/installed_toolchains.hpp"
#include "ce_sdk/distribution_manifest.hpp"
#include "ce_sdk/archive.hpp"
#include "ce_sdk/http_client.hpp"
#include "ce_sdk/file_lock.hpp"
#include "ce_sdk/paths.hpp"
#include "ce_sdk/path_manager.hpp"
#include "ce_sdk/sha256.hpp"

#ifdef _WIN32
    #include <windows.h>
#elif defined(__linux__)
    #include <unistd.h>
#endif

namespace CESDK {
    namespace {
        std::filesystem::path GetUserDataDir() {
#ifdef _WIN32
            const wchar_t* app_data = _wgetenv(L"LOCALAPPDATA");

            if (!app_data || !*app_data) {
                throw std::runtime_error("LOCALAPPDATA is not defined");
            }

            return std::filesystem::path(app_data) / Constants::kApplicationDirName;

#elif defined(__linux__)
            const char* xdg_data = std::getenv("XDG_DATA_HOME");

            if (xdg_data && *xdg_data) {
                return std::filesystem::path(xdg_data) / Constants::kApplicationName;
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

        namespace fs = std::filesystem;

        int Fail(CLI::Output& out, const std::string& message, int code = 3) {
            out.Error(message);
            out.Flush(false);
            return code;
        }

        // Platform and version become directory names, so restrict them.
        bool IsSafeName(const std::string& name) {
            return !name.empty() && name.front() != '.' && name.back() != '.'
                && std::all_of(name.begin(), name.end(), [](unsigned char c) {
                    return std::isalnum(c) || c == '.' || c == '-' || c == '_' || c == '+';
                });
        }

        // A uniquely named scratch directory, deleted when it goes out of scope.
        class TempDir {
        public:
            explicit TempDir(const fs::path& parent) {
                const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
                mPath = parent / std::format(".tmp-{}", stamp);

                if (!fs::create_directory(mPath)) {
                    throw std::runtime_error("Temporary directory already exists");
                }
            }

            ~TempDir() {
                std::error_code ec;
                fs::remove_all(mPath, ec);
            }

            TempDir(const TempDir&) = delete;
            TempDir& operator=(const TempDir&) = delete;

            const fs::path& Path() const {
                return mPath;
            }

        private:
            fs::path mPath;
        };

        // Many packages wrap everything in one top-level folder; skip past it.
        fs::path PackageRoot(const fs::path& extracted) {
            fs::directory_iterator it(extracted);

            if (it == fs::directory_iterator{}) {
                return extracted;
            }

            const fs::directory_entry first = *it;

            if (++it == fs::directory_iterator{} && first.is_directory() && !first.is_symlink()) {
                return first.path();
            }

            return extracted;
        }

        // Compares digit runs as numbers, so that 1.10 is newer than 1.9.
        bool NaturalLess(const std::string& a, const std::string& b) {
            const auto digit = [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; };
            std::size_t i = 0, j = 0;

            while (i < a.size() && j < b.size()) {
                if (digit(a[i]) && digit(b[j])) {
                    std::size_t x = i, y = j;
                    while (x < a.size() && digit(a[x])) ++x;
                    while (y < b.size() && digit(b[y])) ++y;
                    while (i + 1 < x && a[i] == '0') ++i;
                    while (j + 1 < y && b[j] == '0') ++j;

                    if (x - i != y - j) return x - i < y - j;

                    const int order = a.compare(i, x - i, b, j, y - j);
                    if (order != 0) return order < 0;

                    i = x;
                    j = y;
                } else {
                    if (a[i] != b[j]) return a[i] < b[j];
                    ++i;
                    ++j;
                }
            }

            return a.size() - i < b.size() - j;
        }

        // A suffix such as -rc1 marks a pre-release, which is older than the release.
        bool VersionLess(const std::string& a, const std::string& b) {
            const auto dash_a = a.find('-');
            const auto dash_b = b.find('-');
            const std::string core_a = a.substr(0, dash_a);
            const std::string core_b = b.substr(0, dash_b);

            if (NaturalLess(core_a, core_b)) return true;
            if (NaturalLess(core_b, core_a)) return false;

            if (dash_a == std::string::npos) return false;
            if (dash_b == std::string::npos) return true;

            return NaturalLess(a.substr(dash_a), b.substr(dash_b));
        }

        // Only call while holding the lock, or a running install could lose its files.
        void RemoveStaleTempDirs(const fs::path& root) {
            std::error_code ec;
            std::vector<fs::path> stale;

            for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                if (ToUtf8(it->path().filename()).starts_with(".tmp-")) {
                    stale.push_back(it->path());
                }
            }

            for (const auto& path : stale) {
                fs::remove_all(path, ec);
            }
        }

        // Creates the data folders, locks them and clears leftovers.
        class RegistryLock {
        public:
            RegistryLock() : mLock(Prepare()) {
                RemoveStaleTempDirs(GetFullToolChainDir());
            }

        private:
            static fs::path Prepare() {
                fs::create_directories(GetFullToolChainDir());
                return GetUserDataDir() / ".lock";
            }

            FileLock mLock;
        };

        // Logs every 10%, or every 25 MiB if the size is unknown.
        HttpClient::Progress ReportProgress(CLI::Output& out) {
            return [&out, last = std::int64_t{0}](std::int64_t received, std::int64_t total) mutable {
                constexpr std::int64_t kMiB = 1024 * 1024;
                const std::int64_t step = total > 0 ? received * 10 / total : received / (25 * kMiB);

                if (step <= last) {
                    return;
                }

                last = step;
                out.Log(total > 0
                    ? std::format("Downloaded {}%", step * 10)
                    : std::format("Downloaded {} MiB", received / kMiB));
            };
        }

        bool SameDigest(const std::string& a, const std::string& b) {
            return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) {
                return std::tolower(x) == std::tolower(y);
            });
        }

        // Takes a toolchain off PATH. Succeeds if it was not on it.
        bool Deactivate(const std::string& platform, const std::string& version, bool& removed, std::string& error) {
            std::vector<PathEntry> entries;

            if (!LoadPathEntries(GetUserDataDir(), entries, error)) {
                return false;
            }

            auto after = entries;
            removed = std::erase_if(after, [&](const PathEntry& entry) {
                return entry.platform == platform && entry.version == version;
            }) > 0;

            return !removed || UpdatePath(GetUserDataDir(), entries, after, error);
        }

        auto FindInstalled(
            std::vector<InstalledToolchain>& toolchains,
            const std::string& platform,
            const std::string& version
        ) {
            return std::find_if(toolchains.begin(), toolchains.end(), [&](const InstalledToolchain& item) {
                return item.platform == platform && item.version == version;
            });
        }
    }

    std::string HostPlatform() {
#ifdef _WIN32
        const std::string system = "windows";
#else
        const std::string system = "linux";
#endif

        // The architecture this program was built for.
#if defined(__aarch64__) || defined(_M_ARM64)
        return system + "-arm64";
#else
        return system + "-x86_64";
#endif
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
                });
            }
        }

        out.Flush(true);
        return 0;
    }

    int InstallToolChain(const CLI::Arguments& args, CLI::Output& out) {
        try {
            const auto platform = args.Get<std::string>("platform");
            auto version = args.Get<std::string>("Version");

            if (!IsSafeName(platform) || !IsSafeName(version)) {
                return Fail(out, "A valid platform and version are required");
            }

            const RegistryLock lock;
            const fs::path registry = GetUserDataDir() / Constants::kLocalManifest;

            std::vector<InstalledToolchain> toolchains;
            std::string error;

            if (!LoadInstalledToolchains(toolchains, error, registry)) {
                return Fail(out, error);
            }

            auto manifest = FetchDistributionManifest(args.Get<std::string>("manifest_url"));

            if (!manifest.first) {
                return Fail(out, "Failed to get update manifest: " + manifest.second, 1);
            }

            const auto& entries = manifest.first->entries;
            auto release = entries.end();

            for (auto it = entries.begin(); it != entries.end(); ++it) {
                if (it->platform != platform) {
                    continue;
                }

                if (version == "latest") {
                    const bool stable = it->version.substr(0, it->version.find('+')).find('-') == std::string::npos;
                    if (stable && (release == entries.end() || VersionLess(release->version, it->version))) {
                        release = it;
                    }
                } else if (it->version == version) {
                    release = it;
                    break;
                }
            }

            if (release == entries.end()) {
                return Fail(out, std::format("No toolchain '{}' with version '{}' is available", platform, version));
            }

            // Resolves 'latest'; the manifest value is also used as a directory name.
            version = release->version;

            if (!IsSafeName(version)) {
                return Fail(out, "The manifest contains an invalid version");
            }

            if (FindInstalled(toolchains, platform, version) != toolchains.end()) {
                return Fail(out, std::format("Toolchain '{}' with version '{}' is already installed", platform, version));
            }

            const fs::path root = GetFullToolChainDir();
            const fs::path target = root / platform / version;

            if (fs::exists(target)) {
                return Fail(out, "Directory exists but is not registered, remove it first: " + ToUtf8(target));
            }

            // Staging lives beside the target so the final rename stays on one filesystem.
            const TempDir staging(root);
            const fs::path package = staging.Path() / "package";
            const fs::path extracted = staging.Path() / "files";

            out.Log("Downloading " + release->url);

            HttpClient http;
            const auto response = http.Download(release->url, package, ReportProgress(out));

            if (!response) {
                return Fail(out, "Download failed: " + http.LastError(), 1);
            }

            if (!response->Success()) {
                return Fail(out, std::format("Download failed with HTTP {}", response->status_code), 1);
            }

            const auto digest = Sha256File(package);

            if (!digest || !SameDigest(*digest, release->sha256)) {
                return Fail(out, "Checksum verification failed; nothing was installed");
            }

            out.Log("Extracting");
            fs::create_directory(extracted);

            if (!ExtractArchive(package, extracted, error)) {
                return Fail(out, error);
            }

            fs::create_directories(target.parent_path());
            fs::rename(PackageRoot(extracted), target);

            toolchains.push_back({version, platform, ToUtf8(target)});

            if (!SaveInstalledToolchains(toolchains, error, registry)) {
                std::error_code ec;
                fs::remove_all(target, ec);
                return Fail(out, error);
            }

            out.Log(std::format("Installed '{}' version '{}' to {}", platform, version, ToUtf8(target)));
            out.Flush(true);
            return 0;
        } catch (const std::exception& e) {
            return Fail(out, std::string("Install failed: ") + e.what());
        }
    }

    int UninstallToolChain(const CLI::Arguments& args, CLI::Output& out) {
        try {
            const auto platform = args.Get<std::string>("platform");
            const auto version = args.Get<std::string>("Version");

            const RegistryLock lock;
            const fs::path registry = GetUserDataDir() / Constants::kLocalManifest;

            std::vector<InstalledToolchain> toolchains;
            std::string error;

            if (!LoadInstalledToolchains(toolchains, error, registry)) {
                return Fail(out, error);
            }

            const auto found = FindInstalled(toolchains, platform, version);

            if (found == toolchains.end()) {
                return Fail(out, std::format("Toolchain '{}' with version '{}' is not installed", platform, version));
            }

            const fs::path target = FromUtf8(found->install_path);
            toolchains.erase(found);

            if (!fs::exists(target)) {
                if (!SaveInstalledToolchains(toolchains, error, registry)) {
                    return Fail(out, error);
                }
            } else {
                const fs::path root = GetFullToolChainDir();

                // Never delete outside our own directory, even if the registry says so.
                const fs::path relative = fs::weakly_canonical(target).lexically_relative(fs::weakly_canonical(root));

                if (relative.empty() || relative == "." || *relative.begin() == "..") {
                    return Fail(out, "Refusing to delete a directory outside the toolchain folder: " + ToUtf8(target));
                }

                // Move out of the way first: if the toolchain is in use, this
                // fails before anything has been deleted.
                const TempDir trash(root);
                const fs::path moved = trash.Path() / "removed";
                fs::rename(target, moved);

                if (!SaveInstalledToolchains(toolchains, error, registry)) {
                    fs::rename(moved, target);
                    return Fail(out, error);
                }

                std::error_code ec;
                fs::remove(target.parent_path(), ec); // Only succeeds if empty.
            }

            bool removed = false;

            if (!Deactivate(platform, version, removed, error)) {
                return Fail(out, "Uninstalled, but could not update PATH: " + error);
            }

            out.Log(std::format("Uninstalled '{}' version '{}'", platform, version));
            out.Flush(true);
            return 0;
        } catch (const std::exception& e) {
            return Fail(out, std::string("Uninstall failed: ") + e.what());
        }
    }

    int AddToolChainToPath(const CLI::Arguments& args, CLI::Output& out) {
        try {
            const auto platform = args.Get<std::string>("platform");
            const auto version = args.Get<std::string>("Version");

            const RegistryLock lock;
            const fs::path data = GetUserDataDir();

            std::vector<InstalledToolchain> toolchains;
            std::vector<PathEntry> entries;
            std::vector<std::string> directories;
            std::string error;

            if (!LoadInstalledToolchains(toolchains, error, data / Constants::kLocalManifest)) {
                return Fail(out, error);
            }

            const auto found = FindInstalled(toolchains, platform, version);

            if (found == toolchains.end()) {
                return Fail(out, std::format("Toolchain '{}' with version '{}' is not installed", platform, version));
            }

            if (!ReadPathFile(FromUtf8(found->install_path), directories, error)
                || !LoadPathEntries(data, entries, error)) {
                return Fail(out, error);
            }

            // Only one version per platform is active at a time.
            auto after = entries;
            std::erase_if(after, [&](const PathEntry& entry) { return entry.platform == platform; });
            after.insert(after.begin(), {version, platform, directories});

            if (!UpdatePath(data, entries, after, error)) {
                return Fail(out, error);
            }

            for (const auto& directory : directories) {
                out.Log("Added to PATH: " + directory);
            }

#ifdef _WIN32
            out.Log("Open a new terminal to use it");
#else
            out.Log("Add the following line to your shell profile, then open a new terminal:");
            out.Log("");

            out.Log("Bash (~/.bashrc):");
            out.Log("  echo '. \"" + ToUtf8(data / "env.sh") + "\"' >> ~/.bashrc");

            out.Log("Zsh (~/.zshrc):");
            out.Log("  echo '. \"" + ToUtf8(data / "env.sh") + "\"' >> ~/.zshrc");

            out.Log("Other POSIX shells (e.g. ~/.profile):");
            out.Log("  echo '. \"" + ToUtf8(data / "env.sh") + "\"' >> ~/.profile");

            out.Log("");
            out.Log("For the current terminal, run:");
            out.Log("  . \"" + ToUtf8(data / "env.sh") + "\"");

            out.Log("");
            out.Log("Note: Fish is not currently supported.");
#endif
            out.Flush(true);
            return 0;
        } catch (const std::exception& e) {
            return Fail(out, std::string("Failed to add to PATH: ") + e.what());
        }
    }

    int RemoveToolChainFromPath(const CLI::Arguments& args, CLI::Output& out) {
        try {
            const auto platform = args.Get<std::string>("platform");
            const auto version = args.Get<std::string>("Version");

            const RegistryLock lock;
            std::string error;
            bool removed = false;

            if (!Deactivate(platform, version, removed, error)) {
                return Fail(out, error);
            }

            if (!removed) {
                return Fail(out, std::format("Toolchain '{}' with version '{}' is not on PATH", platform, version));
            }

            out.Log("Removed from PATH. Open a new terminal to apply");
            out.Flush(true);
            return 0;
        } catch (const std::exception& e) {
            return Fail(out, std::string("Failed to remove from PATH: ") + e.what());
        }
    }
}
