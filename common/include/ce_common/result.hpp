#pragma once

#include <variant>
#include <vector>
#include <utility>
#include <stdexcept>
#include <type_traits>
#include <functional>
#include <initializer_list>

#include "ce_common/error.hpp"
#include "ce_common/tracelog.hpp"

#define CE_LOG_ERROR_RETURN(...) \
do { \
    auto error = (__VA_ARGS__); \
    CE_LOG(LogLevel::Error, "[{}] {}", error.context, error.message); \
    return error; \
} while (false)

#define CE_CF_LOG_ERROR_RETURN(...) \
do { \
    auto error = (__VA_ARGS__); \
    CE_CF_LOG(LogLevel::Error, "{}", error.message); \
    return error; \
} while (false)


namespace CE {
    using Errors = std::vector<Error>;

    // Result<T>: value types
    template<typename T>
    class [[nodiscard("Result must not be discarded!")]] Result {
        static_assert(!std::is_reference_v<T>,
            "Reference results are handled by the Result<T&> specialization");

        public:
            Result(const T& value)
                : mData(value) {}

            Result(T&& value)
                : mData(std::move(value)) {}

            Result(const Error& error)
                : mData(Errors{error}) {}

            Result(Error&& error)
                : mData(Errors{std::move(error)}) {}

            Result(const Errors& errors)
                : mData(errors) {
                ValidateErrors();
            }

            Result(Errors&& errors)
                : mData(std::move(errors)) {
                ValidateErrors();
            }

            Result(std::initializer_list<Error> errors)
                : mData(Errors(errors)) {
                ValidateErrors();
            }

            bool HasValue() const noexcept {
                return std::holds_alternative<T>(mData);
            }

            bool HasError() const noexcept {
                return !HasValue();
            }

            explicit operator bool() const noexcept {
                return HasValue();
            }

            T& Value() & {
                return std::get<T>(mData);
            }

            const T& Value() const & {
                return std::get<T>(mData);
            }

            T&& Value() && {
                return std::get<T>(std::move(mData));
            }

            Error& GetError() & {
                return GetErrors().front();
            }

            const Error& GetError() const & {
                return GetErrors().front();
            }

            Error&& GetError() && {
                return std::move(GetErrors().front());
            }

            Errors& GetErrors() & {
                return std::get<Errors>(mData);
            }

            const Errors& GetErrors() const & {
                return std::get<Errors>(mData);
            }

            Errors&& GetErrors() && {
                return std::get<Errors>(std::move(mData));
            }

            T ValueOr(T fallback) const & {
                return HasValue() ? Value() : std::move(fallback);
            }

            T& operator*() & {
                return Value();
            }

            const T& operator*() const & {
                return Value();
            }

            T&& operator*() && {
                return std::move(*this).Value();
            }

            T* operator->() {
                return &Value();
            }

            const T* operator->() const {
                return &Value();
            }

        private:
            void ValidateErrors() const {
                if (std::get<Errors>(mData).empty()) {
                    throw std::invalid_argument(
                        "Result cannot contain an empty error list");
                }
            }

            std::variant<T, Errors> mData;
    };

    // Result<T&>: reference results
    template<typename T>
    class [[nodiscard("Result must not be discarded!")]] Result<T&> {
        public:
            Result(T& value)
                : mData(std::ref(value)) {}

            Result(const Error& error)
                : mData(Errors{error}) {}

            Result(Error&& error)
                : mData(Errors{std::move(error)}) {}

            Result(const Errors& errors)
                : mData(errors) {
                ValidateErrors();
            }

            Result(Errors&& errors)
                : mData(std::move(errors)) {
                ValidateErrors();
            }

            Result(std::initializer_list<Error> errors)
                : mData(Errors(errors)) {
                ValidateErrors();
            }

            bool HasValue() const noexcept {
                return std::holds_alternative<std::reference_wrapper<T>>(mData);
            }

            bool HasError() const noexcept {
                return !HasValue();
            }

            explicit operator bool() const noexcept {
                return HasValue();
            }

            // A Result<T&> is a handle to an existing object, so constness of the
            // Result itself does not propagate to the referenced object.
            T& Value() const {
                return std::get<std::reference_wrapper<T>>(mData).get();
            }

            T& operator*() const {
                return Value();
            }

            T* operator->() const {
                return &Value();
            }

            Error& GetError() & {
                return GetErrors().front();
            }

            const Error& GetError() const & {
                return GetErrors().front();
            }

            Error&& GetError() && {
                return std::move(GetErrors().front());
            }

            Errors& GetErrors() & {
                return std::get<Errors>(mData);
            }

            const Errors& GetErrors() const & {
                return std::get<Errors>(mData);
            }

            Errors&& GetErrors() && {
                return std::get<Errors>(std::move(mData));
            }

        private:
            void ValidateErrors() const {
                if (std::get<Errors>(mData).empty()) {
                    throw std::invalid_argument(
                        "Result cannot contain an empty error list");
                }
            }

            std::variant<std::reference_wrapper<T>, Errors> mData;
    };

    // Result<void>
    template<>
    class [[nodiscard("Result must not be discarded!")]] Result<void> {
        public:
            Result() noexcept
                : mData(std::monostate{}) {}

            Result(const Error& error)
                : mData(Errors{error}) {}

            Result(Error&& error)
                : mData(Errors{std::move(error)}) {}

            Result(const Errors& errors)
                : mData(errors) {
                ValidateErrors();
            }

            Result(Errors&& errors)
                : mData(std::move(errors)) {
                ValidateErrors();
            }

            Result(std::initializer_list<Error> errors)
                : mData(Errors(errors)) {
                ValidateErrors();
            }

            bool HasValue() const noexcept {
                return std::holds_alternative<std::monostate>(mData);
            }

            bool HasError() const noexcept {
                return !HasValue();
            }

            explicit operator bool() const noexcept {
                return HasValue();
            }

            void Value() const {
                if (!HasValue()) {
                    throw std::runtime_error("Result contains an error");
                }
            }

            Error& GetError() & {
                return GetErrors().front();
            }

            const Error& GetError() const & {
                return GetErrors().front();
            }

            Error&& GetError() && {
                return std::move(GetErrors().front());
            }

            Errors& GetErrors() & {
                return std::get<Errors>(mData);
            }

            const Errors& GetErrors() const & {
                return std::get<Errors>(mData);
            }

            Errors&& GetErrors() && {
                return std::get<Errors>(std::move(mData));
            }

        private:
            void ValidateErrors() const {
                if (std::get<Errors>(mData).empty()) {
                    throw std::invalid_argument(
                        "Result cannot contain an empty error list");
                }
            }

            std::variant<std::monostate, Errors> mData;
    };

    using Status = Result<void>;
}
