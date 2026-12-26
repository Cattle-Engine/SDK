#pragma once

namespace CESDK::Defaults {
    const char* kDefaultDownloadURL = "https://raw.githubusercontent.com/Cattle-Engine/SDK/refs/heads/main/ce_distribution_manifest.yaml";
    constexpr const char* kToolchainDirName = "ce_toolchains";
    // Combined with the kToolChainDirName so kToolChainDirName/toolchain_manifest.yaml
    const char* kLocalManifest = "toolchain_manifest.yaml";
}