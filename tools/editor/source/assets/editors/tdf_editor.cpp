
#include <algorithm>
#include <cfloat>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "ce_common/tdf.hpp"
#include "ce_editor/assets/editors/tdf_editor.hpp"
#include "ce_editor/editor.hpp"
#include "ce_editor/ui/layout.hpp"
#include "ce_editor/undoredo_system.hpp"
#include "ce_runtime/common/fs/file_provider.hpp"
#include "ce_runtime/common/fs/ifile_stream.hpp"

namespace CE::Editor::Assets {
    namespace {
        using Type = enum CE::TDF::ValueType;

        CE::TDF MakeTDFValue(Type type) {
            switch (type) {
                case Type::Null:   return nullptr;
                case Type::Bool:   return false;
                case Type::Int32:  return static_cast<int32_t>(0);
                case Type::UInt32: return static_cast<uint32_t>(0);
                case Type::Int64:  return static_cast<int64_t>(0);
                case Type::UInt64: return static_cast<uint64_t>(0);
                case Type::Float:  return 0.0f;
                case Type::Double: return 0.0;
                case Type::String: return std::string{};
                case Type::Bytes:  return CE::TDF::Bytes{};
                case Type::Object: return CE::TDF::MakeObject();
                case Type::Array:  return CE::TDF::MakeArray();
            }
            return nullptr;
        }

        // Colour-code types so the tree is scannable at a glance.
        ImVec4 TypeColor(Type t) {
            switch (t) {
                case Type::Null:   return {0.55f, 0.55f, 0.55f, 1.0f};
                case Type::Bool:   return {0.95f, 0.60f, 0.35f, 1.0f};
                case Type::Int32:
                case Type::UInt32:
                case Type::Int64:
                case Type::UInt64: return {0.45f, 0.75f, 1.00f, 1.0f};
                case Type::Float:
                case Type::Double: return {0.55f, 0.90f, 0.90f, 1.0f};
                case Type::String: return {0.60f, 0.90f, 0.50f, 1.0f};
                case Type::Bytes:  return {0.90f, 0.80f, 0.45f, 1.0f};
                case Type::Object: return {0.85f, 0.65f, 0.95f, 1.0f};
                case Type::Array:  return {0.95f, 0.55f, 0.75f, 1.0f};
            }
            return {1, 1, 1, 1};
        }

