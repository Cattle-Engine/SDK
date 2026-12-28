#include "ce_editor/ui/edit/project_manifest_editor.hpp"
#include "ce_editor/editor.hpp"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace CE::Editor::UI {
    namespace {
        constexpr size_t kBufSize = 1024;

        // Single-line text box bound to a std::string. Returns true when edited.
        bool InputString(const char* label, std::string& value) {
            char buf[kBufSize];
            std::strncpy(buf, value.c_str(), kBufSize - 1);
            buf[kBufSize - 1] = '\0';
            if (ImGui::InputText(label, buf, kBufSize)) {
                value = buf;
                return true;
            }
            return false;
        }

        // Same, for paths (stored with forward slashes so manifests stay portable).
        bool InputPath(const char* label, std::filesystem::path& value) {
            std::string text = value.generic_string();
            if (InputString(label, text)) {
                value = text;
                return true;
            }
            return false;
        }

        void WarningText(const char* text) {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", text);
        }

        bool IsSafeRelative(const std::filesystem::path& p) {
            if (p.empty() || p.is_absolute() || p.has_root_name() || p.has_root_directory()) return false;
            for (const auto& c : p) {
                if (c == "..") return false;
            }
            return true;
        }

        bool IsSafeName(const std::string& v) {
            if (v.empty() || v.front() == '.') return false;
            return std::all_of(v.begin(), v.end(), [](unsigned char c) {
                return std::isalnum(c) || c == '.' || c == '-' || c == '_' || c == '+';
            });
        }

        template <typename T, typename EditFn>
        bool EditList(const char* id, std::vector<T>& items, EditFn edit, const char* add_label = "Add") {
            bool changed = false;
            int remove_index = -1;

            ImGui::PushID(id);
            for (size_t i = 0; i < items.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));

                if (ImGui::SmallButton("-")) remove_index = static_cast<int>(i);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(-FLT_MIN);
                if (edit("##item", items[i])) changed = true;

                ImGui::PopID();
            }

            if (remove_index >= 0) {
                items.erase(items.begin() + remove_index);
                changed = true;
            }

            if (ImGui::SmallButton(add_label)) {
                items.emplace_back();
                changed = true;
            }
            ImGui::PopID();

            return changed;
        }
    }

    std::string ProjectManifestEditor::GetWindowName() {
        return "Project Manifest";
    }

    void ProjectManifestEditor::Draw() {
        if (ImGui::Begin(GetWindowName().c_str(), &mWindowOpen)) {
            auto project = mEditorInstance.GetProject();
            if (!project) {
                ImGui::TextDisabled("No Project Loaded");
            } else {
                ProjectManifest& pm = project->GetManifest();  
                // General
                if (ImGui::CollapsingHeader("General", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::BeginDisabled();
                    int version = static_cast<int>(pm.manifest_version);
                    ImGui::InputInt("Manifest version", &version);
                    ImGui::EndDisabled();

                }

                // Build
                if (ImGui::CollapsingHeader("Build", ImGuiTreeNodeFlags_DefaultOpen)) {
                    InputPath("Build output", pm.build_output);
                    if (!IsSafeRelative(pm.build_output)) WarningText("Build output must be a relative path inside the project.");

                    InputString("Game data file", pm.game_data_file);
                    const std::filesystem::path data_name(pm.game_data_file);
                    if (data_name.empty() || data_name.filename() != data_name) {
                        WarningText("Game data file must be a plain file name (no directories).");
                    }
                    ImGui::SetItemTooltip("Name of the packed archive written to the build output (e.g. data.tcf).");
                }

                // Scripts
                if (ImGui::CollapsingHeader("Scripts", ImGuiTreeNodeFlags_DefaultOpen)) {
                    InputPath("Script directory", pm.script_dir);
                    if (!IsSafeRelative(pm.script_dir)) WarningText("Script directory must be a relative path inside the project.");

                    InputString("Startup file", pm.script_startup_file);
                    if (!IsSafeRelative(pm.script_startup_file)) {
                        WarningText("Startup file must be a relative path inside the script directory.");
                    }
                    ImGui::SetItemTooltip("Script source compiled as the entry point, relative to the script directory.");
                }

                // Assets
                if (ImGui::CollapsingHeader("Assets", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::TextDisabled("Asset paths (relative to project root)");
                    EditList("assets", pm.assets,
                             [](const char* l, std::filesystem::path& p) { return InputPath(l, p); },
                             "Add asset path");

                    ImGui::Spacing();
                    ImGui::TextDisabled("Excluded names / patterns (e.g. .DS_Store, *.psd)");
                    EditList("exclude", pm.exclude,
                             [](const char* l, std::string& s) { return InputString(l, s); },
                             "Add exclude");
                }

                // Shaders
                if (ImGui::CollapsingHeader("Shaders", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ShaderConfig& sh = pm.shaders;

                    InputPath("Source directory", sh.source_dir);
                    if (!IsSafeRelative(sh.source_dir)) WarningText("Shader directory must be a relative path inside the project.");

                    InputString("Compiler", sh.compiler);
                    if (!IsSafeName(sh.compiler)) WarningText("Compiler must be a plain tool name (e.g. glslc).");

                    InputString("Compiler version", sh.compiler_version);
                    if (sh.compiler_version != "latest" && !IsSafeName(sh.compiler_version)) {
                        WarningText("Use 'latest' or a valid version string.");
                    }

                    InputString("Target env", sh.target_env);
                    ImGui::SetItemTooltip("e.g. vulkan1.2. Leave empty for the compiler default.");

                    ImGui::Spacing();
                    ImGui::TextDisabled("Include directories (relative to project root)");
                    EditList("includes", sh.include_dirs,
                             [](const char* l, std::filesystem::path& p) { return InputPath(l, p); },
                             "Add include dir");
                }

                // Game Info
                if (ImGui::CollapsingHeader("Game Info", ImGuiTreeNodeFlags_DefaultOpen)) {
                    CE::GameInfo& gi = project->GetGameInfo();

                    InputString("Game name", gi.game_name);
                    InputString("Game version", gi.game_version);

                    // Package ID
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.25f, 0.2f, 1.0f));
                    ImGui::TextUnformatted("WARNING: Changing the package ID can break user stuff!");
                    ImGui::PopStyleColor();

                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.35f, 0.08f, 0.06f, 0.35f));
                    ImGui::BeginChild("PackageIDWarning", ImVec2(0, 55), ImGuiChildFlags_Borders);
                    ImGui::TextWrapped(
                        "The package ID is used to identify your game and may break stuff such as:\n"
                        "save locations, settings, android package names, external tools.\n"
                        "Changing it may require migrating existing data."
                    );
                    ImGui::EndChild();
                    ImGui::PopStyleColor();

                    InputString("Package ID", gi.game_package_id);

                    ImGui::Spacing();
                    ImGui::Separator();

                    InputString("Code startup file", gi.startupFileName);
                    ImGui::SetItemTooltip("File name for the output compiled script code");
                    InputString("Window title", gi.windowTitle);
                    ImGui::SetItemTooltip("Window title to use at startup. This can be changed in script code");

                    // Window dimensions
                    ImGui::Spacing();
                    ImGui::TextDisabled("Window Settings");

                    ImGui::InputInt("Window width", &gi.windowWidth);
                    ImGui::SetItemTooltip("Initial window width to use at runtime. Can be overriden by user settings");
                    ImGui::InputInt("Window height", &gi.windowHeight);
                    ImGui::SetItemTooltip("Initial window height to use at runtime. Can be overriden by user settings");

                    ImGui::InputInt("Minimum width", &gi.minWindowWidth);
                    ImGui::InputInt("Minimum height", &gi.minWindowHeight);
                    ImGui::InputInt("Maximum width", &gi.maxWindowWidth);
                    ImGui::InputInt("Maximum height", &gi.maxWindowHeight);

                    ImGui::Checkbox("Resizable", &gi.resizableWindow);
                    ImGui::SetItemTooltip(
                        "Determines whether the user can resize the game window at runtime. "
                        "This setting cannot be changed through user settings."
                    );

                    ImGui::Checkbox("VSync", &gi.enableVSync);
                    ImGui::SetItemTooltip(
                        "Enables vertical synchronization to reduce screen tearing. "
                        "Can be overridden through user settings."
                    );

                    // Window mode
                    const char* window_modes[] = {
                        "Windowed",
                        "Fullscreen",
                        "Borderless",
                    };

                    int current_mode = 0;

                    switch (gi.windowMode) { // NOLINT
                        case CE::Common::WindowMode::Windowed:
                            current_mode = 0;
                            break;
                        case CE::Common::WindowMode::Fullscreen:
                            current_mode = 1;
                            break;
                        case CE::Common::WindowMode::Borderless:
                            current_mode = 2;
                            break;
                    }

                    if (ImGui::Combo("Window mode", &current_mode, window_modes, IM_ARRAYSIZE(window_modes))) {
                        switch (current_mode) {
                            case 0: gi.windowMode = CE::Common::WindowMode::Windowed; break;
                            case 1: gi.windowMode = CE::Common::WindowMode::Fullscreen; break;
                            case 2: gi.windowMode = CE::Common::WindowMode::Borderless; break;
                            default: break;
                        }
                    }
                    ImGui::SetItemTooltip("Default window mode");

                    InputString("Renderer", gi.rendererName);
                    ImGui::SetItemTooltip("The default renderer to be used at runtime. This can be overriden by user settings");
                    InputString("Window icon", gi.windowIcon);
                    ImGui::SetItemTooltip("The default window icon that CE loads at runtime.");

                    ImGui::Spacing();
                    ImGui::TextDisabled("Focus Behaviour");


                    ImGui::Checkbox(
                        "Pause rendering when focus is lost (windowed)",
                        &gi.pauseRenderingWhenFocusLostInWindowedMode
                    );
                    ImGui::SetItemTooltip(
                        "When enabled CE stops emitting the 'Update' event, and stops calling the Update function. This only applies when in windowed mode"
                    );

                    ImGui::Checkbox(
                        "Pause updates when focus is lost",
                        &gi.pauseUpdateWhenFocusLost
                    );
                    ImGui::SetItemTooltip(
                        "When enabled CE stops emitting the 'Update' event, and stops calling the update function. This only applies to fullscreen and borderless window"
                    );
                }
            }
        }
        ImGui::End();
    }
}