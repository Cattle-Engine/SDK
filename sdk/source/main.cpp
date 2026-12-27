#include <ce_cli/application.hpp>

#include "ce_sdk/constants.hpp"
#include "ce_sdk/toolchain.hpp"

int main(const int argc, const char** argv) {
    CLI::Application app("CE SDK Manager", "Manages toolchain installations for CE");

    app.Command(
        "list", 
        "Lists available and installed toolchains. Defaults to listing installed toolchains.", 
        CESDK::ListAvaibleToolchains
    ).Option("available", "Lists all available toolchains for download", 'a')
    .Option("installed", "Lists all installed toolchains", 'l')
    .Option("manifest_url", "URL to fetch the toolchain manifest from").Default(CESDK::Constants::kDefaultDownloadURL);

    app.Command("", "", CESDK::InstallToolChain);

    app.Run(argc, argv);   
}