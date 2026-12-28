#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>

namespace CE::Editor {
    struct ShaderConfig {
        std::filesystem::path source_dir = "shaders";
        std::string compiler = "glslc";
        std::string compiler_version = "latest";
        std::string target_env;
        std::vector<std::filesystem::path> include_dirs;
    };
    
    struct ProjectManifest {
        uint32_t manifest_version = 1;

        std::filesystem::path build_output = "build";
        std::string game_data_file = "data.tcf";
        
        std::filesystem::path script_dir = "scripts";
        std::string script_startup_file = "main.as";
        
        std::vector<std::filesystem::path> assets = {"assets"};
        std::vector<std::string> exclude = {".DS_Store"};
        
        ShaderConfig shaders;
    };
}