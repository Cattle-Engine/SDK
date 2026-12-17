#pragma once

#include <array>
#include <cstdint>

#include <SDL3/SDL.h>

namespace CE::Input {
    enum class MouseButtons {
        Left = SDL_BUTTON_LEFT,
        Middle = SDL_BUTTON_MIDDLE,
        Right = SDL_BUTTON_RIGHT,
        X1 = SDL_BUTTON_X1,
        X2 = SDL_BUTTON_X2,
    };

    enum class MouseVisibility { Hidden, Shown };

    class Mouse {
      public:
        Mouse(int windowID);

        // Called by instance every frame
        void Update();

        bool IsButtonDown(MouseButtons button) const;
        bool IsButtonPressed(MouseButtons button) const;
        bool IsButtonReleased(MouseButtons button) const;

        int GetX() const {
            return mX;
        }
        int GetY() const {
            return mY;
        }

        int GetDeltaX() const {
            return mDX;
        }
        int GetDeltaY() const {
            return mDY;
        }

        int GetWheelX() const {
            return mWheelX;
        }
        int GetWheelY() const {
            return mWheelY;
        }

        void SetCursorVisibility(MouseVisibility visiblity);
        void LockCursor(bool lock);

      private:
        static constexpr int ToIndex(MouseButtons button);
        int mWindowID;

        std::array<bool, 5> mCurrent{};
        std::array<bool, 5> mPrevious{};

        int mX = 0, mY = 0;
        int mDX = 0, mDY = 0;

        int mWheelX = 0, mWheelY = 0;
    };

} // namespace CE::Input