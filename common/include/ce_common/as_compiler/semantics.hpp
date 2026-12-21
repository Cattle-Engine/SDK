#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

#include "ce_common/as_compiler/ast.hpp"
#include "ce_common/as_compiler/attributes.hpp"
#include "ce_common/as_compiler/preprocessor.hpp"

namespace CE::Scripting::Impl::Semantics {
    struct FunctionSignature {
        AST::ASTTypeRef ReturnType;
        std::vector<AST::ASTTypeRef> Parameters;
    };


    struct Symbol {
        AST::ASTDeclaration::Kind Kind;
        std::string QualifiedName; // eg: "Foo::Test"
        std::string InternalName;  // the mangled symbol
        std::string SourceModule;  // source module
        SourceLocation Location;
        bool Exported = false;
        FunctionSignature Signature; // only used for functions
    };

    using Impl::AttributeTarget;

    struct AttributeParameter {
        std::string Name;
        AttributeValueType Type;
        std::optional<AttributeValue> Default; // set = the argument may be omitted
    };

    // Runs during analysis. symbol is nullptr for namespaces.
    using AttributeHandler = std::function<void(
        const AttributeRecord&,
        const AST::ASTDeclaration&,
        const Symbol*
    )>;

    // One place in the script that refers to a symbol carrying the attribute.
    struct AttributeUse {
        const AttributeRecord& Attribute; // QualifiedName and Arguments of the declaration
        SourceLocation Location;          // where it is used
        std::vector<std::string>& Warnings;

        void Warn(const std::string& message) const;
        [[noreturn]] void Error(const std::string& message) const; // fails the build
    };

    using AttributeUseHandler = std::function<void(const AttributeUse&)>;

    struct ASTAttributeInfo {
        std::string Name;
        std::vector<AttributeTarget> AllowedTargets;
        std::vector<AttributeParameter> Parameters;
        AttributeRetention Retention = AttributeRetention::CompileTime;
        bool AllowMultiple = false;
        AttributeHandler Handler;  // runs once, at the declaration
        AttributeUseHandler OnUse; // runs at every use (functions, globals and types only)
    };

    class AttributeRegistry {
    public:
        void Register(ASTAttributeInfo info);

        const ASTAttributeInfo* Find(const std::string& name) const;

    private:
        std::unordered_map<std::string, ASTAttributeInfo> mAttributes;
    };

    class SymbolTable {
      public:
        // returns false if a colliding symbol already exists
        bool Declare(Symbol symbol);

        const Symbol* Find(const std::string& qualified_name) const;
        std::vector<const Symbol*> FindOverloads(const std::string& qualified_name) const;

      private:
        std::unordered_map<std::string, std::vector<Symbol>> mSymbols;
    };

    class SymanticAnalyser {
      public:
        /**
         * @brief Creates a semantic analyser.
         */
        explicit SymanticAnalyser( Preprocessor& processor, std::vector<std::filesystem::path> import_paths = {});

        /**
         * @brief Analyses a module for semantic errors and adds to the mono script if no errors
         *
         * @param module The module to analyse and add
         *
         * @return Does not return anything but throws CE::Scripting::Impl::Exceptions::SemanticError if an error
         * happened
         */
        void CheckModule(AST::ASTModule& module, const std::string module_path, bool include_in_emission = true);

        const Symbol* FindSymbol(const std::string& qualified_name, const std::string& module_path = "") const;
        const Symbol* ResolveSymbol(const std::string& module_path, const std::string& qualified_name) const;

        const Symbol* ResolveFunction(const std::string& module_path, const std::string& name,
                                      const std::vector<AST::ASTTypeRef>& arguments) const;

        std::vector<const Symbol*> ResolveOverloads(const std::string& module_path,
                                                    const std::string& qualified_name) const;

        AST::ASTTypeRef GetMemberType(const std::string& class_name, const std::string& member_name,
                                      const std::string& module_path) const;
        AST::ASTTypeRef GetGlobalType(const Symbol* symbol) const;

        const std::vector<std::string>& GetEmissionOrder() const {
            return mEmissionOrder;
        }
        const std::unordered_map<std::string, AST::ASTModule>& GetParsedModules() const {
            return mParsedModules;
        }

        const std::unordered_map<std::string, std::string>& GetModuleSources() const {
            return mModuleSources;
        }

        void SetModuleSource(const std::string& module_path, const std::string& source) {
            mModuleSources[module_path] = source;
        }

        const Symbol* FindDeclarationSymbol(const std::string& qualified_name, const std::string& module_path,
                                            const AST::ASTDeclaration& decl) const;


        // Called by the generator for each symbol it resolves; runs the OnUse handlers.
        void NotifyUse(const Symbol& symbol, const SourceLocation& location) const;

        // "file:line:column: warning: message", filled by OnUse handlers.
        const std::vector<std::string>& GetWarnings() const { return mWarnings; }

        AttributeRegistry& GetAttributeRegistry() { return mAttributeRegistry; }

        // Runtime-retention attributes of every emitted module. Pass to ByteCodeWriter.
        const std::vector<AttributeRecord>& GetRuntimeAttributes() const { return mRuntimeAttributes; }
      private:
        struct ExportInfo {
            std::string OriginalName;
            std::string InternalName;
            AST::ASTDeclaration::Kind Type;
            std::string Namespace;
            std::string Modulepath;
            FunctionSignature Signature;
        };

        // Each module owns its private declarations. Cross-module visibility is
        // controlled exclusively by mModuleExports.
        std::vector<std::filesystem::path> mImportPaths;
        std::unordered_map<std::string, SymbolTable> mModuleSymbols;
        std::unordered_map<std::string, std::vector<ExportInfo>> mModuleExports;
        std::unordered_map<std::string, bool> mAnalyzedModules; // false = in-progres, true = done
        std::unordered_map<std::string, AST::ASTModule> mParsedModules;
        std::vector<std::string> mEmissionOrder;
        Preprocessor& mPreprocessor;
        std::unordered_map<std::string, std::vector<ExportInfo>> mModuleUsing;
        std::unordered_map<std::string, std::string> mModuleSources;

        AttributeRegistry mAttributeRegistry;
        std::vector<AttributeRecord> mRuntimeAttributes;
        struct TrackedAttribute {
            AttributeRecord Record;
            const ASTAttributeInfo* Info; // owned by mAttributeRegistry
        };
        std::unordered_map<std::string, std::vector<TrackedAttribute>> mTracked; // by internal name
        mutable std::vector<std::string> mWarnings; // the generator only has a const analyser

        void ValidateAttributes(
            const std::vector<AST::ASTAttribute>& attributes,
            AttributeTarget target
        ) const;

        void ValidateDeclarationAttributes(
            const AST::ASTDeclaration& declaration
        ) const;

        void VisitDeclaration(AST::ASTDeclaration& decl, const std::string& enclosing_namespace,
                              const std::string& module_hash, const std::string& module_path);
        AST::ASTModule LoadAndParseModule(const std::string& module_path);

        std::string GenerateInternalName(const AST::ASTDeclaration& decl, const std::string& namespace_path,
                                         const std::string& module_hash);
        std::string GenerateSignatureHash(const AST::ASTFunction func) const;
        // Evaluates static_asserts and attribute arguments.
        void EvaluateCompileTime(
            const AST::ASTModule& module,
            const std::string& module_path,
            bool include_in_emission
        );
    };
} // namespace CE::Scripting::Impl::Semantics
