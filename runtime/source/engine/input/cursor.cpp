
#include <format>
#include <limits>
#include <utility>
#include <vector>

#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>

#include "ce_runtime/input/cursor.hpp"
#include "ce_runtime/common/tracelog.hpp"
#include "ce_common/result.hpp"

namespace CE::Input::Cursor {
    namespace {
        Result<SDL_Surface*> LoadSurfaceFromVFS(
            Common::FS::VFS::VFS& vfs,
            const std::string& path
        ) {
            auto file = vfs.OpenFile(path);

            if (!file) {
                return Error{
                    .message = "Failed to load file '" + path + "'",
                    .context = "VFS::OpenFile",
                };
            }

            const uint64_t size = file->Size();

            std::vector<uint8_t> buffer(static_cast<size_t>(size));

            if (!file->Read(buffer.data(), buffer.size())) {
                return Error{
                    .message = "Failed to read file '" + path + "'",
                    .context = "IFile::Read",
                };
            }

            SDL_IOStream* stream = SDL_IOFromConstMem(
                buffer.data(),
                buffer.size()
            );

            if (!stream) {
                return Error{
                    .message = SDL_GetError(),
                    .context = "SDL_IOFromConstMem",
                };
            }

            SDL_Surface* surface = IMG_Load_IO(stream, true);

            if (!surface) {
                return Error{
                    .message = SDL_GetError(),
                    .context = "IMG_Load_IO",
                };
            }

            return surface;
        }

        bool IsValidCursor(Cursor cursor) {
            return static_cast<size_t>(cursor) <
                static_cast<size_t>(Cursor::Count);
        }
    }

    CursorManager::CursorManager(
        Common::FS::VFS::VFS& vfs
    ) : mVFS(vfs) {}

