#include <memory>
#include <stdexcept>
#include <SDL3/SDL.h>

#include "ce_runtime/instance/base_instance.hpp"
#include "ce_runtime/common/window.hpp"

#include "ce_runtime/common/misc/error_box.hpp"
#include "ce_runtime/common/tracelog.hpp"
#include "ce_runtime/rendering/renderer.hpp"

namespace CE {
    int BaseInstance::Bootstrap_Video(CE::Renderer::GPUDeviceHandle gpu_device) {
        if (mConf.headless) {
            CE_LOG(LogLevel::Debug, "[BaseInstance::Bootstrap_Video] mConf.headless was set, creating no-op renderer and window");
            
            mRenderer = std::unique_ptr<Renderer::IRenderer>(
                Renderer::CreateRenderer(RendererBackend::None, mVFS.get())
            );
            
            mWindow = std::make_unique<Common::Window>(
                GetGameStateManager(),
                *mVFS,
                mConf.window_title,
                Common::Window::WindowSize{mConf.window_width, mConf.window_height},
                0,
                true
            );
            
            return 0;
        }
        
        mRenderer = std::unique_ptr<CE::Renderer::IRenderer>(CE::Renderer::CreateRenderer(gpu_device->backend, mVFS.get()));
        mRenderer->PreWinInit();

        CE_LOG(CE::LogLevel::Info, "[Window] Window title: {}", mConf.window_title);
        CE_LOG(CE::LogLevel::Info, "[Window] Window size: {} width, {} height", mConf.window_width,
               mConf.window_height);
        CE_LOG(CE::LogLevel::Info, "[Window] Window renderer: {}", mConf.renderer_name);
        CE_LOG(CE::LogLevel::Info, "[Window] Max fps: {}", mConf.max_fps);

        SDL_WindowFlags window_flags = 0;
        if (mRendererBackend == RendererBackend::OpenGL)
            window_flags |= SDL_WINDOW_OPENGL;
        if (mConf.window_resizable)
            window_flags |= SDL_WINDOW_RESIZABLE;

        try {
            mWindow = std::make_unique<Common::Window>(
                *mGameStateManager,
                *mVFS,
                mConf.window_title,
                Common::Window::WindowSize{mConf.window_width, mConf.window_height},
                window_flags);
        } catch (const std::runtime_error& e) {
            ShowError("Failed to create game window :{");
            return 3;
        }

        if (mConf.window_mode == Common::Window::WindowMode::Fullscreen) {
            if (!mWindow->SetWindowMode(Common::Window::WindowMode::Fullscreen)) {
                mWindow->HideWindow(true);
                ShowError("Failed to set game window to fullscreen");
                return 4;
            }
        }

        if (gpu_device->backend == RendererBackend::None) {
            mWindow->HideWindow(true);
        }

        int rei = mRenderer->Init(mWindow->GetWindow(), mDebug, gpu_device);
        if (rei != 0) {
            return 4 + rei;
        }
        return 0;
    }
} // namespace CE