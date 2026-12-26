#include "ce_cli/application.hpp"

#include <algorithm>
#include <exception>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace CLI {
    namespace {
        // Bad input from the user (exit code 2), as opposed to a failing command (1).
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
            // Pull out the global output switches first, wherever they are,
            // so that parse errors are reported in the requested format too.
            std::vector<std::string> args;
            bool literal = false;

            for (int i = 1; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--") literal = true;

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
        auto isHelp = [](const std::string& a) { return a == "--help" || a == "-h"; };

        if (args.empty() || isHelp(args[0])) {
            mOutput.Set("help", Help());
            return 0;
        }

        const auto command = std::find_if(mCommands.begin(), mCommands.end(),
            [&](const CLI::Command& c) { return c.mName == args[0]; });
        if (command == mCommands.end()) {
            throw UsageError("Unknown command: " + args[0] + " (try --help)");
        }

        const auto& options = command->mOptions;
        auto findLong = [&](const std::string& name) -> const CLI::Option* {
            for (const auto& o : options) if (o.name == name) return &o;
            return nullptr;
        };
        auto findShort = [&](char name) -> const CLI::Option* {
            for (const auto& o : options) if (name != '\0' && o.short_name == name) return &o;
            return nullptr;
        };

        Arguments arguments;

        auto store = [&](const CLI::Option& o, const std::string& value) {
            if (!o.choices.empty()
                && std::find(o.choices.begin(), o.choices.end(), value) == o.choices.end()) {
                throw UsageError("Invalid value for --" + o.name + ": " + value);
            }
            arguments.Set(o.name, value);
        };

        // The token after an option is its value unless it looks like another option.
        // A leading single dash is allowed, for negative numbers.
        auto next = [&](std::size_t& i, const CLI::Option& o) -> const std::string& {
            if (i + 1 >= args.size() || args[i + 1].starts_with("--")
                || (args[i + 1].size() == 2 && args[i + 1][0] == '-' && findShort(args[i + 1][1]))) {
                throw UsageError("--" + o.name + " needs a value");
            }
            return args[++i];
        };

        for (std::size_t i = 1; i < args.size(); ++i) {
            const std::string& arg = args[i];

            if (isHelp(arg)) {
                mOutput.Set("help", Help(*command));
                return 0;
            }

            if (arg.size() > 2 && arg.starts_with("--")) {
                // --name, --name value, --name=value
                const auto equals = arg.find('=');
                const std::string name = arg.substr(2, equals == std::string::npos ? equals : equals - 2);

                const CLI::Option* o = findLong(name);
                if (!o) throw UsageError("Unknown option: --" + name);

                if (equals != std::string::npos) {
                    store(*o, arg.substr(equals + 1));
                } else {
                    store(*o, o->takes_value ? next(i, *o) : "true");
                }
            } else if (arg.size() > 1 && arg[0] == '-' && arg != "--") {
                // -v, -abc, -n value, -nvalue
                for (std::size_t j = 1; j < arg.size(); ++j) {
                    const CLI::Option* o = findShort(arg[j]);
                    if (!o) throw UsageError(std::string("Unknown option: -") + arg[j]);

                    if (!o->takes_value) {
                        store(*o, "true");
                        continue;
                    }
                    store(*o, j + 1 < arg.size() ? arg.substr(j + 1) : next(i, *o));
                    break;
                }
            } else {
                throw UsageError("Unexpected argument: " + arg);
            }
        }

        for (const auto& o : options) {
            if (arguments.Contains(o.name)) continue;
            if (o.default_value) store(o, *o.default_value);
            else if (o.required) throw UsageError("Missing required option: --" + o.name);
        }

        return command->mCallback(arguments);
    }

    std::string Application::Help() const {
        std::ostringstream help;
        help << mName << " - " << mDescription << "\n\nUsage: " << mName
             << " <command> [options]\n\nCommands:";

        for (const auto& c : mCommands) {
            help << "\n  " << c.mName << "  " << c.mDescription;
        }

        help << "\n\nGlobal options:\n  -h, --help\n  --json\n  --output <text|json>";
        return help.str();
    }

    std::string Application::Help(const CLI::Command& command) const {
        std::ostringstream help;
        help << "Usage: " << mName << ' ' << command.mName << " [options]\n\n"
             << command.mDescription << "\n\nOptions:";

        for (const auto& o : command.mOptions) {
            help << "\n  ";
            if (o.short_name != '\0') help << '-' << o.short_name << ", ";
            help << "--" << o.name << (o.takes_value ? " <value>" : "") << "  " << o.description;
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
