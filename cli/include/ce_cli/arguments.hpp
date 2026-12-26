#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <optional>
#include <stdexcept>
#include <type_traits>

namespace CLI {
    class Arguments {
        public:
            Arguments() = default;

            bool Contains(std::string_view name) const {
                return mValues.contains(std::string(name));
            }

            template<typename T>
            T Get(std::string_view name) const {
                auto it = mValues.find(std::string(name));

                if (it == mValues.end()) {
                    throw std::runtime_error("Missing argument: " + std::string(name));
                }

                try {
                    return Convert<T>(it->second);
                } catch (const std::logic_error&) { // what std::stoi and friends throw
                    throw std::runtime_error(
                        "Invalid value for --" + std::string(name) + ": " + it->second);
                }
            }

            template<typename T>
            T GetOr(std::string_view name, const T& default_value) const {
                if (!Contains(name)) {
                    return default_value;
                }

                return Get<T>(name);
            }

            void Set(std::string name, std::string value) {
                mValues[std::move(name)] = std::move(value);
            }

        private:
            std::unordered_map<std::string, std::string> mValues;

            // Rejects trailing junk, such as "12abc".
            template<typename Parse>
            static auto Whole(const std::string& value, Parse parse) {
                std::size_t end = 0;
                auto result = parse(value, &end);

                if (end != value.size()) {
                    throw std::invalid_argument(value);
                }

                return result;
            }

            template<typename T>
            static T Convert(const std::string& value) {
                if constexpr (std::is_same_v<T, std::string>) {
                    return value;
                } else if constexpr (std::is_same_v<T, int>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) { return std::stoi(v, end); });
                } else if constexpr (std::is_same_v<T, long>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) { return std::stol(v, end); });
                } else if constexpr (std::is_same_v<T, float>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) { return std::stof(v, end); });
                } else if constexpr (std::is_same_v<T, double>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) { return std::stod(v, end); });
                } else if constexpr (std::is_same_v<T, bool>) {
                    return value == "true" || value == "1";
                } else {
                    static_assert(!sizeof(T), "Unsupported argument type");
                }
            }
    };
}