#pragma once

#include <cassert>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#define CE_DECLARE_SLTPL_HANDLE(Name) \
    struct Name##Tag {}; \
    using Name = ::CE::Utils::SlotHandle<Name##Tag>

namespace CE::Utils {
    template<typename Tag = void>
    struct SlotHandle {
        static constexpr uint32_t kInvalidIndex = std::numeric_limits<uint32_t>::max();

        uint32_t index = kInvalidIndex;
        uint32_t generation = 0;

        // The AngelScript generic-call wrapper represents const member
        // functions without noexcept in its function-pointer specializations.
        [[nodiscard]] constexpr bool IsValid() const {
            return index != kInvalidIndex;
        }

        [[nodiscard]] static constexpr SlotHandle Invalid() noexcept {
            return {};
        }

        constexpr explicit operator bool() const noexcept {
            return IsValid();
        }

        constexpr bool operator==(const SlotHandle&) const noexcept = default;
        constexpr auto operator<=>(const SlotHandle&) const noexcept = default;
    };

    /// Generational slot pool.
    ///
    /// Handles stay safe to hold after the object they refer to is erased:
    /// lookups through a stale handle return nullptr instead of aliasing a
    /// newer object that reused the slot.
    ///
    /// Notes:
    ///  - Pointers/references from Get() and ForEach() are invalidated by any
    ///    Emplace() that grows storage (vector reallocation). T must be
    ///    move-constructible. Use Reserve() if you need stability.
    ///  - Slots whose generation counter would wrap are retired permanently,
    ///    so a stale handle can never become valid again.
    template<typename T, typename Tag = void>
    class SlotPool {
        public:
            using Handle = SlotHandle<Tag>;
            using ValueType = T;

            static constexpr uint32_t kInvalidIndex = Handle::kInvalidIndex;

        private:
            static constexpr uint32_t kMaxGeneration =
                std::numeric_limits<uint32_t>::max();

            struct Slot {
                std::optional<T> value;
                uint32_t generation = 0;
                uint32_t next_free = kInvalidIndex;
            };

            std::vector<Slot> mSlots;
            uint32_t mFreeHead = kInvalidIndex;
            size_t mSize = 0;

            // Bumps the generation and returns the slot to the free list,
            // unless the generation counter is exhausted (then it is retired).
            void ReleaseSlot(uint32_t index) noexcept {
                Slot& slot = mSlots[index];

                if (slot.generation == kMaxGeneration - 1) {
                    slot.generation = kMaxGeneration; // retired, never reused
                    slot.next_free = kInvalidIndex;
                    return;
                }

                ++slot.generation;
                slot.next_free = mFreeHead;
                mFreeHead = index;
            }

        public:
            SlotPool() = default;
            ~SlotPool() = default;

            SlotPool(const SlotPool&) = delete;
            SlotPool& operator=(const SlotPool&) = delete;

            // Explicit moves: a defaulted move would leave the source with an
            // empty vector but a stale free-list head and size.
            SlotPool(SlotPool&& other) noexcept
                : mSlots(std::move(other.mSlots)),
                mFreeHead(std::exchange(other.mFreeHead, kInvalidIndex)),
                mSize(std::exchange(other.mSize, 0)) {
                other.mSlots.clear();
            }

            SlotPool& operator=(SlotPool&& other) noexcept {
                if (this != &other) {
                    mSlots = std::move(other.mSlots);
                    mFreeHead = std::exchange(other.mFreeHead, kInvalidIndex);
                    mSize = std::exchange(other.mSize, 0);
                    other.mSlots.clear();
                }
                return *this;
            }

            template<typename... Args>
            [[nodiscard]] Handle Emplace(Args&&... args) {
                if (mFreeHead != kInvalidIndex) {
                    const uint32_t index = mFreeHead;
                    Slot& slot = mSlots[index];

                    // Construct before unlinking: if the constructor throws,
                    // the free list is untouched.
                    slot.value.emplace(std::forward<Args>(args)...);

                    mFreeHead = slot.next_free;
                    slot.next_free = kInvalidIndex;
                    ++mSize;

                    return {index, slot.generation};
                }

                // Index kInvalidIndex is reserved, so the max slot count is
                // kInvalidIndex.
                if (mSlots.size() >= kInvalidIndex) {
                    throw std::length_error("SlotPool storage exhausted");
                }

                const uint32_t index = static_cast<uint32_t>(mSlots.size());

                // Build the slot fully before inserting so a throwing
                // constructor needs no rollback.
                Slot slot;
                slot.value.emplace(std::forward<Args>(args)...);
                mSlots.push_back(std::move(slot));

                ++mSize;
                return {index, mSlots[index].generation};
            }