    Status CursorManager::SetCursor(Cursor cursor) {
        if (!IsValidCursor(cursor)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid cursor index",
                .context = "CursorManager::SetCursor",
            });
        }

        auto* set = mCursorPool.Get(mCurrentSet);

        if (!set) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Failed to retrieve current cursor set",
                .context = "CursorManager::SetCursor",
            });
        }

        SDL_Cursor* cursor_ptr =
            set->cursors[static_cast<size_t>(cursor)];

        if (!cursor_ptr) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Requested cursor is not initialized",
                .context = "CursorManager::SetCursor",
            });
        }

        if (!SDL_SetCursor(cursor_ptr)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = std::format(
                    "Failed to set cursor: {}",
                    SDL_GetError()
                ),
                .context = "SDL_SetCursor",
            });
        }

        return {};
    }

    Status CursorManager::SetCurrentCursorSet(CursorSet cursor_set) {
        auto* set = mCursorPool.Get(cursor_set);

        if (!set) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor set is not valid!",
                .context = "CursorManager::SetCurrentCursorSet",
            });
        }

        mCurrentSet = cursor_set;

        return {};
    }

    Result<CursorSet> CursorManager::CreateCursorSet() {
        CursorData data;

        for (size_t i = 0; i < SDL_SYSTEM_CURSOR_COUNT; i++) {
            data.cursors[i] = SDL_CreateSystemCursor(
                static_cast<SDL_SystemCursor>(i)
            );

            if (!data.cursors[i]) {
                Error error{
                    .message = std::format(
                        "Failed to create cursor {}, reason: {}",
                        i,
                        SDL_GetError()
                    ),
                    .context = "SDL_CreateSystemCursor",
                };

                CE_LOG(
                    LogLevel::Error,
                    "[CursorManager] {}",
                    error.message
                );

                return error;
            }
        }

        return mCursorPool.Emplace(std::move(data));
    }

    void CursorManager::UnloadCursorSet(CursorSet set) {
        if (!mCursorPool.Contains(set)) {
            CE_CF_LOG(LogLevel::Error, "Cursor set not found");
            return;
        }

        if (set == mCurrentSet) {
            mCurrentSet = CursorSet{};
            SDL_SetCursor(SDL_GetDefaultCursor());
        }

        if (!mCursorPool.Erase(set)) {
            CE_CF_LOG(LogLevel::Error, "Failed to erase cursor set");
        }
    }

    Status CursorManager::LoadCursor(
        CursorSet cursor_set,
        Cursor cursor,
        const std::string& path,
        glm::vec2 hotspot
    ) {
        if (!IsValidCursor(cursor)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid cursor index",
                .context = "CursorManager::LoadCursor",
            });
        }

        auto* set = mCursorPool.Get(cursor_set);

        if (!set) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor set does not exist!",
                .context = "CursorManager::LoadCursor",
            });
        }

        if (hotspot.x < 0 || hotspot.y < 0 ||
            hotspot.x > std::numeric_limits<int>::max() ||
            hotspot.y > std::numeric_limits<int>::max()
        ) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid cursor hotspot",
                .context = "CursorManager::LoadCursor",
            });
        }

        auto surface_result = LoadSurfaceFromVFS(mVFS, path);

        if (!surface_result) {
            CE_LOG_ERROR_RETURN(surface_result.GetError());
        }

        SDL_Surface* surface = surface_result.Value();

        if (hotspot.x >= surface->w || hotspot.y >= surface->h) {
            SDL_DestroySurface(surface);

            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor hotspot is outside the image bounds",
                .context = "CursorManager::LoadCursor",
            });
        }

        SDL_Cursor* new_cursor = SDL_CreateColorCursor(
            surface,
            static_cast<int>(hotspot.x),
            static_cast<int>(hotspot.y)
        );

        SDL_DestroySurface(surface);

        if (!new_cursor) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = SDL_GetError(),
                .context = "SDL_CreateColorCursor",
            });
        }

        const size_t index = static_cast<size_t>(cursor);

        if (set->cursors[index]) {
            SDL_DestroyCursor(set->cursors[index]);
        }

        set->cursors[index] = new_cursor;

        return {};
    }

    Status CursorManager::LoadAnimatedCursor(
        CursorSet cursor_set,
        Cursor cursor,
        std::span<const CursorFrame> frames,
        glm::vec2 hotspot
    ) {
        if (!IsValidCursor(cursor)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid cursor index",
                .context = "CursorManager::LoadAnimatedCursor",
            });
        }

        auto* set = mCursorPool.Get(cursor_set);

        if (!set) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor set does not exist!",
                .context = "CursorManager::LoadAnimatedCursor",
            });
        }

        if (frames.empty() ||
            frames.size() > static_cast<size_t>(
                std::numeric_limits<int>::max()
            )) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid animated cursor frame count",
                .context = "CursorManager::LoadAnimatedCursor",
            });
        }

        if (hotspot.x < 0 || hotspot.y < 0 ||
            hotspot.x > std::numeric_limits<int>::max() ||
            hotspot.y > std::numeric_limits<int>::max()) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid cursor hotspot",
                .context = "CursorManager::LoadAnimatedCursor",
            });
        }

        std::vector<SDL_CursorFrameInfo> sdl_frames;
        sdl_frames.reserve(frames.size());

        SDL_Surface* first_surface = nullptr;

        for (const CursorFrame& frame : frames) {
            if (frame.duration == 0) {
                CE_CF_LOG_ERROR_RETURN(Error{
                    .message = "Animated cursor frame duration cannot be zero",
                    .context = "CursorManager::LoadAnimatedCursor",
                });
            }

            auto surface_result = LoadSurfaceFromVFS(
                mVFS,
                frame.texture_path
            );

            if (!surface_result) {
                for (auto& sdl_frame : sdl_frames) {
                    SDL_DestroySurface(sdl_frame.surface);
                }

                CE_LOG_ERROR_RETURN(surface_result.GetError());
            }

            SDL_Surface* surface = surface_result.Value();

            if (!first_surface) {
                first_surface = surface;
            } else if (
                surface->w != first_surface->w ||
                surface->h != first_surface->h
            ) {
                SDL_DestroySurface(surface);

                for (auto& sdl_frame : sdl_frames) {
                    SDL_DestroySurface(sdl_frame.surface);
                }

                CE_CF_LOG_ERROR_RETURN(Error{
                    .message = "All animated cursor frames must have identical dimensions",
                    .context = "CursorManager::LoadAnimatedCursor",
                });
            }

            sdl_frames.push_back({
                .surface = surface,
                .duration = static_cast<Uint32>(static_cast<int>(frame.duration)),
            });
        }

        if (hotspot.x >= first_surface->w ||
            hotspot.y >= first_surface->h) {
            for (auto& frame : sdl_frames) {
                SDL_DestroySurface(frame.surface);
            }

            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor hotspot is outside the image bounds",
                .context = "CursorManager::LoadAnimatedCursor",
            });
        }

        SDL_Cursor* new_cursor = SDL_CreateAnimatedCursor(
            sdl_frames.data(),
            static_cast<int>(sdl_frames.size()),
            static_cast<int>(hotspot.x),
            static_cast<int>(hotspot.y)
        );

        for (auto& frame : sdl_frames) {
            SDL_DestroySurface(frame.surface);
        }

        if (!new_cursor) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = SDL_GetError(),
                .context = "SDL_CreateAnimatedCursor",
            });
        }

        const size_t index = static_cast<size_t>(cursor);

        if (set->cursors[index]) {
            SDL_DestroyCursor(set->cursors[index]);
        }

        set->cursors[index] = new_cursor;

        return {};
    }

    Status CursorManager::AssignSystemCursor(
        CursorSet cursor_set,
        Cursor cursor,
        std::optional<SystemDefaultCursor> system_cursor
    ) {
        if (!IsValidCursor(cursor)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid cursor index",
                .context = "CursorManager::AssignSystemCursor",
            });
        }

        const Cursor system_type = system_cursor.value_or(cursor);

        if (!IsValidCursor(system_type)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Invalid system cursor index",
                .context = "CursorManager::AssignSystemCursor",
            });
        }

        auto* set = mCursorPool.Get(cursor_set);

        if (!set) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor set does not exist!",
                .context = "CursorManager::AssignSystemCursor",
            });
        }

        SDL_Cursor* new_cursor = SDL_CreateSystemCursor(
            static_cast<SDL_SystemCursor>(system_type)
        );

        if (!new_cursor) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = SDL_GetError(),
                .context = "SDL_CreateSystemCursor",
            });
        }

        const size_t index = static_cast<size_t>(cursor);

        if (set->cursors[index]) {
            SDL_DestroyCursor(set->cursors[index]);
        }

        set->cursors[index] = new_cursor;

        return {};
    }
}
