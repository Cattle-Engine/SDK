#include <ce_cli/application.hpp>

#include "ce_sdk/constants.hpp"
#include "ce_sdk/toolchain.hpp"

int main(const int argc, const char** argv) {
    CLI::Application app("ce_sdk", "Manages toolchain installations for Cattle Engine");

    app.Command(
        "list",
        "Lists available and installed toolchains. Defaults to listing installed toolchains.",
        CESDK::ListAvaibleToolchains
    ).Option("available", "Lists all available toolchains for download", 'a').ImplicitValue("true")
    .Option("installed", "Lists all installed toolchains", 'l').ImplicitValue("true")
    .Option("manifest_url", "URL to fetch the toolchain manifest from").Default(CESDK::Constants::kDefaultDownloadURL);

    app.Command(
        "install",
        "Installs a specified toolchain",
        CESDK::InstallToolChain
    ).Argument("Version", "Specific version to install OR 'latest' to install the latest toolchain")
    .Option("platform", "Which platform to install", 'p').Default(CESDK::HostPlatform())
    .Option("manifest_url", "URL to fetch the toolchain manifest from").Default(CESDK::Constants::kDefaultDownloadURL);

    app.Command(
        "uninstall",
        "Uninstalls a specified toolchain",
        CESDK::UninstallToolChain
    ).Argument("Version", "Version of the toolchain to uninstall")
    .Option("platform", "Platform of the toolchain to uninstall", 'p').Default(CESDK::HostPlatform());

    app.Command(
        "path-add",
        "Adds an installed toolchain to your PATH",
        CESDK::AddToolChainToPath
    ).Argument("Version", "Version of the toolchain")
    .Option("platform", "Platform of the toolchain", 'p').Default(CESDK::HostPlatform());

    app.Command(
        "path-remove",
        "Removes a toolchain from your PATH",
        CESDK::RemoveToolChainFromPath
    ).Argument("Version", "Version of the toolchain")
    .Option("platform", "Platform of the toolchain", 'p').Default(CESDK::HostPlatform());

    app.Run(argc, argv);
}
