#include "ce_sdk/path_manager.hpp"

#include <algorithm>
#include <fstream>

#include <yaml-cpp/yaml.h>

#include "ce_sdk/paths.hpp"

#ifdef _WIN32
    #include <windows.h>
#endif

namespace CESDK {
    namespace {
        namespace fs = std::filesystem;

        bool WriteAtomically(const fs::path& path, const std::string& text, std::string& error) {
            fs::path temporary = path;
            temporary += ".tmp";

            std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
            file << text;
            file.close();

            std::error_code ec;

            if (file) {
                fs::rename(temporary, path, ec);
            }

            if (!file || ec) {
                error = "Failed to write " + ToUtf8(path);
                fs::remove(temporary, ec);
                return false;
            }

            return true;
        }

        bool SavePathEntries(const fs::path& data_dir, const std::vector<PathEntry>& entries, std::string& error) {
            YAML::Node list(YAML::NodeType::Sequence);

            for (const auto& entry : entries) {
                YAML::Node node;
                node["version"] = entry.version;
                node["platform"] = entry.platform;
                node["directories"] = entry.directories;
                list.push_back(node);
            }

            return WriteAtomically(data_dir / "path_entries.yaml", YAML::Dump(list) + "\n", error);
        }

#ifdef _WIN32
        // Edits the current user's PATH in the registry. No admin rights needed.
        bool ApplyPath(
            const fs::path&,
            const std::vector<PathEntry>& before,
            const std::vector<PathEntry>& after,
            std::string& error
        ) {
            HKEY key = nullptr;

            if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_QUERY_VALUE | KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
                error = "Failed to open the user environment";
                return false;
            }

            const auto fail = [&](const char* message) {
                RegCloseKey(key);
                error = message;
                return false;
            };

            constexpr DWORD flags = RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND;
            DWORD type = REG_EXPAND_SZ;
            DWORD bytes = 0;
            std::wstring current;

            LSTATUS status = RegGetValueW(key, nullptr, L"Path", flags, &type, nullptr, &bytes);

            if (status == ERROR_SUCCESS) {
                current.resize(bytes / sizeof(wchar_t));
                status = RegGetValueW(key, nullptr, L"Path", flags, &type, current.data(), &bytes);
                current.resize(std::wcslen(current.c_str()));
            }

            // Carrying on after a failed read would overwrite the user's PATH.
            if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND) {
                return fail("Failed to read the user PATH");
            }

            std::vector<std::wstring> ours;

            for (const auto* entries : {&before, &after}) {
                for (const auto& entry : *entries) {
                    for (const auto& directory : entry.directories) {
                        ours.push_back(FromUtf8(directory).wstring());
                    }
                }
            }

            std::wstring updated;

            const auto append = [&updated](const std::wstring& part) {
                if (!updated.empty()) {
                    updated += L';';
                }
                updated += part;
            };

            for (const auto& entry : after) {
                for (const auto& directory : entry.directories) {
                    append(FromUtf8(directory).wstring());
                }
            }

            // Keep everything that we did not add.
            for (std::size_t start = 0; start < current.size();) {
                const std::size_t end = std::min(current.find(L';', start), current.size());
                const std::wstring part = current.substr(start, end - start);

                if (!part.empty() && std::find(ours.begin(), ours.end(), part) == ours.end()) {
                    append(part);
                }

                start = end + 1;
            }

            const auto size = static_cast<DWORD>((updated.size() + 1) * sizeof(wchar_t));

            if (RegSetValueExW(key, L"Path", 0, type, reinterpret_cast<const BYTE*>(updated.c_str()), size) != ERROR_SUCCESS) {
                return fail("Failed to write the user PATH");
            }

            RegCloseKey(key);

            // Tells Explorer to reload, so that new terminals see the change.
            SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                reinterpret_cast<LPARAM>(L"Environment"), SMTO_ABORTIFHUNG, 5000, nullptr);

            return true;
        }
