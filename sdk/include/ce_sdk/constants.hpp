#pragma once

namespace CESDK::Constants {
    inline constexpr auto kVersionString = "1.0";
    inline const char* kDefaultDownloadURL = "https://raw.githubusercontent.com/Cattle-Engine/SDK/refs/heads/main/ce_distribution_manifest.yaml";

    inline constexpr const char* kApplicationName = "ce_sdk_manager";
    inline constexpr const char* kToolchainDirName = "toolchains";
    // Combined with the kToolChainDirName so kToolChainDirName/toolchain_manifest.yaml
    inline const char* kLocalManifest = "installed_toolchains.yaml";
}