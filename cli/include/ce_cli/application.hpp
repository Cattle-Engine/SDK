#pragma once

#include <string>
#include <functional>
#include <deque>
#include <vector>

#include "ce_cli/command.hpp"
#include "ce_cli/output.hpp"

namespace CLI {
    class Application {
        public:
            Application(const std::string& name, const std::string& description);

            CLI::Command& Command(
                const std::string& name,
                const std::string& description,
                CommandCallback callback
            );

            int Run(int argc, const char** argv);

            // Capture the app in your callbacks to write results.
            CLI::Output& Output() { return mOutput; }
        private:
            int Dispatch(const std::vector<std::string>& args);
            std::string Help() const;
            std::string Help(const CLI::Command& command) const;

            std::string mName;
            std::string mDescription;

            std::deque<CLI::Command> mCommands; // deque keeps references valid
            CLI::Output mOutput;
    };
}