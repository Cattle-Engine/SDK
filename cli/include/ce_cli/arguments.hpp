#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace CLI {
    class Arguments {
        public:
            Arguments() = default;

            bool Contains(std::string_view name) const {
                return mValues.contains(std::string(name))
                    || mArrayValues.contains(std::string(name));
            }

            template<typename T>
            T Get(std::string_view name) const {
                auto it = mValues.find(std::string(name));

                if (it == mValues.end()) {
                    throw std::runtime_error("Missing argument: " + std::string(name));
                }

                try {
                    return Convert<T>(it->second);
                } catch (const std::logic_error&) {
                    throw std::runtime_error(
                        "Invalid value for --" + std::string(name) + ": " + it->second
                    );
                } catch (const std::invalid_argument&) {
                    throw std::runtime_error(
                        "Invalid value for --" + std::string(name) + ": " + it->second
                    );
                } catch (const std::out_of_range&) {
                    throw std::runtime_error(
                        "Value out of range for --" + std::string(name) + ": " + it->second
                    );
                }
            }

            template<typename T>
            T GetOr(std::string_view name, const T& default_value) const {
                if (!Contains(name)) {
                    return default_value;
                }

                return Get<T>(name);
            }

            template<typename T>
            std::vector<T> GetAll(std::string_view name) const {
                auto it = mArrayValues.find(std::string(name));

                if (it == mArrayValues.end()) {
                    throw std::runtime_error("Missing argument: " + std::string(name));
                }

                std::vector<T> result;
                result.reserve(it->second.size());

                for (const auto& value : it->second) {
                    try {
                        result.push_back(Convert<T>(value));
                    } catch (const std::exception&) {
                        throw std::runtime_error(
                            "Invalid value for " + std::string(name) + ": " + value
                        );
                    }
                }

                return result;
            }

            void Set(std::string name, std::string value) {
                mValues[std::move(name)] = std::move(value);
            }

            void Set(std::string name, std::vector<std::string> values) {
                mArrayValues[std::move(name)] = std::move(values);
            }

            bool HasFlag(std::string_view name) const {
                auto it = mValues.find(std::string(name));
                return it != mValues.end()
                    && (it->second.empty() || it->second == "true" || it->second == "1");
            }
        private:
            std::unordered_map<std::string, std::string> mValues;
            std::unordered_map<std::string, std::vector<std::string>> mArrayValues;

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
                    return Whole(value, [](const std::string& v, std::size_t* end) {
                        return std::stoi(v, end);
                    });
                } else if constexpr (std::is_same_v<T, long>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) {
                        return std::stol(v, end);
                    });
                } else if constexpr (std::is_same_v<T, float>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) {
                        return std::stof(v, end);
                    });
                } else if constexpr (std::is_same_v<T, double>) {
                    return Whole(value, [](const std::string& v, std::size_t* end) {
                        return std::stod(v, end);
                    });
                } else if constexpr (std::is_same_v<T, bool>) {
                    if (value == "true" || value == "1") return true;
                    if (value == "false" || value == "0") return false;
                    throw std::invalid_argument(value);
                } else {
                    static_assert(!sizeof(T), "Unsupported argument type");
                }
            }
    };
}