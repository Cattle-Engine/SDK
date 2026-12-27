#include "ce_cli/application.hpp"

#include <algorithm>
#include <exception>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace CLI {
    namespace {
        struct UsageError : std::runtime_error {
            using std::runtime_error::runtime_error;
        };

        Format ParseFormat(const std::string& value) {
            if (value == "text") return Format::Text;
            if (value == "json") return Format::Json;
            throw UsageError("Unknown output format: " + value + " (use text or json)");
        }
    }

    Application::Application(const std::string& name, const std::string& description)
        : mName(name), mDescription(description) {}

    CLI::Command& Application::Command(
        const std::string& name,
        const std::string& description,
        CommandCallback callback
    ) {
        for (const auto& command : mCommands) {
            if (command.mName == name) {
                throw std::logic_error("Duplicate command: " + name);
            }
        }
        return mCommands.emplace_back(name, description, std::move(callback));
    }

    int Application::Run(int argc, const char** argv) {
        mOutput.Reset();
        mOutput.SetFormat(Format::Text);

        int code = 0;
        try {
            std::vector<std::string> args;
            bool literal = false;

            for (int i = 1; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--") {
                    literal = true;
                    args.push_back(arg);
                    continue;
                }

                if (!literal && arg == "--json") {
                    mOutput.SetFormat(Format::Json);
                } else if (!literal && arg == "--output") {
                    if (++i >= argc) throw UsageError("--output needs a value");
                    mOutput.SetFormat(ParseFormat(argv[i]));
                } else if (!literal && arg.starts_with("--output=")) {
                    mOutput.SetFormat(ParseFormat(arg.substr(9)));
                } else {
                    args.push_back(arg);
                }
            }

            code = Dispatch(args);
        } catch (const UsageError& error) {
            mOutput.Error(error.what());
            code = 2;
        } catch (const std::exception& error) {
            mOutput.Error(error.what());
            code = 1;
        }

        mOutput.Flush(code == 0);
        return code;
    }

    int Application::Dispatch(const std::vector<std::string>& args) {
        auto is_help = [](const std::string& a) {
            return a == "--help" || a == "-h";
        };

        if (args.empty() || is_help(args[0])) {
            mOutput.Set("help", Help());
            return 0;
        }

        const auto command = std::find_if(
            mCommands.begin(),
            mCommands.end(),
            [&](const CLI::Command& c) {
                return c.mName == args[0];
            }
        );

        if (command == mCommands.end()) {
            throw UsageError("Unknown command: " + args[0] + " (try --help)");
        }

        const auto& options = command->mOptions;

        auto find_long = [&](const std::string& name) -> const CLI::Option* {
            for (const auto& o : options) {
                if (o.name == name) return &o;
            }
            return nullptr;
        };

        auto find_short = [&](char name) -> const CLI::Option* {
            for (const auto& o : options) {
                if (name != '\0' && o.short_name == name) return &o;
            }
            return nullptr;
        };

        Arguments arguments;
        std::vector<std::string> positional_values;

        auto store = [&](const CLI::Option& o, const std::string& value) {
            if (!o.choices.empty()
                && std::find(o.choices.begin(), o.choices.end(), value) == o.choices.end()) {
                throw UsageError("Invalid value for --" + o.name + ": " + value);
            }
            arguments.Set(o.name, value);
        };

        auto next = [&](std::size_t& i, const CLI::Option& o) -> const std::string& {
            if (i + 1 >= args.size()
                || args[i + 1].starts_with("--")
                || (args[i + 1].size() == 2
                    && args[i + 1][0] == '-'
                    && find_short(args[i + 1][1]))) {
                throw UsageError("--" + o.name + " needs a value");
            }
            return args[++i];
        };
        bool positional_only = false;

        for (std::size_t i = 1; i < args.size(); ++i) {
            const std::string& arg = args[i];

            if (!positional_only && arg == "--") {
                positional_only = true;
                continue;
            }

            if (!positional_only && is_help(arg)) {
                mOutput.Set("help", Help(*command));
                return 0;
            }

            if (!positional_only && arg.size() > 2 && arg.starts_with("--")) {
                const auto equals = arg.find('=');

                const std::string name = arg.substr(
                    2,
                    equals == std::string::npos ? equals : equals - 2
                );

                const CLI::Option* o = find_long(name);

                if (!o) {
                    throw UsageError("Unknown option: --" + name);
                }

                if (equals != std::string::npos) {
                    store(*o, arg.substr(equals + 1));
                } else {
                    if (!o->takes_value) {
                        store(*o, "true");
                    } else if (o->implicit_value) {
                        const bool has_value = i + 1 < args.size()
                            && !args[i + 1].starts_with("--")
                            && !(args[i + 1].size() == 2
                                && args[i + 1][0] == '-'
                                && find_short(args[i + 1][1]));

                        store(*o, has_value ? args[++i] : *o->implicit_value);
                    } else {
                        store(*o, next(i, *o));
                    }
                }
            } else if (!positional_only && arg.size() > 1 && arg[0] == '-') {
                for (std::size_t j = 1; j < arg.size(); ++j) {
                    const CLI::Option* o = find_short(arg[j]);

                    if (!o) {
                        throw UsageError(std::string("Unknown option: -") + arg[j]);
                    }

                    if (!o->takes_value) {
                        store(*o, "true");
                        continue;
                    }

                    store(*o, j + 1 < arg.size()
                        ? arg.substr(j + 1)
                        : next(i, *o));

                    break;
                }
            } else {
                positional_values.push_back(arg);
            }
        }

        // Validate and store positional arguments.
        std::size_t positional_index = 0;

        for (const auto& argument : command->mArguments) {
            if (argument.variadic) {
                std::vector<std::string> values;

                while (positional_index < positional_values.size()) {
                    values.push_back(positional_values[positional_index++]);
                }

                arguments.Set(argument.name, values);
                continue;
            }

            if (positional_index < positional_values.size()) {
                arguments.Set(argument.name, positional_values[positional_index++]);
                continue;
            }

            if (argument.default_value) {
                arguments.Set(argument.name, *argument.default_value);
            } else if (argument.required) {
                throw UsageError("Missing required argument: " + argument.name);
            }
        }

        if (positional_index < positional_values.size()) {
            throw UsageError("Too many positional arguments");
        }

        // Validate and store option defaults.
        for (const auto& o : options) {
            if (arguments.Contains(o.name)) continue;

            if (o.default_value) {
                store(o, *o.default_value);
            } else if (o.required) {
                throw UsageError("Missing required option: --" + o.name);
            }
        }

        return command->mCallback(arguments, mOutput);
    }

    std::string Application::Help() const {
        std::ostringstream help;

        help << mName << " - " << mDescription
             << "\n\nUsage: " << mName
             << " <command> [options]\n\nCommands:";

        for (const auto& c : mCommands) {
            help << "\n  " << c.mName << "  " << c.mDescription;
        }

        help << "\n\nGlobal options:\n"
             << "  -h, --help\n"
             << "  --json\n"
             << "  --output <text|json>";

        return help.str();
    }

    std::string Application::Help(const CLI::Command& command) const {
        std::ostringstream help;

        help << "Usage: " << mName << ' ' << command.mName;

        for (const auto& argument : command.mArguments) {
            help << ' ';

            if (!argument.required) help << '[';

            help << argument.name;

            if (argument.variadic) help << "...";

            if (!argument.required) help << ']';
        }

        help << " [options]\n\n"
             << command.mDescription << "\n\n";

        if (!command.mArguments.empty()) {
            help << "Arguments:";

            for (const auto& argument : command.mArguments) {
                help << "\n  " << argument.name
                     << "  " << argument.description;

                if (argument.required) help << " (required)";
                if (argument.variadic) help << " (multiple values)";

                if (argument.default_value) {
                    help << " [default: " << *argument.default_value << ']';
                }
            }

            help << "\n\n";
        }

        help << "Options:";

        for (const auto& o : command.mOptions) {
            help << "\n  ";

            if (o.short_name != '\0') {
                help << '-' << o.short_name << ", ";
            }

            help << "--" << o.name
                 << (o.takes_value ? " <value>" : "")
                 << "  " << o.description;

            if (o.required && !o.default_value) help << " (required)";
            if (o.default_value) help << " [default: " << *o.default_value << ']';

            for (std::size_t i = 0; i < o.choices.size(); ++i) {
                help << (i ? "|" : " {") << o.choices[i];
            }

            if (!o.choices.empty()) help << '}';
        }

        return help.str();
    }
}