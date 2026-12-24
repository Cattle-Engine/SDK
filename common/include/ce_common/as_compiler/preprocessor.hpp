#pragma once

#include <string>
#include <vector>

namespace CE::Scripting::Impl {
    class Preprocessor {
    public:
        struct Define {
            std::string name;
            std::string data;
            std::vector<std::string> params{}; // variadic: last one is "__VA_ARGS__"
            bool function_like = false;
            bool variadic = false;
        };

        bool AddDefine(Define define_to_add);
        bool RemoveDefine(const std::string& name);

        // #define / #undef inside `in` only affect this call.
        bool Process(const std::string& in, std::string& out);

    private:
        std::vector<Define> mDefines;
    };
}