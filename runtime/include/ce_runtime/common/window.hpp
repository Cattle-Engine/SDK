#pragma once

#include <string>

#include <SDL3/SDL.h>

#include "ce_runtime/common/core/game_state.hpp"
#include "ce_runtime/common/fs/vfs.hpp"
#include "ce_runtime/common/misc/window_mode.hpp"

namespace CE::Common {
    class Window {
        public:
            using WindowMode = ::CE::Common::WindowMode;

            // size in pixels
            struct WindowSize {
                int w, h;
            };

            // Can throw std::runtime error if failed
            Window(
                Core::GameState::GameStateManager& game_state, 
                Common::FS::VFS::VFS& vfs, 
                const std::string& window_title, 
                WindowSize size, SDL_WindowFlags flags,
                bool headless = false
            );
            
            ~Window();

            SDL_Window* GetWindow();
            
            // hides a window from the taskbar, desktop and hides the window itself.
            void HideWindow(bool hidden);
            bool IsHidden();

            // hides a window and has an icon on the taskbar
            void MinimiseWindow(bool minimised);
            bool IsMinimised();

            void MaximiseWindow(bool maximised);
            bool IsMaxmimised();

            /*
                On fullscreen we use a user defined resolution, the same for windowed.
                On borderless window it will ALWAYS be desktop resloution, the same for window resolution.
                I will add the ability to set the renderer resolution
            */
            bool SetWindowMode(WindowMode mode);
            WindowMode GetWindowMode();

            bool SetWindowSize(WindowSize window_size, WindowMode mode);
            // Returns {0,0} for borderless windows
            WindowSize GetWindowSize(WindowMode mode);

            bool SetWindowTitle(const std::string& title);
            // If no title, returns ""
            std::string GetWindowTitle();

            void SetWindowResizable(bool resizable);
            bool IsWindowResizable();

            bool SetWindowIcon(const std::string& path);

            // if the window is resizable, the stored interal window size is wrong, we call this on SDL_EVENT_WINDOW_RESIZED
            void OnWindowResized();
            
            bool IsHeadless() const { return mHeadless; }
        private:
            bool ApplyFullscreen(const SDL_DisplayMode* mode);

            SDL_Window* mWindow;
            bool mHeadless;
            Common::FS::VFS::VFS& mVFS; 
            Core::GameState::GameStateManager& mGameState;
            WindowMode mWindowMode = WindowMode::Borderless;
            WindowSize mWindowedSize;
            WindowSize mFullscreenSize;
    };
}