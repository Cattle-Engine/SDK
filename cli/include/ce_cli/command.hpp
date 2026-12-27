#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ce_cli/arguments.hpp"
#include "ce_cli/option.hpp"
#include "ce_cli/output.hpp"
#include "ce_cli/positional_argument.hpp"

namespace CLI {
    class Application;

    using CommandCallback = std::function<int(const Arguments&, Output&)>;

    class Command {
        public:
            Command(
                const std::string& name,
                const std::string& description,
                CommandCallback callback
            );

            Command& RequiredOption(
                const std::string& name,
                const std::string& description,
                char shortName = '\0'
            );

            Command& Option(
                const std::string& name,
                const std::string& description,
                char shortName = '\0'
            );

            Command& Flag(
                const std::string& name,
                const std::string& description,
                char shortName = '\0'
            );

            Command& Argument(
                const std::string& name,
                const std::string& description
            );

            Command& OptionalArgument(
                const std::string& name,
                const std::string& description
            );

            Command& VariadicArgument(
                const std::string& name,
                const std::string& description
            );

            Command& ImplicitValue(std::string value);
            Command& Default(std::string value);
            Command& Choices(std::vector<std::string> values);

        private:
            friend class Application;

            Command& Add(CLI::Option option);

            std::string mName;
            std::string mDescription;

            CommandCallback mCallback;
            std::vector<CLI::Option> mOptions;
            std::vector<CLI::PositionalArgument> mArguments;
    };
}