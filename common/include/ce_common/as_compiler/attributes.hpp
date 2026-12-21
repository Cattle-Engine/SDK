#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace CE::Scripting::Impl {
    // The order MUST match AttributeValue's alternatives. Both are stored in bytecode.
    enum class AttributeValueType : uint8_t { Int = 0, Float = 1, Bool = 2, String = 3 };
    using AttributeValue = std::variant<int64_t, double, bool, std::string>;

    enum class AttributeTarget : uint8_t { Function = 0, Global = 1, Type = 2, Namespace = 3, Member = 4 };

    enum class AttributeRetention {
        CompileTime, // checked and handled by the compiler, then dropped
        Runtime,     // also written into the bytecode
    };

    // One use of an attribute on one declaration.
    struct AttributeRecord {
        std::string Name;          // attribute name, e.g. "Reflect"
        AttributeTarget Target = AttributeTarget::Function;
        std::string QualifiedName; // declaration, or the owning class for members
        std::string InternalName;  // mangled name of the above (empty for namespaces)
        std::string Member;        // only set when Target == Member
        std::vector<AttributeValue> Arguments; // typed, with defaults filled in

        template <typename T>
        const T& Arg(size_t index) const {
            return std::get<T>(Arguments.at(index));
        }
    };

    // Records grouped by attribute name, in declaration order within a name.
    class AttributeIndex {
    public:
        void Assign(std::vector<AttributeRecord> records) {
            std::stable_sort(records.begin(), records.end(),
                             [](const AttributeRecord& a, const AttributeRecord& b) { return a.Name < b.Name; });
            mRecords = std::move(records);
        }

        // Empty span when nothing uses the attribute. Valid until the next Assign/Clear.
        std::span<const AttributeRecord> operator[](std::string_view name) const {
            const auto first = std::lower_bound(mRecords.begin(), mRecords.end(), name,
                [](const AttributeRecord& r, std::string_view n) { return r.Name < n; });
            const auto last = std::upper_bound(first, mRecords.end(), name,
                [](std::string_view n, const AttributeRecord& r) { return n < r.Name; });
            return {first, last};
        }

        const std::vector<AttributeRecord>& All() const { return mRecords; }
        void Clear() { mRecords.clear(); }

    private:
        std::vector<AttributeRecord> mRecords;
    };
} // namespace CE::Scripting::Impl
