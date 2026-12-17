#include "ce_runtime/input/mouse.hpp"

#include <algorithm>

#include "ce_runtime/common/sdl_events.hpp"

namespace CE::Input {

    Mouse::Mouse(int windowID) : mWindowID(windowID) {}

    constexpr int Mouse::ToIndex(MouseButtons button) {
        switch (button) {
        case MouseButtons::Left:
            return 0;
        case MouseButtons::Middle:
            return 1;
        case MouseButtons::Right:
            return 2;
        case MouseButtons::X1:
            return 3;
        case MouseButtons::X2:
            return 4;
        default:
            return -1;
        }
    }

    void Mouse::Update() {
        mPrevious = mCurrent;

        mDX = mDY = 0;
        mWheelX = mWheelY = 0;

        float x = 0.0f, y = 0.0f;
        SDL_GetMouseState(&x, &y);
        mX = static_cast<int>(x);
        mY = static_cast<int>(y);

        auto indices = CE::SDL_Events::GetWindowEventIndices(mWindowID);

        for (size_t idx : indices) {
            const SDL_Event& event = CE::SDL_Events::gEvents[idx];

            switch (event.type) {

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                auto btn = static_cast<MouseButtons>(event.button.button);
                int i = ToIndex(btn);

                if (i >= 0) {
                    mCurrent[i] = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
                }
                break;
            }

            case SDL_EVENT_MOUSE_MOTION: {
                mX = event.motion.x;
                mY = event.motion.y;

                mDX += event.motion.xrel;
                mDY += event.motion.yrel;
                break;
            }

            case SDL_EVENT_MOUSE_WHEEL: {
                mWheelX += event.wheel.x;
                mWheelY += event.wheel.y;
                break;
            }
            }
        }
    }

    bool Mouse::IsButtonDown(MouseButtons button) const {
        int i = ToIndex(button);
        return (i >= 0) ? mCurrent[i] : false;
    }

    bool Mouse::IsButtonPressed(MouseButtons button) const {
        int i = ToIndex(button);
        return (i >= 0) ? (mCurrent[i] && !mPrevious[i]) : false;
    }

    bool Mouse::IsButtonReleased(MouseButtons button) const {
        int i = ToIndex(button);
        return (i >= 0) ? (!mCurrent[i] && mPrevious[i]) : false;
    }

    void Mouse::SetCursorVisibility(MouseVisibility visiblity) {
        if (visiblity == MouseVisibility::Shown) {
            SDL_ShowCursor();
        } else {
            SDL_HideCursor();
        }
    }

    void Mouse::LockCursor(bool lock) {
        SDL_Window* window = SDL_GetWindowFromID(static_cast<SDL_WindowID>(mWindowID));

        SDL_SetWindowRelativeMouseMode(window, lock);
    }
} // namespace CE::Input
