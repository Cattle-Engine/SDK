#include "ce_cli/command.hpp"

#include <stdexcept>
#include <utility>

namespace CLI {
    Command::Command(
        const std::string& name,
        const std::string& description,
        CommandCallback callback
    ) : mName(name), mDescription(description), mCallback(std::move(callback)) {}

    Command& Command::Add(CLI::Option option) {
        if (option.name.empty() || option.name == "help" || option.name == "json"
            || option.name == "output" || option.short_name == 'h') {
            throw std::logic_error("Empty or reserved option: " + option.name);
        }

        for (const auto& other : mOptions) {
            if (other.name == option.name
                || (option.short_name != '\0' && other.short_name == option.short_name)) {
                throw std::logic_error("Duplicate option: " + option.name);
            }
        }

        mOptions.push_back(std::move(option));
        return *this;
    }

    Command& Command::RequiredOption(
        const std::string& name, const std::string& description, char shortName
    ) {
        return Add({name, description, shortName, true, true, {}, {}});
    }

    Command& Command::Option(
        const std::string& name, const std::string& description, char shortName
    ) {
        return Add({name, description, shortName, false, true, {}, {}});
    }

    Command& Command::Flag(
        const std::string& name, const std::string& description, char shortName
    ) {
        return Add({name, description, shortName, false, false, {}, {}});
    }

    Command& Command::Default(std::string value) {
        if (mOptions.empty() || !mOptions.back().takes_value) {
            throw std::logic_error("Default() must follow an option that takes a value");
        }
        mOptions.back().default_value = std::move(value);
        return *this;
    }

    Command& Command::Choices(std::vector<std::string> values) {
        if (mOptions.empty() || !mOptions.back().takes_value) {
            throw std::logic_error("Choices() must follow an option that takes a value");
        }
        mOptions.back().choices = std::move(values);
        return *this;
    }

    Command& Command::Argument(
        const std::string& name,
        const std::string& description
    ) {
        mArguments.push_back({
            .name = name,
            .description = description,
            .required = true
        });

        return *this;
    }

    Command& Command::OptionalArgument(
        const std::string& name,
        const std::string& description
    ) {
        mArguments.push_back({
            .name = name,
            .description = description,
            .required = false
        });

        return *this;
    }

    Command& Command::VariadicArgument(
        const std::string& name,
        const std::string& description
    ) {
        mArguments.push_back({
            .name = name,
            .description = description,
            .required = false,
            .variadic = true
        });

        return *this;
    }

    Command& Command::ImplicitValue(std::string value) {
        if (mOptions.empty() || !mOptions.back().takes_value) {
            throw std::logic_error("ImplicitValue() must follow an option that takes a value");
        }

        mOptions.back().implicit_value = std::move(value);
        return *this;
    }
}
