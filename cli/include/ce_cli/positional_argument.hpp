#pragma once

#include <optional>
#include <string>

namespace CLI {
    struct PositionalArgument {
        std::string name;
        std::string description;

        bool required = true;
        bool variadic = false;

        std::optional<std::string> default_value;
    };
}