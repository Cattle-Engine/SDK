#include <SDL3/SDL.h>
#include <SDL3/SDL_mouse.h>
#include <glm/glm.hpp>

#include <array>
#include <string>
#include <optional>
#include <span>
#include <utility>
#include <vector>
#include <cstdint>

#include "ce_common/utils/slot_pool.hpp"
#include "ce_common/result.hpp"

#include "ce_runtime/common/fs/vfs.hpp"

namespace CE::Input::Cursor {
    CE_DECLARE_SLTPL_HANDLE(CursorSet);

    enum class Cursor {
        Default,     /* Default cursor. Usually an arrow. */
        Text,        /* Text selection. Usually an I-beam. */
        Wait,        /* Wait. Usually an hourglass or watch or spinning ball. */
        Crosshair,   /* Crosshair. */
        Progress,    /* Program is busy but still interactive. Usually it's WAIT with an arrow. */
        NwseResize,  /* Double arrow pointing northwest and southeast. */
        NeswResize,  /* Double arrow pointing northeast and southwest. */
        EwResize,    /* Double arrow pointing west and east. */
        NsResize,    /* Double arrow pointing north and south. */
        Move,        /* Four pointed arrow pointing north, south, east, and west. */
        NotAllowed,  /* Not permitted. Usually a slashed circle or crossbones. */
        Pointer,     /* Pointer that indicates a link. Usually a pointing hand. */
        NWResize,    /* Window resize top-left. This may be a single arrow or a double arrow like NWSE_RESIZE. */
        NResize,     /* Window resize top. May be NS_RESIZE. */
        NEResize,    /* Window resize top-right. May be NESW_RESIZE. */
        EResize,     /* Window resize right. May be EW_RESIZE. */
        SEResize,    /* Window resize bottom-right. May be NWSE_RESIZE. */
        SResize,     /* Window resize bottom. May be NS_RESIZE. */
        SWResize,    /* Window resize bottom-left. May be NESW_RESIZE. */
        WResize,     /* Window resize left. May be EW_RESIZE. */
        Count,
    };

    static_assert(
        static_cast<size_t>(Cursor::Count) == SDL_SYSTEM_CURSOR_COUNT,
        "Cursor enum must match SDL_SystemCursor."
    );
    
    using SystemDefaultCursor = Cursor;

    struct CursorFrame {
        std::string texture_path;
        uint32_t duration = 0;
    };

    class CursorManager {
        public:
            CursorManager(Common::FS::VFS::VFS& vfs);

            // Sets the cursor to whatever is in the current CursorSet 
            Status SetCursor(Cursor cursor);
            // Sets the current cursor set
            Status SetCurrentCursorSet(CursorSet cursor_set);
            
            // Creates a new cursor set with the cursors defaulted to the system cursors.
            Result<CursorSet> CreateCursorSet();
            // Unloads an entire cursor set
            void UnloadCursorSet(CursorSet set);

            /**
                @brief Loads an image from the vfs and sets it as the cursor

                @param cursor_set The cursor set to apply to
                @param cursor The specific cursor to set
                @param path The path for the image to use
                @param hotspot The exact pixel within the cursor image SDL considers the actual position (defaults to 0/0)
             */
            Status LoadCursor(
                CursorSet cursor_set, 
                Cursor cursor, 
                const std::string& path,
                glm::vec2 hotspot = glm::vec2{0,0}
            );
            
            /**
             * @brief Loads a set of images from the VFS for an animated cursor
             * 
             * @param cursor_set The cursor set to apply to
             * @param cursor The specific cursor to set
             * @param frames Frames to load
             * @param hotspot The exact pixel within the cursor iamage SDL considers the actual position (defaults to 0/0)
             */
            Status LoadAnimatedCursor(
                CursorSet cursor_set,
                Cursor cursor,
                std::span<const CursorFrame> frames,
                glm::vec2 hotspot = glm::vec2{0, 0}
            );

            /**
                @brief Assigns a system cursor to the specified cursor slot.

                @param cursor_set The cursor set to modify.
                @param cursor The cursor slot to assign the system cursor to.
                @param system_cursor The system cursor to use. Defaults to the system equivalent of the specified cursor.
            */
            Status AssignSystemCursor(
                CursorSet cursor_set,
                Cursor cursor,
                std::optional<SystemDefaultCursor> system_cursor = std::nullopt
            );
        private:
            struct CursorData {
                std::array<SDL_Cursor*, SDL_SYSTEM_CURSOR_COUNT> cursors{};

                CursorData() = default;

                CursorData(const CursorData&) = delete;
                CursorData& operator=(const CursorData&) = delete;

                CursorData(CursorData&& other) noexcept
                    : cursors(std::exchange(other.cursors, {})) {}

                CursorData& operator=(CursorData&& other) noexcept {
                    if (this != &other) {
                        for (SDL_Cursor* cursor : cursors) {
                            if (cursor) {
                                SDL_DestroyCursor(cursor);
                            }
                        }

                        cursors = std::exchange(other.cursors, {});
                    }

                    return *this;
                }

                ~CursorData() {
                    for (SDL_Cursor* cursor : cursors) {
                        if (cursor) {
                            SDL_DestroyCursor(cursor);
                        }
                    }
                }
            };

            Utils::SlotPool<CursorData, CursorSetTag> mCursorPool;
            Common::FS::VFS::VFS& mVFS;
            CursorSet mCurrentSet;     
    }; 
}