#else
        std::string Quote(const std::string& value) {
            std::string quoted = "'";

            for (const char c : value) {
                if (c == '\'') {
                    quoted += "'\\''";
                } else {
                    quoted += c;
                }
            }

            return quoted + "'";
        }

        // A program cannot change its parent shell, so we generate a script
        // that the user's shell profile sources.
        bool ApplyPath(
            const fs::path& data_dir,
            const std::vector<PathEntry>&,
            const std::vector<PathEntry>& after,
            std::string& error
        ) {
            std::string script = "# Generated by CE SDK. Do not edit.\n";

            for (const auto& entry : after) {
                // Reversed, so that the first directory listed ends up first.
                for (auto it = entry.directories.rbegin(); it != entry.directories.rend(); ++it) {
                    const std::string directory = Quote(*it);
                    script += "case \":$PATH:\" in *:" + directory + ":*) ;; *) PATH="
                        + directory + "${PATH:+:$PATH} ;; esac\n";
                }
            }

            script += "export PATH\n";

            return WriteAtomically(data_dir / "env.sh", script, error);
        }
#endif
    }

    bool ReadPathFile(const fs::path& toolchain, std::vector<std::string>& directories, std::string& error) {
        try {
            std::ifstream file(toolchain / "path.yaml");

            if (!file) {
                error = "This toolchain has no path.yaml";
                return false;
            }

            const YAML::Node paths = YAML::Load(file)["paths"];

            if (!paths || !paths.IsSequence() || paths.size() == 0) {
                error = "path.yaml needs a non-empty 'paths' list";
                return false;
            }

            const fs::path root = fs::canonical(toolchain);
            directories.clear();

            for (const auto& item : paths) {
                const fs::path relative = FromUtf8(item.as<std::string>());
                std::error_code ec;
                fs::path resolved = fs::canonical(root / relative, ec);

                // Check after resolving, so symlinks and '..' cannot escape.
                const fs::path inside = resolved.lexically_relative(root);

                if (relative.has_root_path() || ec || inside.empty() || *inside.begin() == "..") {
                    error = "path.yaml entry is missing or outside the toolchain: " + ToUtf8(relative);
                    return false;
                }

                // PATH holds directories, so a listed file adds its folder.
                if (!fs::is_directory(resolved)) {
                    resolved = resolved.parent_path();
                }

                const std::string directory = ToUtf8(resolved);
#ifdef _WIN32
                const char* forbidden = ";\r\n";
#else
                const char* forbidden = ":\r\n";
#endif

                if (directory.find_first_of(forbidden) != std::string::npos) {
                    error = "Directory cannot be added to PATH: " + directory;
                    return false;
                }

                if (std::find(directories.begin(), directories.end(), directory) == directories.end()) {
                    directories.push_back(directory);
                }
            }

            return true;
        } catch (const std::exception& e) {
            error = "Invalid path.yaml: " + std::string(e.what());
            return false;
        }
    }

    bool LoadPathEntries(const fs::path& data_dir, std::vector<PathEntry>& entries, std::string& error) {
        entries.clear();

        try {
            const fs::path path = data_dir / "path_entries.yaml";

            if (!fs::exists(path)) {
                return true;
            }

            std::ifstream file(path);

            if (!file) {
                error = "Failed to open path_entries.yaml";
                return false;
            }

            for (const auto& node : YAML::Load(file)) {
                entries.push_back({
                    node["version"].as<std::string>(),
                    node["platform"].as<std::string>(),
                    node["directories"].as<std::vector<std::string>>()
                });
            }

            return true;
        } catch (const std::exception& e) {
            error = "Failed to load path_entries.yaml: " + std::string(e.what());
            return false;
        }
    }

    bool UpdatePath(
        const fs::path& data_dir,
        const std::vector<PathEntry>& before,
        const std::vector<PathEntry>& after,
        std::string& error
    ) {
        if (!SavePathEntries(data_dir, after, error)) {
            return false;
        }

        if (!ApplyPath(data_dir, before, after, error)) {
            std::string ignored;
            SavePathEntries(data_dir, before, ignored);
            return false;
        }

        return true;
    }
}
