#pragma once

#include <optional>
#include <string>
#include <utility>

template<typename T>
using Result = std::pair<std::optional<T>, std::string>;