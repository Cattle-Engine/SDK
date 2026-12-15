#include "ce_runtime/engine.hpp"

#include <filesystem>
#include <format>

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>
#include <SDL3_ttf/SDL_ttf.h>

#include "ce_runtime/bootstrap/engine.hpp"
#include "ce_runtime/common/misc/renderer_name_2_string.hpp"
#include "ce_runtime/common/sdl_events.hpp"
#include "ce_runtime/common/tracelog.hpp"
#include "ce_runtime/rendering/renderer.hpp"
#include "ce_runtime/settings.hpp"
#include "ce_runtime/version.hpp"
#include "ce_common/tracelog.hpp"
namespace FS = std::filesystem;

namespace CE {
    Engine::Engine(std::string datafilename, bool debug, const EngineArguements& args) {
        CE_LOG(CE::LogLevel::Info, "Cattle Engine");
        CE_LOG(CE::LogLevel::Info, "CE Version: {}", CE::Version::GetBuildString());

        // Parse arguments and activate certain settings and shish
        mEngineArgs = args;
        mDataFileName = datafilename;
        CE_LOG(CE::LogLevel::Info, "[Engine] Game-data filepath: {}", mDataFileName);

        if (!FS::exists(mDataFileName)) {
            throw std::runtime_error("[Engine] Base game data file does not exist!");
        }

        int ggi_result = Bootstrap::Engine::GetGameInfo(mGameInfo, mDataFileName, debug);

        if (ggi_result != 0) {
            throw std::runtime_error("[Engine] Failed to get gameinfo");
        }

        CE::Settings::SettingsManager msettings(
            mGameInfo, 1714284757 /*Why this large number? Its ENGINEC encoded to smth like base26*/);

        Common::RendererName2String(msettings.Settings.rendererName, mBackend);
        CE_LOG(LogLevel::Info, "[Engine] Rendererbackend name: {}", msettings.Settings.rendererName);

        const int count = SDL_GetNumVideoDrivers();

        CE_LOG(LogLevel::Debug, "Available SDL video drivers: {}", count);

        for (int i = 0; i < count; ++i) {
            CE_LOG(LogLevel::Debug, "SDL video driver [{}]: {}", i, SDL_GetVideoDriver(i));
        }

        if (msettings.Settings.rendererName != "None") {
            if (!SDL_Init(SDL_INIT_VIDEO)) {
                CE_LOG(LogLevel::Fatal, "[Engine] SDL_Init(SDL_INIT_VIDEO) failed: {}", SDL_GetError());
                throw std::runtime_error("[Engine] SDL_Init(SDL_INIT_VIDEO) failed");
            }
        }


        const char* video_driver_name = SDL_GetCurrentVideoDriver();

        CE_LOG(LogLevel::Debug, "Current SDL video driver {}", video_driver_name ? video_driver_name : "nullptr");

        CE_LOG(LogLevel::Info, "[Engine] Creating GPU handle");

        mGPUHandle = Renderer::CreateGPUDevice(
            args.headless ? RendererBackend::None : mBackend,
            mEngineArgs.DebugVideo
        );

        if (mGPUHandle == nullptr) {
            CE_LOG(LogLevel::Warn,
                   "[Engine] Failed to create requested GPU device (backend {}). Falling back to Software renderer.",
                   static_cast<int>(mBackend));
            mBackend = RendererBackend::Software;
            mGPUHandle = Renderer::CreateGPUDevice(mBackend, true);
            if (mGPUHandle == nullptr) {
                CE_LOG(LogLevel::Fatal, "[Engine] Failed to create any GPU device (including Software)");
                throw std::runtime_error("[Engine] Failed to create any GPU device (including Software)");
            }
        }

        CE_LOG(LogLevel::Info, "[Engine] Created GPU handle");
        // idk what else to put here
    }

    bool Engine::CreateInstance(std::string name, bool debug, std::optional<std::string> datafilename) {
        std::string file2use;
        CE_LOG(LogLevel::Info, "[Engine] Attempting to make instance");
        if (datafilename) {
            CE_LOG(LogLevel::Debug, "[Engine] Data file path was provided");
            file2use = *datafilename;
        } else {
            file2use = mDataFileName;
            CE_LOG(LogLevel::Debug, "[Engine] No data file path provided");
        }

        try {
            InstanceHandle handle = std::make_unique<GameInstance>(file2use.c_str(), debug, mGPUHandle, mEngineArgs);
            mInstances[name] = std::move(handle);
        } catch (std::runtime_error& e) {
            CE_LOG(CE::LogLevel::Fatal, "[Engine] Fatal error creating instance\n {}", e.what());
            return false;
        }

        CE_LOG(LogLevel::Info, "[Engine] Created instance with ID of: {}", gGlobalInstanceCounter);
        return true;
    }

    bool Engine::DestroyInstance(std::string name) {
        auto handle = mInstances.find(name);

        if (handle != mInstances.end()) {
            CE_LOG(LogLevel::Info, "[Engine] Deleting engine with ID of: {} ", handle->second->GetInstanceID());
            handle->second.reset();
            mInstances.erase(name);
            return true;
        } else {
            CE_LOG(LogLevel::Error, "[Engine] Instance {} does not exist!", name);
            return false;
        }
    }

    int Engine::UpdateInstance(std::string name) {
        auto handle = mInstances.find(name);

        if (handle != mInstances.end()) {
            return handle->second->Update();
        } else {
            CE_LOG(LogLevel::Error, "[Engine] Instance {} does not exist!", name);
            return 0;
        }
    }

    int Engine::Run() {
        CE_LOG(LogLevel::Info, "[Engine] Starting main loop");

        while (mRunning && !mInstances.empty()) {
            CE::SDL_Events::Update();

            for (const auto& e : CE::SDL_Events::gEvents) {
                if (e.type == SDL_EVENT_QUIT) {
                    CE_LOG(LogLevel::Info, "[Engine] Quit event received");
                    mRunning = false;
                }
            }

            for (auto it = mInstances.begin(); it != mInstances.end();) {
                if (!it->second) {
                    it = mInstances.erase(it);
                    continue;
                }

                if (it->second->ShouldExit()) {
                    CE_LOG(LogLevel::Info, "[Engine] Instance {} requested shutdown", it->second->GetInstanceID());

                    it = mInstances.erase(it);
                    continue;
                }

                it->second->Update();
                ++it;
            }
        }

        CE_LOG(LogLevel::Info, "[Engine] All instances closed. Shutting down.");
        return 0;
    }

    Engine::~Engine() {
        for (auto& [name, instanceinfo] : mInstances) {
            instanceinfo.reset();
        }
        mInstances.clear();

        Renderer::DestroyGPUDevice(mGPUHandle);
        mGPUHandle.reset();
        SDL_Quit();
    }
} // namespace CE
