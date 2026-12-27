#pragma once

#include "ce_cli/arguments.hpp"
#include <ce_cli/application.hpp>

namespace CESDK {
    int ListAvaibleToolchains(const CLI::Arguments& args, CLI::Output& out);
    int InstallToolChain(const CLI::Arguments& args, CLI::Output& out);
}