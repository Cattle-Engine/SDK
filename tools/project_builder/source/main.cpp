#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <ce_cli/application.hpp>
#include <yaml-cpp/yaml.h>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#else
  #include <sys/wait.h>
  #include <unistd.h>
#endif

#include "platforms.hpp"
#include "ce_common/ce_project_manifest.hpp"
#include "gameinfo.hpp"

namespace FS = std::filesystem;

namespace {

constexpr std::string_view kVersionText = "0.1.0";
constexpr uint32_t kSupportedManifestVersion = 1;
constexpr const char* kProjectManifestName = "ce_project.yaml";
constexpr const char* kSdkManifestName = "installed_toolchains.yaml";
constexpr const char* kSdkDirName = "ce_sdk_manager";
constexpr const char* kSdkToolchainsDirName = "toolchains";
constexpr const char* kRecipeName = "ce_build.yaml";
constexpr uint32_t kSupportedRecipeVersion = 1;
constexpr const char* kRecipesDirName = "build_recipes";
constexpr const char* kTemplatesManifestName = "templates.yaml";

using ProjectManifest = CE::Editor::ProjectManifest;

struct CEBuildInfo {
    ProjectManifest manifest;
    CE::GameInfo gameinfo;
    std::string recipe;     // name of a recipe in build_recipes
    std::string toolchain;  // exact version, or "latest"
};

struct TemplateInfo {
    std::string id;
    std::string description;
    FS::path directory;
};

template <typename T>
T Required(const YAML::Node& node, const char* key) {
    const YAML::Node value = node[key];
    if (!value) {
        throw std::runtime_error(std::string("missing required key '") + key + "'");
    }
    return value.as<T>();
}

template <typename T>
T Optional(const YAML::Node& node, const char* key, T fallback) {
    const YAML::Node value = node[key];
    return value ? value.as<T>() : fallback;
}

// The registry and GetExecutablePath() are UTF-8, which Windows would otherwise
// read as the local code page.
FS::path FromUtf8(const std::string& text) {
    return FS::path(std::u8string(text.begin(), text.end()));
}

FS::path ExeDir() {
    FS::path executable = FromUtf8(Platforms::GetExecutablePath());
    if (executable.empty()) {
        throw std::runtime_error("could not determine executable path");
    }
    return executable.parent_path();
}

std::string CurrentPlatform() {
#if defined(_WIN32)
  #if defined(_M_ARM64) || defined(__aarch64__)
    return "windows-arm64";
  #else
    return "windows-x86_64";
  #endif
#elif defined(__APPLE__)
  #if defined(__aarch64__) || defined(__arm64__)
    return "macos-arm64";
  #else
    return "macos-x86_64";
  #endif
#elif defined(__linux__)
  #if defined(__aarch64__)
    return "linux-arm64";
  #else
    return "linux-x86_64";
  #endif
#else
    return "unknown";
#endif
}

const std::vector<std::string>& KnownPlatforms() {
    static const std::vector<std::string> platforms = {
        "windows-x86_64", "windows-arm64",
        "macos-x86_64", "macos-arm64",
        "linux-x86_64", "linux-arm64",
    };
    return platforms;
}

bool IsSafeRelativePath(const FS::path& path) {
    if (path.empty() || path.is_absolute() || path.has_root_name() ||
        path.has_root_directory()) {
        return false;
    }
    for (const auto& component : path) {
        if (component == "..") return false;
    }
    return true;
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
    const auto dashA = a.find('-');
    const auto dashB = b.find('-');
    const std::string coreA = a.substr(0, dashA);
    const std::string coreB = b.substr(0, dashB);

    if (NaturalLess(coreA, coreB)) return true;
    if (NaturalLess(coreB, coreA)) return false;

    if (dashA == std::string::npos) return false;
    if (dashB == std::string::npos) return true;

    return NaturalLess(a.substr(dashA), b.substr(dashB));
}

// -rc1, -beta and the like. Anything after '+' is build metadata, so ignore it.
bool IsPreRelease(const std::string& version) {
    return version.substr(0, version.find('+')).find('-') != std::string::npos;
}

std::string ToLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

CE::Common::WindowMode ParseWindowMode(const std::string& text) {
    const std::string value = ToLower(text);
    if (value == "fullscreen") return CE::Common::WindowMode::Fullscreen;
    if (value == "borderless") return CE::Common::WindowMode::Borderless;
    if (value == "windowed") return CE::Common::WindowMode::Windowed;
    throw std::runtime_error("window_mode must be fullscreen, borderless or windowed");
}

CE::GameInfo ParseGameInfo(const YAML::Node& node) {
    CE::GameInfo game{};
    game.game_name = Required<std::string>(node, "game_name");
    game.game_version = Required<std::string>(node, "game_version");
    game.game_package_id = Required<std::string>(node, "package_id");
    game.startupFileName = Required<std::string>(node, "startup_file");
    game.windowWidth = Required<int>(node, "window_width");
    game.windowHeight = Required<int>(node, "window_height");
    game.windowTitle = Required<std::string>(node, "window_title");
    game.maxFPS = Required<int>(node, "max_fps");
    game.rendererName = Required<std::string>(node, "renderer");
    game.enableVSync = Required<bool>(node, "vsync");
    game.windowMode = ParseWindowMode(Required<std::string>(node, "window_mode"));
    game.resizableWindow = Required<bool>(node, "resizable");
    game.windowIcon = Optional<std::string>(node, "window_icon", "");
    game.pauseRenderingWhenFocusLostInWindowedMode =
        Optional<bool>(node, "no_render_on_focus_lost", false);
    game.pauseUpdateWhenFocusLost = Optional<bool>(node, "no_update_on_focus_lost", false);
    game.minWindowWidth = Required<int>(node, "min_window_width");
    game.minWindowHeight = Required<int>(node, "min_window_height");
    game.maxWindowWidth = Required<int>(node, "max_window_width");
    game.maxWindowHeight = Required<int>(node, "max_window_height");
    return game;
}

std::string ValidateGameInfo(const CE::GameInfo& game) {
    const std::string& id = game.game_package_id;
    if (id.empty() || id.front() == '.' || id.back() == '.' ||
        id.find("..") != std::string::npos) {
        return "package_id must not be empty, start/end with '.', or contain '..'";
    }
    for (unsigned char ch : id) {
        if (!(std::isalnum(ch) || ch == '.' || ch == '_' || ch == '-')) {
            return "package_id may only contain ASCII letters, digits, '.', '_' and '-'";
        }
    }
    if (game.game_name.empty()) return "game_name must not be empty";
    if (game.game_version.empty()) return "game_version must not be empty";
    if (game.startupFileName.empty()) return "startup_file must not be empty";
    if (game.windowWidth <= 0 || game.windowHeight <= 0) return "window size must be positive";
    if (game.maxFPS <= 0) return "max_fps must be positive";

    const std::string renderer = ToLower(game.rendererName);
    if (renderer != "vulkan" && renderer != "software") {
        return "renderer must be Vulkan or Software";
    }
    if (game.minWindowWidth < 0 || game.minWindowHeight < 0 ||
        game.maxWindowWidth < 0 || game.maxWindowHeight < 0) {
        return "min/max window sizes must not be negative";
    }
    if (game.maxWindowWidth && game.minWindowWidth > game.maxWindowWidth) {
        return "min_window_width > max_window_width";
    }
    if (game.maxWindowHeight && game.minWindowHeight > game.maxWindowHeight) {
        return "min_window_height > max_window_height";
    }
    return {};
}

bool LoadProject(const FS::path& root, CEBuildInfo& info) {
    const FS::path manifestPath = root / kProjectManifestName;
    if (!FS::exists(manifestPath)) {
        std::cerr << "ce_griller: no " << kProjectManifestName << " in '"
                  << root.string() << "'\n";
        return false;
    }

    try {
        const YAML::Node manifest = YAML::LoadFile(manifestPath.string());
        info.manifest = ProjectManifest{};
        ProjectManifest& project = info.manifest;
        const ProjectManifest defaults{};

        project.manifest_version = Required<uint32_t>(manifest, "manifest_version");
        if (project.manifest_version != kSupportedManifestVersion) {
            std::cerr << "ce_griller: unsupported project manifest version "
                      << project.manifest_version << "\n";
            return false;
        }
        info.toolchain = Optional<std::string>(manifest, "toolchain", "latest");
        info.recipe = Optional<std::string>(manifest, "recipe", "default");
        project.build_output =
            Optional<std::string>(manifest, "build_output", defaults.build_output.string());
        project.game_data_file =
            Optional<std::string>(manifest, "game_data_file", defaults.game_data_file);
        project.script_dir =
            Optional<std::string>(manifest, "script_dir", defaults.script_dir.string());
        project.script_startup_file =
            Optional<std::string>(manifest, "script_startup_file", defaults.script_startup_file);

        if (const YAML::Node assets = manifest["assets"]) {
            if (!assets.IsSequence()) throw std::runtime_error("'assets' must be a list");
            project.assets.clear();
            for (const YAML::Node& path : assets) project.assets.emplace_back(path.as<std::string>());
        }
        if (const YAML::Node excludes = manifest["exclude"]) {
            if (!excludes.IsSequence()) throw std::runtime_error("'exclude' must be a list");
            project.exclude.clear();
            for (const YAML::Node& path : excludes) project.exclude.push_back(path.as<std::string>());
        }

        const YAML::Node gameinfo = manifest["gameinfo"];
        if (!gameinfo || !gameinfo.IsMap()) throw std::runtime_error("missing 'gameinfo' section");
        info.gameinfo = ParseGameInfo(gameinfo);
        info.gameinfo.dataFileName = project.game_data_file;

        const FS::path data_name(project.game_data_file);
        if (data_name.empty() || data_name.filename() != data_name) {
            throw std::runtime_error("game_data_file must be a plain file name");
        }
        if (!IsSafeRelativePath(project.build_output) ||
            !IsSafeRelativePath(project.script_dir) ||
            !IsSafeRelativePath(project.script_startup_file) ||
            !IsSafeRelativePath(info.gameinfo.startupFileName)) {
            throw std::runtime_error("project paths must be relative and stay inside the project");
        }
        for (const FS::path& path : project.assets) {
            if (!IsSafeRelativePath(path)) throw std::runtime_error("asset paths must be relative");
        }
        return true;
    } catch (const std::exception& error) {
        std::cerr << "ce_griller: " << manifestPath.string() << ": " << error.what() << "\n";
        return false;
    }
}

bool IsExcluded(const FS::path& relative, const std::vector<std::string>& excludes) {
    const std::string generic = relative.generic_string();
    for (const std::string& exclude : excludes) {
        if (generic == exclude) return true;
        if (exclude.size() > 1 && exclude.front() == '*' &&
            relative.extension() == exclude.substr(1)) {
            return true;
        }
        for (const auto& component : relative) {
            if (component.string() == exclude) return true;
        }
    }
    return false;
}

bool IsScriptSource(const FS::path& path) {
    const std::string extension = ToLower(path.extension().string());
    return extension == ".as" || extension == ".ceas";
}

std::string QuoteArg(const std::string& a) {
    if (!a.empty() && a.find_first_of(" \t\"") == std::string::npos) return a;
    std::string out = "\"";
    std::size_t slashes = 0;
    for (char c : a) {
        if (c == '\\') { ++slashes; continue; }
        out.append(c == '"' ? (slashes * 2) + 1 : slashes, '\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, '\\');
    out += '"';
    return out;
}

bool RunProcess(const std::vector<std::string>& args, bool echo) {
    if (args.empty()) return false;
    if (echo) {
        std::cerr << "  $";
        for (const auto& arg : args) std::cerr << ' ' << QuoteArg(arg);
        std::cerr << "\n";
    }

#ifdef _WIN32
    std::string command;
    for (const auto& arg : args) {
        if (!command.empty()) command += ' ';
        command += QuoteArg(arg);
    }
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessA(nullptr, command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, nullptr, &startup, &process)) {
        std::cerr << "ce_griller: failed to launch '" << args[0]
                  << "' (error " << GetLastError() << ")\n";
        return false;
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    return exitCode == 0;
#else
    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);

    const pid_t child = fork();
    if (child < 0) {
        std::cerr << "ce_griller: fork failed\n";
        return false;
    }
    if (child == 0) {
        execvp(argv[0], argv.data());
        _exit(127);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            std::cerr << "ce_griller: waitpid failed\n";
            return false;
        }
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        std::cerr << "ce_griller: could not execute '" << args[0] << "'\n";
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

struct SdkToolchain {
    std::string version;
    std::string platform;
    FS::path install_path;
};

FS::path SdkDataDir() {
#ifdef _WIN32
    const wchar_t* appData = _wgetenv(L"LOCALAPPDATA");
    if (!appData || !*appData) throw std::runtime_error("LOCALAPPDATA is not defined");
    return FS::path(appData) / kSdkDirName;
#else
    const char* xdg_data = std::getenv("XDG_DATA_HOME");
    if (xdg_data && *xdg_data) return FS::path(xdg_data) / kSdkDirName;
    const char* home = std::getenv("HOME");
    if (!home || !*home) throw std::runtime_error("HOME is not defined");
    return FS::path(home) / ".local" / "share" / kSdkDirName;
#endif
}

bool ResolveSdkToolchain(const std::string& platform, const std::string& version, SdkToolchain& result) {
    const FS::path registry =
        SdkDataDir() / kSdkToolchainsDirName / kSdkManifestName;
    if (!FS::exists(registry)) {
        std::cerr << "ce_griller: no ce_sdk toolchains are registered; "
                     "install one with 'ce_sdk install latest'\n";
        return false;
    }

    try {
        const YAML::Node manifest = YAML::LoadFile(registry.string());
        if (Required<uint32_t>(manifest, "manifest_version") != kSupportedManifestVersion) {
            throw std::runtime_error("unsupported ce_sdk toolchain registry version");
        }
        const YAML::Node toolchains = manifest["toolchains"];
        if (!toolchains || !toolchains.IsSequence()) {
            throw std::runtime_error("invalid ce_sdk toolchain registry");
        }

        std::optional<SdkToolchain> best;
        for (const YAML::Node& entry : toolchains) {
            SdkToolchain candidate{
                Required<std::string>(entry, "version"),
                Required<std::string>(entry, "platform"),
                FromUtf8(Required<std::string>(entry, "install_path")),
            };
            if (candidate.platform != platform ||
                !FS::is_directory(candidate.install_path)) continue;
            // "latest" means the newest stable release; a pre-release must be named.
            if (version == "latest" ? IsPreRelease(candidate.version) : candidate.version != version) continue;
            if (!best || VersionLess(best->version, candidate.version)) best = std::move(candidate);
        }
        if (!best) {
            std::cerr << "ce_griller: ce_sdk toolchain " << (version == "latest" ? "(latest stable)" : version)
                      << " is not installed for " << platform
                      << "; install it with 'ce_sdk install " << version << " --platform "
                      << platform << "'\n";
            return false;
        }
        result = std::move(*best);
        return true;
    } catch (const std::exception& error) {
        std::cerr << "ce_griller: failed to read ce_sdk registry '" << registry.string()
                  << "': " << error.what() << "\n";
        return false;
    }
}

bool StageAssets(const FS::path& projectRoot, const CEBuildInfo& info, const FS::path& staging) {
    std::error_code error;
    const ProjectManifest& project = info.manifest;
    for (const FS::path& asset : project.assets) {
        const FS::path source = projectRoot / asset;
        if (!FS::exists(source)) {
            std::cerr << "ce_griller: asset path '" << asset.string() << "' does not exist\n";
            return false;
        }
        if (FS::is_symlink(source)) {
            std::cerr << "ce_griller: refusing symlink asset path '" << asset.string() << "'\n";
            return false;
        }
        if (FS::is_regular_file(source)) {
            if (IsExcluded(source.filename(), project.exclude) || IsScriptSource(source)) continue;
            FS::copy_file(source, staging / source.filename(),
                          FS::copy_options::overwrite_existing, error);
            if (error) {
                std::cerr << "ce_griller: copy failed: " << error.message() << "\n";
                return false;
            }
            continue;
        }
        if (!FS::is_directory(source)) continue;

        for (FS::recursive_directory_iterator it(source), end; it != end; ++it) {
            if (it->is_symlink()) {
                if (it->is_directory()) it.disable_recursion_pending();
                continue;
            }
            const FS::path relative = FS::relative(it->path(), source);
            if (IsExcluded(relative, project.exclude)) {
                if (it->is_directory()) it.disable_recursion_pending();
                continue;
            }
            const FS::path target = staging / relative;
            if (it->is_directory()) {
                FS::create_directories(target, error);
            } else if (it->is_regular_file() && !IsScriptSource(it->path())) {
                FS::create_directories(target.parent_path(), error);
                if (!error) {
                    FS::copy_file(it->path(), target, FS::copy_options::overwrite_existing, error);
                }
            }
            if (error) {
                std::cerr << "ce_griller: copy failed: " << error.message() << "\n";
                return false;
            }
        }
    }
    return true;
}

bool WriteGameinfoTxt(const CE::GameInfo& game, const FS::path& path) {
    std::ofstream file(path, std::ios::trunc);
    if (!file) return false;
    const auto bool_text = [](bool value) { return value ? "true" : "false"; };
    file << "[Gameinfo]\n"
         << "Game_Name = " << game.game_name << "\n"
         << "Game_Version = " << game.game_version << "\n"
         << "Game_PackageID = " << game.game_package_id << "\n"
         << "Scripting_Startup_File = " << game.startupFileName << "\n";
    if (!game.windowIcon.empty()) file << "Window_Icon = " << game.windowIcon << "\n";
    file << "\n[Graphics]\n"
         << "Window_Width = " << game.windowWidth << "\n"
         << "Window_Height = " << game.windowHeight << "\n"
         << "Window_Title = " << game.windowTitle << "\n"
         << "Max_FPS = " << game.maxFPS << "\n"
         << "Renderer = " << game.rendererName << "\n"
         << "Enable_VSync = " << bool_text(game.enableVSync) << "\n"
         << "Window_Mode = " << static_cast<int>(game.windowMode) << "\n"
         << "Resizable_Window = " << bool_text(game.resizableWindow) << "\n"
         << "\nNo_Render_On_Focus_Lost = "
         << bool_text(game.pauseRenderingWhenFocusLostInWindowedMode) << "\n"
         << "No_Update_On_Focus_Lost = " << bool_text(game.pauseUpdateWhenFocusLost) << "\n";
    if (game.minWindowWidth > 0) file << "Min_Window_Width = " << game.minWindowWidth << "\n";
    if (game.minWindowHeight > 0) file << "Min_Window_Height = " << game.minWindowHeight << "\n";
    if (game.maxWindowWidth > 0) file << "Max_Window_Width = " << game.maxWindowWidth << "\n";
    if (game.maxWindowHeight > 0) file << "Max_Window_Height = " << game.maxWindowHeight << "\n";
    return static_cast<bool>(file);
}

// Recipe engine

using Vars = std::map<std::string, std::string>;

// Replaces every ${name}. Unknown names are an error, so typos don't pass silently.
std::string Expand(const std::string& text, const Vars& vars) {
    std::string out;
    std::size_t pos = 0;
    for (;;) {
        const auto start = text.find("${", pos);
        if (start == std::string::npos) return out + text.substr(pos);
        const auto end = text.find('}', start);
        if (end == std::string::npos) throw std::runtime_error("unterminated ${ in '" + text + "'");
        const std::string name = text.substr(start + 2, end - start - 2);
        const auto it = vars.find(name);
        if (it == vars.end()) {
            throw std::runtime_error("unknown variable ${" + name + "}");
        }
        out += text.substr(pos, start - pos) + it->second;
        pos = end + 1;
    }
}

std::string Get(const YAML::Node& step, const char* key, const Vars& vars) {
    return Expand(Required<std::string>(step, key), vars);
}

void CheckKeys(const YAML::Node& node, std::initializer_list<std::string_view> allowed) {
    for (const auto& pair : node) {
        const auto key = pair.first.as<std::string>();
        if (std::find(allowed.begin(), allowed.end(), key) == allowed.end())
            throw std::runtime_error("unknown key '" + key + "'");
    }
}

struct BuildContext {
    const FS::path& root;
    const CEBuildInfo& info;
    FS::path staging;
    std::string target;
    bool debug;
    FS::path out;
    std::vector<FS::path> tool_dirs;
    bool allow_commands;
};

// Recipes come with projects, which may be downloaded, so by default they can
// only run toolchain programs and the known shader compilers.
void CheckProgram(const std::string& program, const BuildContext& ctx) {
    if (ctx.allow_commands || program == "glslc" || program == "glslangValidator") return;
    const FS::path parent = FS::path(program).lexically_normal().parent_path();
    for (const FS::path& dir : ctx.tool_dirs) {
        if (parent == dir.lexically_normal()) return;
    }
    throw std::runtime_error("'" + program + "' is not an allowed program (use --allow-commands if you trust this project)");
}

// Everything a step creates has to land inside the build output.
FS::path Destination(const std::string& text, const BuildContext& ctx) {
    const FS::path path = FS::path(text).lexically_normal();
    const FS::path relative = path.lexically_relative(ctx.out.lexically_normal());
    if (relative.empty() || *relative.begin() == "..")
        throw std::runtime_error("destination is outside the build output: " + text);
    return path;
}

bool StepApplies(const YAML::Node& step, const BuildContext& ctx) {
    const YAML::Node when = step["when"];
    if (!when) return true;
    CheckKeys(when, {"config", "target"});
    if (const YAML::Node c = when["config"]) {
        const auto config = c.as<std::string>();
        if (config != "debug" && config != "release") throw std::runtime_error("config must be debug or release");
        if ((config == "debug") != ctx.debug) return false;
    }
    // "windows" matches every windows target; "windows-x86_64" only that one.
    if (const YAML::Node t = when["target"]) {
        if (ctx.target.rfind(t.as<std::string>(), 0) != 0) return false;
    }
    return true;
}

// An entry is either a string or { debug: [...], release: [...] }.
std::vector<std::string> BuildCommand(const YAML::Node& command, const Vars& vars, bool debug) {
    if (!command || !command.IsSequence()) throw std::runtime_error("'command' must be a list");
    std::vector<std::string> args;
    for (const YAML::Node& item : command) {
        if (item.IsMap()) {
            CheckKeys(item, {"debug", "release"});
            for (const YAML::Node& a : item[debug ? "debug" : "release"])
                args.push_back(Expand(a.as<std::string>(), vars));
        } else {
            args.push_back(Expand(item.as<std::string>(), vars));
        }
    }
    if (args.empty()) throw std::runtime_error("'command' is empty");
    return args;
}

// Runs a command once, or once per matching file when `foreach` is given.
void RunStep(const YAML::Node& step, const Vars& vars, const BuildContext& ctx) {
    const auto run_once = [&](Vars local) {
        if (step["output"]) {
            const FS::path output = Destination(Get(step, "output", local), ctx);
            FS::create_directories(output.parent_path());
            local["out_file"] = output.generic_string();
        }
        const std::vector<std::string> args = BuildCommand(step["command"], local, ctx.debug);
        CheckProgram(args.front(), ctx);
        if (!RunProcess(args, ctx.debug))
            throw std::runtime_error("command failed");
    };

    if (!step["foreach"]) return run_once(vars);

    const FS::path dir = Get(step, "foreach", vars);
    if (!FS::is_directory(dir)) return;  // e.g. a project with no shaders

    std::vector<std::string> extensions;
    for (const YAML::Node& m : step["match"]) extensions.push_back(ToLower(m.as<std::string>()));

    std::vector<FS::path> files;
    for (const auto& entry : FS::recursive_directory_iterator(dir)) {
        const std::string ext = ToLower(entry.path().extension().string());
        const bool match = extensions.empty() ||
                           std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
        if (entry.is_regular_file() && match) files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());

    for (const FS::path& file : files) {
        Vars local = vars;
        local["in"] = file.generic_string();
        local["rel"] = FS::relative(file, dir).generic_string();
        std::cerr << "  " << local["rel"] << "\n";
        run_once(local);
    }
}

void CopyStep(const YAML::Node& step, const Vars& vars, const BuildContext& ctx) {
    const FS::path from = Get(step, "from", vars);
    const FS::path to = Destination(Get(step, "to", vars), ctx);
    if (!FS::exists(from)) {
        if (Optional<bool>(step, "optional", false)) return;
        throw std::runtime_error("not found: " + from.string());
    }
    FS::create_directories(to.parent_path());
    FS::copy(from, to, FS::copy_options::recursive | FS::copy_options::overwrite_existing);
    if (Optional<bool>(step, "executable", false)) {
        FS::permissions(to, FS::perms::owner_exec | FS::perms::group_exec | FS::perms::others_exec,
                        FS::perm_options::add);
    }
}

void ExecuteStep(const YAML::Node& step, const Vars& vars, const BuildContext& ctx) {
    const auto type = Required<std::string>(step, "type");

    if (type == "assets") {
        CheckKeys(step, {"name", "type", "when"});
        if (!StageAssets(ctx.root, ctx.info, ctx.staging)) throw std::runtime_error("asset staging failed");
    } else if (type == "gameinfo") {
        CheckKeys(step, {"name", "type", "when", "to"});
        const FS::path to = Destination(Get(step, "to", vars), ctx);
        FS::create_directories(to.parent_path());
        if (!WriteGameinfoTxt(ctx.info.gameinfo, to)) throw std::runtime_error("cannot write " + to.string());
    } else if (type == "copy") {
        CheckKeys(step, {"name", "type", "when", "from", "to", "optional", "executable"});
        CopyStep(step, vars, ctx);
    } else if (type == "run") {
        CheckKeys(step, {"name", "type", "when", "command", "output", "foreach", "match"});
        RunStep(step, vars, ctx);
    } else if (type == "write") {
        CheckKeys(step, {"name", "type", "when", "to", "text"});
        const FS::path to = Destination(Get(step, "to", vars), ctx);
        FS::create_directories(to.parent_path());
        std::ofstream f(to, std::ios::trunc);
        f << Get(step, "text", vars);
        f.close();
        if (!f) throw std::runtime_error("cannot write " + to.string());
    } else {
        throw std::runtime_error("unknown step type '" + type + "'");
    }
}

// A project's own ce_build.yaml wins; otherwise the named recipe shipped beside
// ce_griller is used.
FS::path FindRecipe(const FS::path& root, const std::string& name, bool& fromProject) {
    fromProject = FS::exists(root / kRecipeName);
    if (fromProject) return root / kRecipeName;

    if (name.empty() || name.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos) {
        throw std::runtime_error("'recipe' must be a plain name, such as default");
    }
    const FS::path path = ExeDir() / kRecipesDirName / (name + ".yaml");
    if (!FS::is_regular_file(path)) throw std::runtime_error("recipe not found: " + path.string());
    return path;
}

bool BuildProject(const FS::path& projectRoot, const std::string& targetPlatform,
                  bool debug, bool keepStaging, bool allowCommands) {
    std::string current;  // step name, for error messages
    try {
        const FS::path root = FS::absolute(projectRoot).lexically_normal();
        CEBuildInfo info;
        if (!LoadProject(root, info)) return false;
        if (const std::string problem = ValidateGameInfo(info.gameinfo); !problem.empty()) {
            std::cerr << "ce_griller: invalid gameinfo: " << problem << "\n";
            return false;
        }
        const ProjectManifest& project = info.manifest;

        bool from_project = false;
        const FS::path recipe_path = FindRecipe(root, info.recipe, from_project);
        const YAML::Node recipe = YAML::LoadFile(recipe_path.string());
        CheckKeys(recipe, {"recipe_version", "vars", "steps"});
        if (Required<uint32_t>(recipe, "recipe_version") != kSupportedRecipeVersion)
            throw std::runtime_error("unsupported recipe_version");
        if (!recipe["steps"] || !recipe["steps"].IsSequence())
            throw std::runtime_error("'steps' must be a list");

        // The host runs the tools and must match the version chosen for the target.
        const std::string host_platform = CurrentPlatform();
        SdkToolchain target;
        if (!ResolveSdkToolchain(targetPlatform, info.toolchain, target)) return false;
        SdkToolchain host = target;
        if (targetPlatform != host_platform && !ResolveSdkToolchain(host_platform, target.version, host))
            return false;

        const FS::path out = root / project.build_output;
        const FS::path staging = out / ".staging";
        const auto windows = [](const std::string& p) { return p.rfind("windows", 0) == 0; };

        Vars vars = {
            {"project", root.generic_string()},
            {"out", out.generic_string()},
            {"staging", staging.generic_string()},
            {"sdk", host.install_path.generic_string()},
            {"target_sdk", target.install_path.generic_string()},
            {"host", host_platform},
            {"target", targetPlatform},
            {"exe", windows(host_platform) ? ".exe" : ""},
            {"target_exe", windows(targetPlatform) ? ".exe" : ""},
            {"target_dll", windows(targetPlatform) ? ".dll"
                           : targetPlatform.starts_with("macos") ? ".dylib" : ".so",},
            {"script_dir", (root / project.script_dir).generic_string()},
            {"startup_source", (root / project.script_dir / project.script_startup_file).generic_string()},
            {"startup_file", info.gameinfo.startupFileName},
            {"data_file", project.game_data_file},
        };
        for (const auto& pair : recipe["vars"]) {
            const auto name = pair.first.as<std::string>();
            if (vars.count(name)) throw std::runtime_error("recipe may not redefine ${" + name + "}");
            vars[name] = Expand(pair.second.as<std::string>(), vars);
        }

        FS::remove_all(staging);
        FS::create_directories(staging);
        std::cerr << "Recipe: " << recipe_path.string() << "\n"
                  << "Building for " << targetPlatform << " with ce_sdk toolchain "
                  << target.version << (debug ? " (debug)" : "") << "...\n";

        const BuildContext ctx{root, info, staging, targetPlatform, debug, out,
                               {host.install_path / "bin", target.install_path / "bin"},
                               allowCommands || !from_project};
        for (const YAML::Node& step : recipe["steps"]) {
            current = Optional<std::string>(step, "name", "unnamed step");
            if (!StepApplies(step, ctx)) continue;
            std::cerr << current << "...\n";
            ExecuteStep(step, vars, ctx);
        }

        if (debug || keepStaging) std::cerr << "Staging kept at: " << staging.string() << "\n";
        else FS::remove_all(staging);
        std::cerr << "Build complete: " << out.string() << "\n";
        return true;
    } catch (const std::exception& error) {
        std::cerr << "ce_griller: build failed" << (current.empty() ? "" : " at '" + current + "'")
                  << ": " << error.what() << "\n";
        return false;
    }
}

FS::path TemplatesDir() {
    return ExeDir() / "templates";
}

std::vector<TemplateInfo> LoadTemplates() {
    const FS::path manifest_path = TemplatesDir() / kTemplatesManifestName;
    const YAML::Node manifest = YAML::LoadFile(manifest_path.string());
    if (Required<uint32_t>(manifest, "manifest_version") != kSupportedManifestVersion) {
        throw std::runtime_error("unsupported templates manifest version");
    }
    const YAML::Node entries = manifest["templates"];
    if (!entries || !entries.IsSequence()) {
        throw std::runtime_error("templates manifest must contain a 'templates' list");
    }

    std::vector<TemplateInfo> templates;
    for (const YAML::Node& entry : entries) {
        TemplateInfo item{
            Required<std::string>(entry, "id"),
            Required<std::string>(entry, "description"),
            Required<std::string>(entry, "directory"),
        };
        if (item.id.empty() || item.id.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos) {
            throw std::runtime_error("template id contains invalid characters");
        }
        if (!IsSafeRelativePath(item.directory)) {
            throw std::runtime_error("template directory must be a safe relative path");
        }
        if (!FS::is_directory(TemplatesDir() / item.directory)) {
            throw std::runtime_error("template directory does not exist: " + item.directory.string());
        }
        if (std::any_of(templates.begin(), templates.end(),
                        [&](const TemplateInfo& other) { return other.id == item.id; })) {
            throw std::runtime_error("duplicate template id: " + item.id);
        }
        templates.push_back(std::move(item));
    }
    return templates;
}

std::string PackageIdPart(const std::string& projectName) {
    std::string result;
    for (unsigned char ch : projectName) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9')) {
            result.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return result.empty() ? "game" : result;
}

std::string EscapeYamlDoubleQuoted(std::string_view value) {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string escaped;
    for (unsigned char ch : value) {
        switch (ch) {
            case '\\': escaped += "\\\\"; break;
            case '"': escaped += "\\\""; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default:
                if (ch < 0x20) {
                    escaped += "\\u00";
                    escaped += hex[ch >> 4];
                    escaped += hex[ch & 0x0F];
                } else {
                    escaped += static_cast<char>(ch);
                }
                break;
        }
    }
    return escaped;
}

void ReplaceAll(std::string& text, std::string_view token, std::string_view value) {
    std::size_t offset = 0;
    while ((offset = text.find(token, offset)) != std::string::npos) {
        text.replace(offset, token.size(), value);
        offset += value.size();
    }
}

bool CreateNewProject(const FS::path& root, const std::string& templateId) {
    try {
        if (FS::exists(root) && (!FS::is_directory(root) || !FS::is_empty(root))) {
            std::cerr << "ce_griller: '" << root.string()
                      << "' exists and is not an empty directory\n";
            return false;
        }
        const FS::path absolute = FS::absolute(root).lexically_normal();
        const std::string project_name = absolute.filename().string();
        if (project_name.empty()) {
            std::cerr << "ce_griller: project directory must have a name\n";
            return false;
        }

        const std::vector<TemplateInfo> templates = LoadTemplates();
        const auto selected = std::find_if(
            templates.begin(), templates.end(),
            [&](const TemplateInfo& item) { return item.id == templateId; });
        if (selected == templates.end()) {
            std::cerr << "ce_griller: unknown template '" << templateId
                      << "' (run 'ce_griller templates' to list templates)\n";
            return false;
        }

        FS::create_directories(root);
        const FS::path source_root = TemplatesDir() / selected->directory;
        std::error_code error;
        for (FS::recursive_directory_iterator it(source_root, error), end;
             !error && it != end; it.increment(error)) {
            if (it->is_symlink()) {
                std::cerr << "ce_griller: templates may not contain symbolic links\n";
                return false;
            }
            const FS::path relative = FS::relative(it->path(), source_root);
            const FS::path destination = root / relative;
            if (it->is_directory()) {
                FS::create_directories(destination, error);
            } else if (it->is_regular_file()) {
                FS::create_directories(destination.parent_path(), error);
                if (!error) {
                    std::ifstream input(it->path(), std::ios::binary);
                    if (!input) {
                        std::cerr << "ce_griller: cannot read template file "
                                  << it->path().string() << "\n";
                        return false;
                    }
                    std::string contents((std::istreambuf_iterator<char>(input)),
                                         std::istreambuf_iterator<char>());
                    ReplaceAll(contents, "${PROJECT_NAME}", EscapeYamlDoubleQuoted(project_name));
                    ReplaceAll(contents, "${PACKAGE_ID}", "com.example." + PackageIdPart(project_name));
                    std::ofstream output(destination, std::ios::binary | std::ios::trunc);
                    if (!output || !output.write(contents.data(),
                                                  static_cast<std::streamsize>(contents.size()))) {
                        std::cerr << "ce_griller: cannot write project file "
                                  << destination.string() << "\n";
                        return false;
                    }
                }
            }
            if (error) {
                std::cerr << "ce_griller: failed to copy template: " << error.message() << "\n";
                return false;
            }
        }
        if (error) {
            std::cerr << "ce_griller: failed to read template directory: "
                      << error.message() << "\n";
            return false;
        }
        std::cerr << "Created project '" << project_name << "' using template '"
                  << templateId << "' in " << root.string() << "\n";
        return true;
    } catch (const std::exception& error) {
        std::cerr << "ce_griller: " << error.what() << "\n";
        return false;
    }
}

int BuildCliCommand(const CLI::Arguments& args, CLI::Output& output) {
    const std::string platform = args.Get<std::string>("platform");
    if (std::find(KnownPlatforms().begin(), KnownPlatforms().end(), platform) ==
        KnownPlatforms().end()) {
        output.Error("Unknown platform: " + platform);
        return 2;
    }
    if (!BuildProject(args.Get<std::string>("project"), platform,
                      args.HasFlag("debug"), args.HasFlag("keep-staging"),
                      args.HasFlag("allow-commands"))) {
        output.Error("Project build failed");
        return 1;
    }
    output.Set("status", "built");
    return 0;
}

int NewCommand(const CLI::Arguments& args, CLI::Output& output) {
    if (!CreateNewProject(args.Get<std::string>("project"),
                          args.Get<std::string>("template"))) {
        output.Error("Project creation failed");
        return 1;
    }
    output.Set("project", args.Get<std::string>("project"));
    output.Set("template", args.Get<std::string>("template"));
    return 0;
}

int TemplatesCommand(const CLI::Arguments&, CLI::Output& output) {
    try {
        for (const TemplateInfo& item : LoadTemplates()) {
            output.Row({
                {"id", item.id},
                {"description", item.description},
            });
        }
        return 0;
    } catch (const std::exception& error) {
        output.Error(error.what());
        return 1;
    }
}

int VersionCommand(const CLI::Arguments&, CLI::Output& output) {
    output.Set("version", std::string(kVersionText));
    return 0;
}

} // namespace

int main(const int argc, const char** argv) {
    CLI::Application app("ce_griller", "Creates and builds Cattle Engine projects");
    app.Command("build", "Builds a CE project", BuildCliCommand)
        .Argument("project", "Project directory")
        .Option("platform", "Target platform", 'p')
        .Default(CurrentPlatform())
        .Choices(KnownPlatforms())
        .Flag("debug", "Enable debug compilation and keep staging files", 'd')
        .Flag("keep-staging", "Keep the staging directory after building")
        .Flag("allow-commands", "Let the recipe run any program (trusted projects only)");
    app.Command("new", "Creates a project from a template", NewCommand)
        .Argument("project", "Project directory")
        .Option("template", "Project template id")
        .Default("basic_2d");
    app.Command("templates", "Lists available project templates", TemplatesCommand);
    app.Command("version", "Prints the ce_griller version", VersionCommand);
    bool show_version = false;
    std::vector<const char*> version_args = {argv[0], "version"};
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "-v" || arg == "--version") {
            show_version = true;
        } else if (arg == "--json" || arg.starts_with("--output=")) {
            version_args.push_back(argv[i]);
        } else if (arg == "--output" && i + 1 < argc) {
            version_args.push_back(argv[i]);
            version_args.push_back(argv[++i]);
        }
    }
    if (show_version) return app.Run(static_cast<int>(version_args.size()), version_args.data());
    return app.Run(argc, argv);
}