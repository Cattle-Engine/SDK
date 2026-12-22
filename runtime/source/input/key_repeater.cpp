#include "ce_runtime/input/key_repeat.hpp"

namespace CE::Input {
    bool KeyRepeat::Update(bool is_down, bool just_pressed, float delta_time) {
        if (!is_down) {
            Reset();
            return false;
        }

        if (just_pressed) {
            mHeldTime = 0.0f;
            mRepeatTimer = 0.0f;
            return true;
        }

        mHeldTime += delta_time;

        if (mHeldTime < mInitialDelay)
            return false;

        mRepeatTimer += delta_time;

        if (mRepeatTimer >= mRepeatInterval) {
            mRepeatTimer -= mRepeatInterval;
            return true;
        }

        return false;
    }

    void KeyRepeat::Reset() {
        mHeldTime = 0.0f;
        mRepeatTimer = 0.0f;
    }
}