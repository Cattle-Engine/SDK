#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

#include "ce_common/as_compiler/ast.hpp"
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

    enum class AttributeTarget {
        Function,
        Global,
        Type,
        Namespace,
        Member,
    };

    using AttributeHandler = std::function<void(
        const AST::ASTAttribute&,
        const AST::ASTDeclaration&,
        const Symbol&
    )>;

    struct ASTAttributeInfo {
        std::string Name;
        std::vector<AttributeTarget> AllowedTargets;
        size_t MinArguments = 0;
        size_t MaxArguments = 0;
        bool AllowMultiple = false;
        AttributeHandler Handler;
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


        AttributeRegistry GetAttributeRegistry() { return mAttributeRegistry; }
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
        void CheckAssertions(
            const AST::ASTModule& module,
            const std::string& module_path
        );
    };
} // namespace CE::Scripting::Impl::Semantics