        // Returns true (and sets `picked`) when the user chose a different type.
        bool TypeCombo(const char* id, Type current, bool allowNull, Type& picked) {
            bool changed = false;

            ImGui::PushStyleColor(ImGuiCol_Text, TypeColor(current));
            const bool open = ImGui::BeginCombo(id, CE::TDF::TypeName(current));
            ImGui::PopStyleColor();

            if (open) {
                for (int i = allowNull ? 0 : 1; i <= static_cast<int>(Type::Array); ++i) {
                    const Type t = static_cast<Type>(i);
                    const bool selected = (t == current);

                    ImGui::PushStyleColor(ImGuiCol_Text, TypeColor(t));
                    if (ImGui::Selectable(CE::TDF::TypeName(t), selected) && !selected) {
                        picked = t;
                        changed = true;
                    }
                    ImGui::PopStyleColor();

                    if (selected)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            return changed;
        }

        // Does this node, or anything below it, match the filter?
        bool SubtreeMatches(const ImGuiTextFilter& f, const char* key, const CE::TDF& v) {
            if (f.PassFilter(key))
                return true;
            if (v.IsString() && f.PassFilter(v.Get<std::string>().c_str()))
                return true;
            if (v.IsObject()) {
                for (const auto& [k, child] : v.Get<CE::TDF::Object>())
                    if (SubtreeMatches(f, k.c_str(), child))
                        return true;
            } else if (v.IsArray()) {
                for (const auto& child : v.Get<CE::TDF::Array>())
                    if (SubtreeMatches(f, "", child))
                        return true;
            }
            return false;
        }

        struct NodeOptions {
            bool can_delete = true;
            bool can_change_type = true;
            bool allow_null_type = true; // arrays can't hold Null, so elements disable this
        };

        class TDFEditCommand final : public ICommand {
        public:
            TDFEditCommand(std::shared_ptr<CE::TDF> document, CE::TDF before, CE::TDF after)
                : mDocument(std::move(document)), mBefore(std::move(before)), mAfter(std::move(after)) {}

            void Execute() override { *mDocument = mAfter; }
            void Undo() override { *mDocument = mBefore; }

        private:
            std::shared_ptr<CE::TDF> mDocument;
            CE::TDF mBefore;
            CE::TDF mAfter;
        };

        bool DrawPrimitive(CE::TDF& value) {
            ImGui::SetNextItemWidth(-FLT_MIN);

            switch (value.Type()) {
                case Type::Null:
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("null");
                    break;
                case Type::Bool:
                    return ImGui::Checkbox("##value", &value.Get<bool>());
                case Type::Int32:
                    return ImGui::InputScalar("##value", ImGuiDataType_S32, &value.Get<int32_t>());
                case Type::UInt32:
                    return ImGui::InputScalar("##value", ImGuiDataType_U32, &value.Get<uint32_t>());
                case Type::Int64:
                    return ImGui::InputScalar("##value", ImGuiDataType_S64, &value.Get<int64_t>());
                case Type::UInt64:
                    return ImGui::InputScalar("##value", ImGuiDataType_U64, &value.Get<uint64_t>());
                case Type::Float:
                    return ImGui::InputScalar("##value", ImGuiDataType_Float, &value.Get<float>(), nullptr, nullptr, "%g");
                case Type::Double:
                    return ImGui::InputScalar("##value", ImGuiDataType_Double, &value.Get<double>(), nullptr, nullptr, "%.15g");
                case Type::String:
                    return ImGui::InputText("##value", &value.Get<std::string>());
                default:
                    return false;
            }
            return false;
        }

        // Hex grid, virtualised so large blobs stay fast.
        bool DrawBytesRows(CE::TDF::Bytes& bytes) {
            bool changed = false;
            constexpr int kPerRow = 8;
            const int rows = static_cast<int>((bytes.size() + kPerRow - 1) / kPerRow);

            ImGuiListClipper clipper;
            clipper.Begin(rows);
            while (clipper.Step()) {
                for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                    ImGui::PushID(row);
                    ImGui::TableNextRow();

                    ImGui::TableNextColumn();
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%06X", row * kPerRow);

                    ImGui::TableSetColumnIndex(2);
                    const float spacing = ImGui::GetStyle().ItemSpacing.x;
                    const float avail = ImGui::GetContentRegionAvail().x;
                    const float w = std::max(26.0f, (avail - spacing * (kPerRow - 1)) / kPerRow);

                    for (int c = 0; c < kPerRow; ++c) {
                        const size_t idx = static_cast<size_t>(row) * kPerRow + c;
                        if (idx >= bytes.size())
                            break;
                        if (c > 0)
                            ImGui::SameLine();

                        ImGui::PushID(c);
                        ImGui::SetNextItemWidth(w);
                        changed |= ImGui::InputScalar("##b", ImGuiDataType_U8, &bytes[idx], nullptr, nullptr, "%02X",
                                                      ImGuiInputTextFlags_CharsHexadecimal);
                        ImGui::PopID();
                    }
                    ImGui::PopID();
                }
            }

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(2);
            if (ImGui::Button("+ Add byte")) {
                bytes.push_back(0);
                changed = true;
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(bytes.empty());
            if (ImGui::Button("Remove last")) {
                bytes.pop_back();
                changed = true;
            }
            ImGui::EndDisabled();
            return changed;
        }

        bool DrawNode(ViewState& vs, const char* label, CE::TDF& value, NodeOptions opt, bool& changed) {
            if (vs.filter.IsActive() && !SubtreeMatches(vs.filter, label, value))
                return false;

            ImGuiStorage* storage = ImGui::GetStateStorage();

            // IDs for per-container UI state; must be fetched *before* TreePush
            // changes the ID scope.
            const ImGuiID elem_type_key = ImGui::GetID("##elemtype");
            const ImGuiID new_key_id = ImGui::GetID("##new_key");
            const ImGuiID new_type_key = ImGui::GetID("##new_type");

            const bool expandable = value.IsObject() || value.IsArray() || value.Type() == Type::Bytes;

            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();

            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
            if (expandable) {
                if (value.Type() != Type::Bytes)
                    flags |= ImGuiTreeNodeFlags_DefaultOpen;
                if (vs.expand != 0)
                    ImGui::SetNextItemOpen(vs.expand > 0, ImGuiCond_Always);
                else if (vs.filter.IsActive())
                    ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            } else {
                flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
            }

            const bool open = ImGui::TreeNodeEx("##node", flags, "%s", label);
            const bool pushed = expandable && open; // we owe a TreePop()

            ImGui::TableNextColumn();
            if (opt.can_change_type) {
                Type picked{};
                ImGui::SetNextItemWidth(-FLT_MIN);
                if (TypeCombo("##type", value.Type(), opt.allow_null_type, picked)) {
                    value = MakeTDFValue(picked);
                    changed = true;
                    if (pushed)
                        ImGui::TreePop();
                    return false; // layout is stale this frame; redraw next frame
                }
            } else {
                ImGui::AlignTextToFramePadding();
                ImGui::TextColored(TypeColor(value.Type()), "%s", CE::TDF::TypeName(value.Type()));
            }
            ImGui::TableNextColumn();
            switch (value.Type()) {
                case Type::Object:
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("{ %zu member%s }", value.Size(), value.Size() == 1 ? "" : "s");
                    break;

                case Type::Array: {
                    auto& array = value.Get<CE::TDF::Array>();
                    if (!array.empty())
                        storage->SetInt(elem_type_key, static_cast<int>(array.front().Type()));
                    Type elem_type = static_cast<Type>(storage->GetInt(elem_type_key, static_cast<int>(Type::Int32)));

                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%zu x", array.size());
                    ImGui::SameLine();

                    Type picked{};
                    ImGui::SetNextItemWidth(110.0f);
                    if (TypeCombo("##elemtype", elem_type, false, picked)) {
                        storage->SetInt(elem_type_key, static_cast<int>(picked));
                        for (auto& e : array)
                            e = MakeTDFValue(picked);
                        if (!array.empty())
                            changed = true;
                    }
                    break;
                }

                case Type::Bytes:
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%zu bytes", value.Get<CE::TDF::Bytes>().size());
                    break;

                default:
                    changed |= DrawPrimitive(value);
                    break;
            }

            ImGui::TableNextColumn();
            bool remove = false;
            if (opt.can_delete) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.25f, 0.25f, 0.80f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.90f, 0.30f, 0.30f, 1.00f));
                remove = ImGui::SmallButton("x");
                ImGui::PopStyleColor(3);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Remove");
            }

