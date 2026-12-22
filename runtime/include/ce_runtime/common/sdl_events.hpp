#pragma once

#include <span>
#include <unordered_map>
#include <vector>

#include <SDL3/SDL.h>
#include <ce_runtime_api.h>

// Due to the lovely way SDL handles events I'm having to create
// an event manager...

namespace CE::SDL_Events {
    extern CE_EXPORT std::vector<SDL_Event> gEvents;
    extern CE_EXPORT std::unordered_map<SDL_WindowID, std::vector<size_t>> gWindowEventIndices;
    CE_EXPORT void Update();
    CE_EXPORT std::span<const size_t> GetWindowEventIndices(int windowID);
} // namespace CE::SDL_Events