            bool Erase(Handle handle) {
                if (!Contains(handle)) {
                    return false;
                }

                mSlots[handle.index].value.reset();
                ReleaseSlot(handle.index);
                --mSize;
                return true;
            }

            /// Removes the object and returns it, or std::nullopt if stale.
            [[nodiscard]] std::optional<T> Take(Handle handle) {
                if (!Contains(handle)) {
                    return std::nullopt;
                }

                std::optional<T> result = std::move(mSlots[handle.index].value);
                mSlots[handle.index].value.reset();
                ReleaseSlot(handle.index);
                --mSize;
                return result;
            }

            [[nodiscard]] T* Get(Handle handle) noexcept {
                return Contains(handle)
                    ? std::addressof(*mSlots[handle.index].value)
                    : nullptr;
            }

            [[nodiscard]] const T* Get(Handle handle) const noexcept {
                return Contains(handle)
                    ? std::addressof(*mSlots[handle.index].value)
                    : nullptr;
            }

            [[nodiscard]] bool Contains(Handle handle) const noexcept {
                if (!handle.IsValid() || handle.index >= mSlots.size()) {
                    return false;
                }

                const Slot& slot = mSlots[handle.index];
                return slot.value.has_value() &&
                    slot.generation == handle.generation;
            }

            [[nodiscard]] Handle GetHandleAt(uint32_t index) const noexcept {
                if (index >= mSlots.size() || !mSlots[index].value.has_value()) {
                    return {};
                }
                return {index, mSlots[index].generation};
            }

            /// fn(Handle, T&). Erasing the current element from inside fn is
            /// fine; emplacing is not (it may reallocate and dangle the reference).
            template<typename Fn>
            void ForEach(Fn&& fn) {
                const size_t count = mSlots.size();
                for (uint32_t index = 0; index < count; ++index) {
                    Slot& slot = mSlots[index];
                    if (!slot.value.has_value()) {
                        continue;
                    }
                    fn(Handle{index, slot.generation}, *slot.value);
                }
            }

            template<typename Fn>
            void ForEach(Fn&& fn) const {
                const size_t count = mSlots.size();
                for (uint32_t index = 0; index < count; ++index) {
                    const Slot& slot = mSlots[index];
                    if (!slot.value.has_value()) {
                        continue;
                    }
                    fn(Handle{index, slot.generation}, *slot.value);
                }
            }

            [[nodiscard]] size_t Size() const noexcept { return mSize; }
            [[nodiscard]] size_t Capacity() const noexcept { return mSlots.capacity(); }
            [[nodiscard]] size_t SlotCount() const noexcept { return mSlots.size(); }
            [[nodiscard]] bool Empty() const noexcept { return mSize == 0; }

            void Reserve(size_t count) {
                if (count > kInvalidIndex) {
                    throw std::length_error("SlotPool capacity exceeded");
                }
                mSlots.reserve(count);
            }

            /// Destroys all objects and invalidates every outstanding handle.
            /// Slot indices are reused lowest-first afterward.
            void Clear() noexcept {
                mFreeHead = kInvalidIndex;
                mSize = 0;

                for (size_t i = mSlots.size(); i > 0; --i) {
                    const auto index = static_cast<uint32_t>(i - 1);
                    Slot& slot = mSlots[index];

                    if (slot.value.has_value()) {
                        slot.value.reset();
                        ReleaseSlot(index);
                    } else if (slot.generation != kMaxGeneration) {
                        // Already free: just relink into the rebuilt list.
                        slot.next_free = mFreeHead;
                        mFreeHead = index;
                    }
                }
            }
    };

} // namespace CE::Core

template<typename Tag>
struct std::hash<CE::Utils::SlotHandle<Tag>> {
    size_t operator()(const CE::Utils::SlotHandle<Tag>& h) const noexcept {
        return std::hash<uint64_t>{}(
            (static_cast<uint64_t>(h.generation) << 32) | h.index);
    }
};
