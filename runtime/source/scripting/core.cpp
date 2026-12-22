#include <format>
#include <memory>
#include <string>

#include "ce_runtime/audio/audio.hpp"
#include "ce_runtime/common/core/game_state.hpp"
#include "ce_runtime/common/misc/gameinfo.hpp"
#include "ce_runtime/common/tracelog.hpp"
#include "ce_runtime/input/input_binder.hpp"
#include "ce_runtime/input/text.hpp"
#include "ce_runtime/scripting/angelscript.hpp"
#include "ce_runtime/scripting/debugger.hpp"
#include "ce_common/as_compiler/modules.hpp"
#include "ce_common/as_compiler/bytecode.hpp"
#include "ce_runtime/scripting/bindings/bindings_list.hpp"
#include "ce_runtime/common/fs/ifile_stream.hpp"

#include <angelscript.h>
#include <scriptarray/scriptarray.h>
#include <scripthandle/scripthandle.h>
#include <scriptstdstring/scriptstdstring.h>

namespace {
    const char* ToString(asEMsgType type) {
        switch (type) {
        case asMSGTYPE_ERROR:
            return "Error";
        case asMSGTYPE_WARNING:
            return "Warning";
        case asMSGTYPE_INFORMATION:
            return "Information";
        default:
            return "Unknown";
        }
    }
} // namespace

namespace CE::Scripting {
    Runtime::Runtime(
        Common::FS::VFS::VFS& vfs, 
        GameInfo& game_info, 
        Settings::SettingsManager& settings_manager, 
        GameInstance& instance,
        Renderer::IRenderer& renderer,
        Renderer::Resources::ModelRenderer& model_renderer, 
        Renderer::Resources::TextureManager& texture_manager,
        Renderer::Resources::ShaderManager& shader_manager,
        Assets::Fonts::FontManager& font_manager,
        Assets::Model3DImporter::ModelImporter& model_importer,
        Renderer::Resources::GPUMeshManager& gpu_mesh_manager,
        Renderer::Resources::MaterialManager& material_manager,
        Assets::Animations::AnimatedTextureManager& animated_texture_manager, 
        Input::Keyboard& keyboard,
        Input::Mouse& mouse, 
        Input::TextInput& text_input,
        Input::Bindings::BindingManager& binding_manager, 
        CE::Common::Containers::RendererResourcesNameRegistry& renderer_resources_name_registry,
        bool output_debug_info, 
        std::string output_debug_as_info_path, 
        Common::Window& window,
        Core::GameState::GameStateManager& game_state_manager,
        Audio::Resources::AudioManager* audio_manager,
        Core::Audio::AudioSystem* audio_system
    )
        : mRendererResourcesNameRegistry(renderer_resources_name_registry),
          mVFS(vfs),
          mGameInfo(game_info),
          mSettingsManager(settings_manager),
          mInstance(instance),
          mGameStateManager(game_state_manager),
          mRenderer(renderer),
          mModelRenderer(model_renderer),
          mTextureManager(texture_manager),
          mShaderManager(shader_manager),
          mFontManager(font_manager),
          m3DModelImporter(model_importer),
          mGPUMeshManager(gpu_mesh_manager),
          mMaterialManager(material_manager),
          mAnimationManager(animated_texture_manager),
          mKeyboard(keyboard),
          mMouse(mouse),
          mInputBindingManager(binding_manager),
          mTextInput(text_input),
          mWindow(window),
          mAudioManager(audio_manager),
          mAudioSystem(audio_system) {
        mOutputDebugASInfo = output_debug_info;
        OutputDebugASInfoPath = output_debug_as_info_path;
        mScriptBindings = std::make_unique<CE::Scripting::Bindings::ScriptBindings>();
    }

    Runtime::~Runtime() {
        ReleaseStateCallbacks();
        mScriptBindings.reset();
        if (mUpdateCtx != nullptr) {
            mUpdateCtx->Release();
            mUpdateCtx = nullptr;
        }

        if (mImGuiCtx != nullptr) {
            mImGuiCtx->Release();
            mImGuiCtx = nullptr;
        }

        if (mContext != nullptr) {
            mContext->Release();
            mContext = nullptr;
        }

        if (mScriptEngine != nullptr) {
            mScriptEngine->ShutDownAndRelease();
            mScriptEngine = nullptr;
        }
    }

    bool Runtime::Fail(const std::string& message) {
        mLastError = message;
        CE_LOG(LogLevel::Fatal, "[AngelScript] {}", message);
        return false;
    }

