#include <format>

#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>

#include "ce_runtime/input/cursor.hpp"
#include "ce_runtime/common/tracelog.hpp"
#include "ce_common/result.hpp"

namespace CE::Input::Cursor {
    namespace {
        Result<SDL_Surface*> LoadSurfaceFromVFS(Common::FS::VFS::VFS& vfs, std::string path) {
            auto file = vfs.OpenFile(path);
            
            if (!file) {
                return Error {
                    .message = "Failed to load file '" + path + "'",
                    .context = "VFS::OpenFile",
                };
            }
            
            const uint64_t size = file->Size();
            
            std::vector<uint8_t> buffer(static_cast<size_t>(size));
            
            if (!file->Read(buffer.data(), buffer.size())) {
                return Error {
                    .message = "Failed to read file '" + path + "'",
                    .context = "IFile::Read",
                };
            }
            
            SDL_IOStream* stream = SDL_IOFromConstMem(buffer.data(), buffer.size());
            
            if (!stream) {
                return Error {
                    .message = SDL_GetError(),
                    .context = "SDL_IOFromConstMem",
                };
            }
            
            SDL_Surface* surface = IMG_Load_IO(stream, true);
            
            if (!surface) {
                return Error {
                    .message = SDL_GetError(),
                    .context = "IMG_Load_IO",
                };
            }
            
            return surface;
        }
    }
    
    CursorManager::CursorManager(Common::FS::VFS::VFS& vfs) : mVFS(vfs) {}
    
    Status CursorManager::SetCursor(Cursor cursor) {
        auto* cursor_ptr = mCursorPool.Get(mCurrentSet);
        if (!cursor_ptr) {
            CE_LOG_ERROR_RETURN(Error{
                .message = "Failed to retrieve current cursor set",
                .context = "CursorManager::SetCursor",
            });
        }
        
        if (!SDL_SetCursor(cursor_ptr->cursors[static_cast<size_t>(cursor)])) {
            CE_LOG_ERROR_RETURN(Error{
                .message = std::format("Failed to set cursor: {}", SDL_GetError()),
                                .context = "SDL_SetCursor",
            });
        }
        
        return {};
    }
    
    Status CursorManager::SetCurrentCursorSet(CursorSet cursor_set) {
        if (!mCursorPool.Contains(cursor_set)) {
            CE_LOG_ERROR_RETURN(Error{
                .message = "Cursor set is not valid!",
                .context = "CursorManager::SetCurrentCursorSet",
            });
        }
        
        mCurrentSet = cursor_set;
        return {};
    }
    
    Result<CursorSet> CursorManager::CreateCursorSet() {
        CursorData data;
        
        for (size_t i = 0; i < static_cast<size_t>(SDL_SYSTEM_CURSOR_COUNT); i++) {
            data.cursors[i] = SDL_CreateSystemCursor(static_cast<SDL_SystemCursor>(i));
            if (data.cursors[i] == nullptr) {
                Error error {
                    .message = std::format("Failed to create cursor {}, reason: {}", i, SDL_GetError()),
                    .context = "SDL_CreateSystemCursor",
                };
                
                CE_LOG(LogLevel::Error, "[CursorManager] {}", error.message);
                return error;
            }
        }
        
        return mCursorPool.Emplace(data);
    }
    
    void CursorManager::UnloadCursorSet(CursorSet set) {
        if (!mCursorPool.Contains(set)) {
            CE_CF_LOG(LogLevel::Error, "Cursor set not found");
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
        if (!mCursorPool.Contains(cursor_set)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor set does not exist!",
                .context = "CursorManager::LoadCursor"
            });
        }
        
        if (!mVFS.FileExists(path)) {
            CE_CF_LOG_ERROR_RETURN(Error{
                .message = "Cursor image '" + path  + "' does not exist",
                .context = "CursorManager::LoadCursor",
            });
        }
        
        auto surface = LoadSurfaceFromVFS(mVFS, path);
        if (!surface) {
            CE_LOG_ERROR_RETURN(surface.GetError());
        }
        
        
        
        return {};
    }
}