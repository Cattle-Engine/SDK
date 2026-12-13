#pragma once

#include <atomic>
#include <cstddef>
#include <exception>
#include <functional>
#include <future>
#include <thread>
#include <utility>

#include "ce_common/result.hpp"

namespace CE::Common {
    class Progress {
    public:
        void Reset(size_t new_total = 0) {
            mCompleted.store(0, std::memory_order_relaxed);
            mTotal.store(new_total, std::memory_order_relaxed);
        }

        void Set(size_t current, size_t maximum) {
            mCompleted.store(current, std::memory_order_relaxed);
            mTotal.store(maximum, std::memory_order_relaxed);
        }

        void Advance(size_t amount = 1) {
            mCompleted.fetch_add(amount, std::memory_order_relaxed);
        }

        [[nodiscard]] size_t GetCompleted() const {
            return mCompleted.load(std::memory_order_relaxed);
        }

        [[nodiscard]] size_t GetTotal() const {
            return mTotal.load(std::memory_order_relaxed);
        }

        [[nodiscard]] float GetPercentage() const {
            const size_t maximum = GetTotal();

            if (maximum == 0) {
                return 0.0f;
            }

            return static_cast<float>(GetCompleted()) /
                   static_cast<float>(maximum);
        }

    private:
        std::atomic_size_t mCompleted = 0;
        std::atomic_size_t mTotal = 0;
    };

    template<typename T>
    class AsyncResult {
    public:
        using Function = std::function<Result<T>(Progress&)>;

        explicit AsyncResult(Function function)
            : mFuture(mPromise.get_future()),
              mThread([this, function = std::move(function)]() mutable {
                  try {
                      mPromise.set_value(function(mProgress));
                  } catch (...) {
                      mPromise.set_exception(std::current_exception());
                  }

                  mFinished.store(true, std::memory_order_release);
              }) {}

        ~AsyncResult() {
            if (mThread.joinable()) {
                mThread.join();
            }
        }

        AsyncResult(const AsyncResult&) = delete;
        AsyncResult& operator=(const AsyncResult&) = delete;

        AsyncResult(AsyncResult&&) = delete;
        AsyncResult& operator=(AsyncResult&&) = delete;

        [[nodiscard]] bool IsFinished() const {
            return mFinished.load(std::memory_order_acquire);
        }

        [[nodiscard]] Progress& GetProgress() {
            return mProgress;
        }

        [[nodiscard]] const Progress& GetProgress() const {
            return mProgress;
        }

        Result<T> Get() {
            return mFuture.get();
        }

    private:
        Progress mProgress;
        std::promise<Result<T>> mPromise;
        std::future<Result<T>> mFuture;
        std::atomic_bool mFinished = false;
        std::thread mThread;
    };
}
