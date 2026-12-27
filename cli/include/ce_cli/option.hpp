#pragma once

#include <string>
#include <optional>
#include <vector>

namespace CLI {
    struct Option {
        std::string name;
        std::string description;
        char short_name = '\0';

        bool required = false;
        bool takes_value = true;

        std::optional<std::string> default_value;
        std::vector<std::string> choices;
        std::optional<std::string> implicit_value;
    };
}