    bool Runtime::Init() {
        mScriptEngine = asCreateScriptEngine();
        if (mScriptEngine == nullptr) {
            return Fail("Failed to create AngelScript engine");
        }
        CE_LOG(LogLevel::Info, "[AngelScript] Created AngelScript engine");

        if (mScriptEngine->SetMessageCallback(asFUNCTION(MessageCallback), this, asCALL_CDECL) != 0) {
            CE_LOG(LogLevel::Error, "[Angelscript] Failed to set message callback");
            return false;
        }

        RegisterStdString(mScriptEngine);
        RegisterScriptArray(mScriptEngine, true /* enable gc support */);
        RegisterStdStringUtils(mScriptEngine);
        RegisterScriptHandle(mScriptEngine);

        if (!mScriptBindings->RegisterAllBindings(*mScriptEngine, *this)) {
            return false;
        }

        mContext = mScriptEngine->CreateContext();
        if (mContext == nullptr) {
            return Fail("Failed to create AngelScript script context");
        }

        // enables character literals ('a' is a character literal)
        mScriptEngine->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, true);
        // multi-line strings
        mScriptEngine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, true);
        // enable scoped enums likee enum class in C++
        mScriptEngine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, true);

        CE_LOG(LogLevel::Info, "[AngelScript] Runtime initialised");
        
        if (mOutputDebugASInfo) {
            ExportAngelscriptConfig(OutputDebugASInfoPath);
        }    
    
        return true;
    }

    bool Runtime::RunStartup() {
        mLastError.clear();
        mCompilerSymbolNames.clear();
        mScriptModule = mScriptEngine->GetModule("main", asGM_ALWAYS_CREATE);
        if (mScriptModule == nullptr) {
            return Fail("Failed to create AngelScript script module");
        }

        std::vector<Impl::GeneratedScriptSection> sections;
        std::string main_entrypoint;
        std::string update_entrypoint;
        std::string imgui_entrypoint;

        auto startup_file = mVFS.OpenFile(mGameInfo.startupFileName);

        if (!startup_file) {
            return Fail("Failed to open startup script: " + mGameInfo.startupFileName);
        }

        if (startup_file->IsOpen()) {
            auto stream = Common::FS::VFS::IStream(std::move(startup_file));
            Impl::ByteCodeReader bytecode(stream);

            int status = bytecode.Load();
            if (status != 0) {
                return Fail(std::format("Failed to load bytecode, return code {}", status));
            }
            
            const int r = mScriptModule->LoadByteCode(bytecode.GetByteCode());
            if (r < 0) {
                return Fail(std::format("Failed to load AngelScript bytecode, code {}", r));
            }

            if (!RegisterAttributeCallbacks(bytecode.Attributes())) {
                return false;
            }

            main_entrypoint = bytecode.GetEntryPoint("main");
            update_entrypoint = bytecode.GetEntryPoint("update");
            imgui_entrypoint = bytecode.GetEntryPoint("imgui");

            mSectionInfos = bytecode.GetSections();

            mScriptDebugger = std::make_shared<ScriptDebugger>(bytecode.GetDebugSymbols());
            mScriptDebugger->SetEngine(mScriptEngine);
        }

        int r = 0;

        asIScriptFunction* func =
            main_entrypoint.empty() ? nullptr : mScriptModule->GetFunctionByName(main_entrypoint.c_str());

        if (!func) {
            return Fail("AngelScript entrypoint 'void main()' was not found");
        }

        asIScriptContext* ctx = CreateContext("Startup");
        if (ctx == nullptr) {
            return Fail("Failed to create AngelScript startup context");
        }

        ctx->Prepare(func);

        r = ctx->Execute();
        if (r != asEXECUTION_FINISHED) {
        #ifdef CE_DEBUG
            mScriptDebugger->Detach(ctx);
        #endif
            ctx->Release();
            return Fail(std::format("AngelScript main() execution failed with code {}", r));
        }

        ctx->Release();
        mUpdateFunc = update_entrypoint.empty() ? nullptr : mScriptModule->GetFunctionByName(update_entrypoint.c_str());
        if (mUpdateFunc == nullptr) {
            CE_LOG(LogLevel::Warn, "[AngelScript] No 'void update()' function found");
        } else {
            mUpdateCtx = CreateContext("Update");
            if (mUpdateCtx == nullptr) {
                return Fail("Failed to create AngelScript update context");
            }
        }

        mImGuiFunc = imgui_entrypoint.empty() ? nullptr : mScriptModule->GetFunctionByName(imgui_entrypoint.c_str());
        if (mImGuiFunc != nullptr) {
            mImGuiCtx = CreateContext("ImGui");
            if (mImGuiCtx == nullptr) {
                return Fail("Failed to create AngelScript imgui context");
            }
        }

        CE_LOG(LogLevel::Info, "[AngelScript] Startup completed");
        return true;
    }

    bool Runtime::RunUpdate() {
        if (!mUpdateFunc || !mUpdateCtx)
            return true;
        int r = 0;
        if (mUpdateCtx->GetState() == asEXECUTION_SUSPENDED) {
        #ifdef CE_DEBUG
            if (mScriptDebugger && mScriptDebugger->IsContextPaused(mUpdateCtx))
                return true;
        #endif
        } else {
            r = mUpdateCtx->Prepare(mUpdateFunc);
            if (r < 0) {
                return Fail(std::format("Failed to prepare AngelScript update() with code {}", r));
            }
        }

        r = mUpdateCtx->Execute();
        if (r == asEXECUTION_SUSPENDED)
            return true;
        #ifdef CE_DEBUG
            if (mScriptDebugger)
                mScriptDebugger->Detach(mUpdateCtx);
        #endif
        if (r != asEXECUTION_FINISHED) {
            return Fail(std::format("AngelScript update() execution failed with code {}", r));
        }

        return true;
    }

    bool Runtime::RunImGui() {
        if (!mImGuiFunc || !mImGuiCtx)
            return true;

        int execute_result = 0;
        if (mImGuiCtx->GetState() == asEXECUTION_SUSPENDED) {
        #ifdef CE_DEBUG
            if (mScriptDebugger && mScriptDebugger->IsContextPaused(mImGuiCtx))
                return true;
        #endif
        } else {
            const int prepare_result = mImGuiCtx->Prepare(mImGuiFunc);
            if (prepare_result < 0) {
                return Fail(std::format("Failed to prepare AngelScript imgui() with code {}", prepare_result));
            }
        }

        execute_result = mImGuiCtx->Execute();
        if (execute_result == asEXECUTION_SUSPENDED)
            return true;
        #ifdef CE_DEBUG
            if (mScriptDebugger)
                mScriptDebugger->Detach(mImGuiCtx);
        #endif
        if (execute_result != asEXECUTION_FINISHED) {
            return Fail(std::format("AngelScript imgui() execution failed with code {}", execute_result));
        }

        return true;
    }

    const std::string& Runtime::GetLastError() const {
        return mLastError;
    }

    void Runtime::MessageCallback(const asSMessageInfo* msg, void* param) {
        auto* runtime = static_cast<Runtime*>(param);
        if (msg == nullptr || runtime == nullptr) {
            return;
        }

        std::string diagnostic = msg->message ? msg->message : "";
        for (const auto& [internal_name, source_name] : runtime->mCompilerSymbolNames) {
            size_t position = 0;
            while ((position = diagnostic.find(internal_name, position)) != std::string::npos) {
                diagnostic.replace(position, internal_name.size(), source_name);
                position += source_name.size();
            }
        }

        const std::string message =
            std::format("[AngelScript] {}:{}:{} {}: {}", msg->section ? msg->section : "<unknown>", msg->row, msg->col,
                        ToString(msg->type), diagnostic);

        switch (msg->type) {
        case asMSGTYPE_ERROR:
            runtime->mLastError = message;
            CE_LOG(LogLevel::Error, "{}", message);
            break;
        case asMSGTYPE_WARNING:
            CE_LOG(LogLevel::Warn, "{}", message);
            break;
        case asMSGTYPE_INFORMATION:
        default:
            CE_LOG(LogLevel::Info, "{}", message);
            break;
        }
    }

    bool Runtime::RegisterAttributeCallbacks(const Impl::AttributeIndex& attributes) {
        for (const auto& attribute : attributes.All()) {
            if (attribute.Target != Impl::AttributeTarget::Function) {
                continue;
            }

            if (attribute.Name == "StateEvent") {
                asIScriptFunction* function = mScriptModule->GetFunctionByName(attribute.InternalName.c_str());
                if (!function) {
                    CE_CF_LOG(LogLevel::Error, "Failed to get function '{}'", attribute.InternalName);
                    return false;
                }

                SubscribeStateEvent(
                    std::get<std::string>(attribute.Arguments[0]),
                    std::get<std::string>(attribute.Arguments[1]), 
                    function
                );

                continue;
            }

            // Built-in event: the attribute name is the event identifier.
            if (attribute.Name == "StateEnter"
                || attribute.Name == "StateExit"
                || attribute.Name == "WindowFocusLostFullscreen"
                || attribute.Name == "WindowFocusLostBorderless"
                || attribute.Name == "WindowFocusLostWindowed"
                || attribute.Name == "WindowFocusGainedFullscreen"
                || attribute.Name == "WindowFocusGainedBorderless"
                || attribute.Name == "WindowFocusGainedWindowed"
                || attribute.Name == "Update"
                || attribute.Name == "Draw3D"
                || attribute.Name == "Draw2D"
                || attribute.Name == "DrawImGui"
                || attribute.Name == "WindowSizeChangeFullscreen"
                || attribute.Name == "WindowSizeChangeWindowed"
                || attribute.Name == "WindowModeChangedFullscreen"
                || attribute.Name == "WindowModeChangedBorderless"
                || attribute.Name == "WindowModeChangedWindowed"
                || attribute.Name == "SettingsReload") {
                asIScriptFunction* function = mScriptModule->GetFunctionByName(attribute.InternalName.c_str());
                if (!function) {
                    CE_CF_LOG(LogLevel::Error, "Failed to get function '{}'", attribute.InternalName);
                    return false;
                }

                SubscribeStateEvent(
                    std::get<std::string>(attribute.Arguments[0]),
                    attribute.Name,
                    function
                );
            }
        }

        return true;
    }
} // namespace CE::Scripting