            if (remove) {
                if (pushed)
                    ImGui::TreePop(); // previously skipped -> ImGui ID-stack assert
                return true;
            }

            if (!pushed)
                return false;

            if (value.IsObject()) {
                auto& object = value.Get<CE::TDF::Object>();

                for (auto it = object.begin(); it != object.end();) {
                    auto current = it++;
                    ImGui::PushID(current->first.c_str());
                    const bool rm = DrawNode(vs, current->first.c_str(), current->second, {}, changed);
                    ImGui::PopID();
                    if (rm) {
                        object.erase(current);
                        changed = true;
                    }
                }

                // "Add member" row. Key text is stored per container, not shared.
                static std::unordered_map<ImGuiID, std::string> pending_keys;
                std::string& key = pending_keys[new_key_id];

                ImGui::TableNextRow();

                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(-FLT_MIN);
                const bool enter = ImGui::InputTextWithHint("##new_key", "new member name", &key,
                                                            ImGuiInputTextFlags_EnterReturnsTrue);

                ImGui::TableNextColumn();
                Type new_type = static_cast<Type>(storage->GetInt(new_type_key, static_cast<int>(Type::Null)));
                Type picked{};
                ImGui::SetNextItemWidth(-FLT_MIN);
                if (TypeCombo("##new_type", new_type, true, picked)) {
                    storage->SetInt(new_type_key, static_cast<int>(picked));
                    new_type = picked;
                }

                ImGui::TableNextColumn();
                const bool exists = !key.empty() && object.find(key) != object.end();
                const bool can_add = !key.empty() && !exists;

                ImGui::BeginDisabled(!can_add);
                const bool clicked = ImGui::Button("+ Add member");
                ImGui::EndDisabled();

                if (exists && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    ImGui::SetTooltip("A member named \"%s\" already exists", key.c_str());

                if ((clicked || enter) && can_add) {
                    object.emplace(key, MakeTDFValue(new_type));
                    key.clear();
                    changed = true;
                }
            } else if (value.IsArray()) {
                auto& array = value.Get<CE::TDF::Array>();
                const Type elem_type = static_cast<Type>(storage->GetInt(elem_type_key, static_cast<int>(Type::Int32)));

                // Elements can't change type individually: TDF requires uniform arrays.
                const NodeOptions elem_opt{true, false, false};

                std::vector<size_t> indices_to_remove;

                for (size_t i = 0; i < array.size(); ++i) {
                    ImGui::PushID(static_cast<int>(i));

                    const std::string idx = "[" + std::to_string(i) + "]";
                    const bool rm = DrawNode(vs, idx.c_str(), array[i], elem_opt, changed);

                    ImGui::PopID();

                    if (rm)
                        indices_to_remove.push_back(i);
                }

                for (auto it = indices_to_remove.rbegin(); it != indices_to_remove.rend(); ++it) {
                    array.erase(array.begin() + static_cast<std::ptrdiff_t>(*it));
                    changed = true;
                }

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(2);
                if (ImGui::Button("+ Add element")) {
                    array.push_back(MakeTDFValue(elem_type));
                    changed = true;
                }
            } else if (value.Type() == Type::Bytes) {
                changed |= DrawBytesRows(value.Get<CE::TDF::Bytes>());
            }

            ImGui::TreePop();
            return false;
        }
    } // namespace

