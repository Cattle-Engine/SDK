#include "ce_cli/output.hpp"

#include <cmath>
#include <cstdio>
#include <sstream>

namespace CLI {
    namespace {
        std::string Quote(std::string_view text) {
            std::string result = "\"";

            for (unsigned char c : text) {
                if (c == '"' || c == '\\') {
                    result += '\\';
                    result += static_cast<char>(c);
                } else if (c == '\n') {
                    result += "\\n";
                } else if (c == '\t') {
                    result += "\\t";
                } else if (c < 0x20) {
                    char buffer[8];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned>(c));
                    result += buffer;
                } else {
                    result += static_cast<char>(c);
                }
            }

            return result + '"';
        }

        std::string Object(const Fields& fields) {
            std::string result = "{";

            for (const auto& [key, value] : fields) {
                if (result.size() > 1) result += ',';
                result += Quote(key) + ':' + value.Json();
            }

            return result + '}';
        }
    }

    std::string Value::Text() const {
        if (auto s = std::get_if<std::string>(&mData)) return *s;
        if (auto b = std::get_if<bool>(&mData)) return *b ? "true" : "false";
        if (auto i = std::get_if<std::int64_t>(&mData)) return std::to_string(*i);
        if (auto d = std::get_if<double>(&mData)) {
            std::ostringstream stream;
            stream.precision(15);
            stream << *d;
            return stream.str();
        }
        return "null";
    }

    std::string Value::Json() const {
        if (auto s = std::get_if<std::string>(&mData)) return Quote(*s);
        if (auto d = std::get_if<double>(&mData); d && !std::isfinite(*d)) return "null";
        return Text();
    }

    void Output::Set(std::string key, Value value) {
        for (auto& field : mData) {
            if (field.first == key) {
                field.second = std::move(value);
                return;
            }
        }
        mData.emplace_back(std::move(key), std::move(value));
    }

    void Output::Row(Fields fields) { mRows.push_back(std::move(fields)); }

    void Output::Log(std::string_view message) { mErr << message << '\n'; }

    void Output::Error(std::string message) { mError = std::move(message); }

    void Output::Flush(bool ok) {
        if (mFormat == Format::Json) {
            mOut << "{\"ok\":" << (ok ? "true" : "false")
                 << ",\"data\":" << Object(mData) << ",\"items\":[";
            for (std::size_t i = 0; i < mRows.size(); ++i) {
                mOut << (i ? "," : "") << Object(mRows[i]);
            }
            mOut << ']';
            if (!mError.empty()) mOut << ",\"error\":" << Quote(mError);
            mOut << "}\n";
        } else {
            for (const auto& [key, value] : mData) {
                if (key != "help") mOut << key << ": ";
                mOut << value.Text() << '\n';
            }
            for (const auto& row : mRows) {
                for (std::size_t i = 0; i < row.size(); ++i) {
                    mOut << (i ? "\t" : "") << row[i].second.Text();
                }
                mOut << '\n';
            }
            if (!mError.empty()) mErr << "error: " << mError << '\n';
        }

        mOut.flush();
        Reset();
    }

    void Output::Reset() {
        mData.clear();
        mRows.clear();
        mError.clear();
    }
}
