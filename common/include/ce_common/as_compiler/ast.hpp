#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "ce_common/as_compiler/lexer.hpp"
#include "ce_common/as_compiler/modules.hpp"

namespace CE::Scripting::Impl::AST {
    struct ASTImport {
        std::string Module;
        std::vector<std::string> Path;
        std::optional<std::string> Symbol;
        bool Exported = false;
        bool IsUsing = false;
        bool IsFileImport = false;

        SourceLocation Location;
    };

    struct ASTTypeRef {
        std::string Name;

        bool IsConst = false;
        bool IsReference = false;
        bool IsHandle = false;
        uint32_t ArrayDepth = 0;
        bool IsAuto = false;

        std::vector<ASTTypeRef> TemplateArguments;
    };

    struct ASTParameter {
        ASTTypeRef Type;
        std::string Name;
        // AngelScript parameter direction: in, out, or inout.
        std::string Direction;
    };

    struct ASTLocalVariable {
        ASTTypeRef Type;
        std::string Name;
    };

    struct ASTFunction {
        std::string Name;
        ASTTypeRef ReturnType;

        std::vector<ASTParameter> Parameters;
        std::vector<Lexer::Token> Body;
        std::vector<ASTLocalVariable> LocalVariables;
    };

    struct ASTAssert {
        std::vector<Lexer::Token> Condition;
        std::string Message;
        SourceLocation Location;
    };

    struct ASTGlobal {
        ASTTypeRef Type;
        std::string Name;

        std::vector<Lexer::Token> Initializer;
    };

    // [[name]] or [[name(arg, ...)]]. Arguments are kept as raw tokens (without
    // the surrounding parentheses) and are validated later by semantics.
    struct ASTAttribute {
        std::string Name; // "entry", or "Foo::bar" when scoped
        std::vector<Lexer::Token> Arguments;
        SourceLocation Location;
    };

    // Attributes attached to a member inside a class/struct body.
    struct ASTMemberAttributes {
        std::string Member; // member / method name
        std::vector<ASTAttribute> Attributes;
    };

    struct ASTType {
        std::string Name;

        // Tokens between the class name and its body, e.g. ": ISystem".
        // Keeping these verbatim preserves AngelScript interface inheritance.
        std::vector<Lexer::Token> BaseTypes;
        std::vector<Lexer::Token> Body;

        // Attributes found on members of the body. They are stripped from Body
        // so the emitted AngelScript never sees [[...]].
        std::vector<ASTMemberAttributes> MemberAttributes;
    };

    struct ASTNamespace;

    struct ASTRawDeclaration {
        std::string Kind;
        std::vector<Lexer::Token> Tokens;
    };

    struct ASTDeclaration {
        enum class Kind { Function, Global, Type, Namespace, Raw };

        Kind Type;
        bool Exported = false;

        std::string Name;
        SourceLocation Location;
        std::string NameSpace;
        std::vector<ASTAttribute> Attributes; // [[...]] written before the declaration

        std::variant<ASTFunction, ASTGlobal, ASTType, std::shared_ptr<ASTNamespace>, ASTRawDeclaration> Data;
    };

    struct ASTNamespace {
        std::string Name;

        std::vector<ASTDeclaration> Declarations;
    };

    struct ASTModule {
        std::vector<ASTImport> Imports;
        std::vector<ASTDeclaration> Declarations;
        std::vector<ASTAssert> Assertions;
    };

    /**
     * @brief Hashes a module deterministly
     *
     * This is mostly used by the ast to generate the internal name
     *
     * @return Returns a uint64_t of the hashed module
     */
    uint64_t HashModule(const ASTModule& module);
} // namespace CE::Scripting::Impl::AST
