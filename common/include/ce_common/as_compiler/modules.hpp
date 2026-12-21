#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <filesystem>
#include <functional>

#include "ce_common/as_compiler/attributes.hpp"
#include "ce_common/as_compiler/preprocessor.hpp"

namespace FS = std::filesystem;

namespace CE::Scripting::Impl {
    namespace Semantics {
        class AttributeRegistry; // include semantics.hpp to register attributes
    }

    struct GeneratedScriptSection {
        std::string Name;
        std::string Code;
        std::string Source; // DO NOT, use this to compile
    };

    struct SourceLocation {
        std::string File;
        uint32_t Line = 0;
        uint32_t Column = 0;
    };

    struct MangledSymbolInfo {
        enum class SymbolType { Function, Global, Type, Internal };

        bool Exported = false;
        SymbolType Type = SymbolType::Internal;
        SourceLocation Location;

        std::string ModuleName;
        std::string NameSpace;
        std::string Name;

        std::string Signature;
        std::string ReturnType;

        uint64_t ModuleHash = 0;
        uint64_t NameSpaceHash = 0;
        uint64_t SymbolHash = 0;
        uint64_t SignatureHash = 0;
        uint64_t TypeHash = 0;

        std::string MangledName;

        std::string GenerateMangledName() const;
    };

    struct GeneratedSymbolInfo {
        std::string InternalName;
        std::string QualifiedName;
        std::string DisplayName;
        std::string Kind;
    };

    struct ModuleInfo {
        enum class ModuleState { NotLoaded, Loaded };

        std::string Name;
        uint64_t Hash = 0;

        std::vector<std::string> Imports;
        std::vector<MangledSymbolInfo> Symbols;

        std::string GeneratedCode;
    };

    class ModuleImporter {
      public:
        explicit ModuleImporter(std::vector<FS::path> import_paths, Preprocessor& processor);

        /**
         * @brief Used to load 1 script file and resolve it's imports
         * @return Returns a std::string with everything resolved to be built to bytecode, throws if an error happened
         */
        std::vector<GeneratedScriptSection> LoadFile(const std::string& filepath);
        // Called on each LoadFile, before analysis, to register the known attributes.
        void SetAttributeSetup(std::function<void(Semantics::AttributeRegistry&)> setup) {
            mAttributeSetup = std::move(setup);
        }
        // Runtime attributes found by the last successful LoadFile.
        const std::vector<AttributeRecord>& GetRuntimeAttributes() const {
            return mRuntimeAttributes;
        }
        // Warnings from the last successful LoadFile.
        const std::vector<std::string>& GetWarnings() const {
            return mWarnings;
        }
        // ModuleInfo LoadModule(const std::string& name);
        std::string GetGeneratedEntrypoint(const std::string& source_name) const;
        const std::unordered_map<std::string, std::string>& GetDiagnosticSymbolNames() const {
            return mDiagnosticSymbolNames;
        }
        const std::vector<GeneratedSymbolInfo>& GetGeneratedSymbols() const {
            return mGeneratedSymbols;
        }

      private:
        FS::path ResolvePath(const FS::path& path) const;
        std::string GenerateCombinedScripts();

        std::vector<FS::path> mImportPaths;
        std::vector<std::string> mLoadModules;
        std::unordered_map<std::string, std::string> mEntrypoints;
        std::unordered_map<std::string, std::string> mDiagnosticSymbolNames;
        std::vector<GeneratedSymbolInfo> mGeneratedSymbols;
        Preprocessor& mPreprocessor;
        std::function<void(Semantics::AttributeRegistry&)> mAttributeSetup;
        std::vector<AttributeRecord> mRuntimeAttributes;
        std::vector<std::string> mWarnings;
    };
} // namespace CE::Scripting::Impl
