#pragma once

#include <concepts>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace CLI {
    enum class Format { Text, Json };

    class Value {
        public:
            Value() = default;
            Value(bool v) : mData(v) {}
            Value(std::integral auto v) : mData(static_cast<std::int64_t>(v)) {}
            Value(std::floating_point auto v) : mData(static_cast<double>(v)) {}
            Value(const char* v) : mData(std::string(v)) {}
            Value(std::string v) : mData(std::move(v)) {}
            Value(std::string_view v) : mData(std::string(v)) {}

            std::string Text() const;
            std::string Json() const;

        private:
            std::variant<std::monostate, bool, std::int64_t, double, std::string> mData;
    };

    using Fields = std::vector<std::pair<std::string, Value>>;

    // Results are collected and written to stdout once, by Flush().
    // Log messages go straight to stderr, so stdout stays machine readable.
    class Output {
        public:
            explicit Output(std::ostream& out = std::cout, std::ostream& err = std::cerr)
                : mOut(out), mErr(err) {}

            void SetFormat(Format format) { mFormat = format; }
            Format GetFormat() const { return mFormat; }

            void Set(std::string key, Value value);   // a single result field
            void Row(Fields fields);                  // one entry of a list result
            void Log(std::string_view message);       // progress, warnings
            void Error(std::string message);

            void Flush(bool ok);                      // Application calls this
            void Reset();

        private:
            std::ostream& mOut;
            std::ostream& mErr;
            Format mFormat = Format::Text;

            Fields mData;
            std::vector<Fields> mRows;
            std::string mError;
    };
}