    std::string TDFEditor::GetWindowName() {
        std::string name = mTDFPath.empty()
            ? "TDF Editor - No file loaded"
            : "TDF Editor - " + mTDFPath;

        if (mDirty)
            name += '*';

        name += "###TDFEditor_";
        name += mTDFPath;

        return name;
    }

    void TDFEditor::Open(std::string_view vfs_path) {
        if (!mEditorInstance.GetVFS().FileExists(vfs_path)) {
            ShowEditorErrorBox("TDF file does not exist: " + std::string(vfs_path));
            mWindowOpen = false;
            return;
        }

        auto file = mEditorInstance.GetVFS().OpenFile(vfs_path);
        if (!file) {
            mWindowOpen = false;
            ShowEditorErrorBox("Failed to open TDF file: " + std::string(vfs_path));
            return;
        }

        auto stream = std::make_unique<Common::FS::VFS::IStream>(std::move(file));
        try {
            mRootNode = std::make_shared<TDF>(TDF::Read(*stream));
        } catch (const std::exception& e) {
            mWindowOpen = false;
            ShowEditorErrorBox("TDF file error: " + std::string(e.what()));
            return;
        }

        mSavedRootNode = std::make_shared<TDF>(*mRootNode);
        mTDFPath = vfs_path;
        mDirty = false;
    }

    void TDFEditor::Close() {
        // Save();
        mWindowOpen = false;
        mTDFPath.clear();
        mRootNode.reset();
        mSavedRootNode.reset();
        mDirty = false;
    }

    void TDFEditor::Save() {
        if (!mEditorInstance.ProjectLoaded() || mTDFPath.empty() || !mRootNode)
            return;

        auto file = mEditorInstance.GetVFS().OpenFile(mTDFPath, Common::FS::VFS::OpenFlags::Write);
        if (!file) {
            ShowEditorErrorBox("Failed to save TDF file: " + mTDFPath);
            return;
        }

        auto stream = Common::FS::VFS::IOStream(std::move(file));
        mRootNode->Write(stream);

        mSavedRootNode = std::make_shared<TDF>(*mRootNode);
        mDirty = false;
    }

    void TDFEditor::Draw() {
        if (!mWindowOpen)
            return;

        const std::string name = GetWindowName();

        mEditorInstance.GetUILayout().DockWindow(
            name.c_str(),
            UI::DockPosition::Center
        );

        ImGui::SetNextWindowSize(
            ImVec2(680, 480),
            ImGuiCond_FirstUseEver
        );

        bool window_open = true;

        const bool visible = ImGui::Begin(name.c_str(), &window_open);

        if (!window_open) {
            mCloseRequested = true;
        }

        if (!visible) {
            ImGui::End();
            return;
        }

        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
            mEditorInstance.GetAssetEditorManager().SetLastFocusedEditor(this);
        }

        auto project = mEditorInstance.GetProject();
        if (!project) {
            ImGui::TextDisabled("No Project loaded");
            ImGui::End();
            return;
        }

        if (!mRootNode) {
            ImGui::End();
            return;
        }

        const TDF before = *mRootNode;
        TDF working = before;
        bool changed = false;
        mView.filter.Draw("Filter", 220.0f);
        ImGui::SameLine();

        if (ImGui::Button("Expand all"))
            mView.expand = +1;

        ImGui::SameLine();

        if (ImGui::Button("Collapse all"))
            mView.expand = -1;

        ImGui::Separator();

        constexpr ImGuiTableFlags kTableFlags =
            ImGuiTableFlags_Resizable |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_SizingFixedFit;

        if (ImGui::BeginTable("##tdf_tree", 4, kTableFlags)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.35f);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 110.0f);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.65f);
            ImGui::TableSetupColumn(
                "##actions",
                ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize,
                28.0f
            );

            ImGui::TableHeadersRow();

            ImGui::PushID("root");
            DrawNode(mView, "Root", working, NodeOptions{false, true, true}, changed);
            ImGui::PopID();

            ImGui::EndTable();
        }

        mView.expand = 0;

        if (changed) {
            project->GetUndoRedoSys().ExecuteCommand<TDFEditCommand>(
                mRootNode,
                before,
                working
            );
        }

        // Compare every frame so undo/redo also updates the dirty state.
        mDirty = !mSavedRootNode || (*mRootNode != *mSavedRootNode);

        ImGui::End();
    }
}
