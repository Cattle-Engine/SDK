#pragma once

#include <string>

#include "ce_cli/arguments.hpp"
#include <ce_cli/application.hpp>

namespace CESDK {
    // For example "linux-x86_64" or "windows-arm64".
    std::string HostPlatform();

    int ListAvaibleToolchains(const CLI::Arguments& args, CLI::Output& out);
    int InstallToolChain(const CLI::Arguments& args, CLI::Output& out);
    int UninstallToolChain(const CLI::Arguments& args, CLI::Output& out);
    int AddToolChainToPath(const CLI::Arguments& args, CLI::Output& out);
    int RemoveToolChainFromPath(const CLI::Arguments& args, CLI::Output& out);
}