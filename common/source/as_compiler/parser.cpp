#include "ce_common/as_compiler/parser.hpp"

#include <memory>
#include <unordered_set>

#include "ce_common/as_compiler/exceptions.hpp"
#include "ce_common/as_compiler/lexer.hpp"

namespace CE::Scripting::Impl::Parser {
    class Parser {
      public:
        Parser(const std::vector<Lexer::Token>& tokens) : mTokens(tokens) {}

        AST::ASTModule Parse() {
            AST::ASTModule script_module;

            while (Current().Type != Lexer::Token::TokenType::EndOfFile) {
                if (Current().Type == Lexer::Token::TokenType::KeywordImport ||
                    Current().Type == Lexer::Token::TokenType::KeywordUsing) {
                    script_module.Imports.push_back(ParseImport());
                    continue;
                }

                if (Current().Type == Lexer::Token::TokenType::KeywordAssert) {
                    script_module.Assertions.push_back(ParseAssert());
                    continue;
                }

                if (Current().Type == Lexer::Token::TokenType::KeywordExport &&
                    (Peek().Type == Lexer::Token::TokenType::KeywordImport ||
                     Peek().Type == Lexer::Token::TokenType::KeywordUsing)) {
                    Advance(); // consume 'export'
                    AST::ASTImport import = ParseImport();
                    import.Exported = true;
                    script_module.Imports.push_back(import);
                    continue;
                }

                script_module.Declarations.push_back(ParseDeclaration());
            }

            return script_module;
        }

      private:
        const Lexer::Token& Current() {
            return mTokens.at(mPosition);
        }
        void Advance() {
            mPosition++;
        }

        bool Match(Lexer::Token::TokenType type) {
            if (Current().Type != type) {
                return false;
            }

            mPosition++;
            return true;
        }

        bool IsSymbol(const std::string& value) {
            return Current().Type == Lexer::Token::TokenType::Symbol &&
                Current().Value == value;
        }

        bool MatchSymbol(const std::string& value) {
            if (!IsSymbol(value)) {
                return false;
            }

            Advance();
            return true;
        }

        std::string TokenTypeName(Lexer::Token::TokenType type) {
            using TokenType = Lexer::Token::TokenType;

            switch (type) {
                case TokenType::KeywordImport:
                    return "'import'";
                case TokenType::KeywordExport:
                    return "'export'";
                case TokenType::KeywordNamespace:
                    return "'namespace'";
                case TokenType::KeywordClass:
                    return "'class'";
                case TokenType::KeywordStruct:
                    return "'struct'";
                case TokenType::KeywordConst:
                    return "'const'";
                case TokenType::KeywordAuto:
                    return "'auto'";
                case TokenType::KeywordUsing:
                    return "'using'";
                case TokenType::OpenBracket:
                    return "'['";
                case TokenType::CloseBracket:
                    return "']'";
                case TokenType::Handle:
                    return "'@'";
                case TokenType::Reference:
                    return "'&'";
                case TokenType::ScopeResolution:
                    return "'::'";
                case TokenType::Assignment:
                    return "'='";
                case TokenType::Identifier:
                    return "an identifier";
                case TokenType::String:
                    return "a string literal";
                case TokenType::Number:
                    return "a number literal";
                case TokenType::Symbol:
                    return "a symbol";
                case TokenType::OpenBrace:
                    return "'{'";
                case TokenType::CloseBrace:
                    return "'}'";
                case TokenType::OpenParen:
                    return "'('";
                case TokenType::CloseParen:
                    return "')'";
                case TokenType::Comma:
                    return "','";
                case TokenType::Semicolon:
                    return "';'";
                case TokenType::KeywordAssert:
                    return "static_assert";
                case TokenType::EndOfFile:
                    return "end of file";
                default:
                    return "another token";
            }
        }

        std::string TokenDescription(const Lexer::Token& token) {
            if (token.Type == Lexer::Token::TokenType::EndOfFile) {
                return "end of file";
            }

            if (!token.Value.empty()) {
                return "'" + token.Value + "'";
            }

            return TokenTypeName(token.Type);
        }

        bool IsAngelScriptGrammarKeyword(const std::string& value) {
            static const std::unordered_set<std::string> keywords = {
                "enum",
                "typedef",
                "funcdef",
                "property",
                "interface",
                "mixin",
                "shared",
                "override",
                "final",
                "private",
                "protected",
                "public",
                "abstract",
                "virtual",
                "const",
                "in",
                "out",
                "inout",
                "return",
                "break",
                "continue",
                "if",
                "else",
                "for",
                "while",
                "switch",
                "case",
                "default",
                "do",
                "try",
                "catch",
                "throws",
                "class",
                "struct",
                "namespace",
                "enum",
                "import",
                "using",
                "export"};
            return keywords.contains(value);
        }

        bool IsAttributeStart() {
            return Current().Type == Lexer::Token::TokenType::OpenBracket &&
                Peek().Type == Lexer::Token::TokenType::OpenBracket;
        }

        // Parses zero or more attribute lists: [[a, b(1, 2)]] [[c]]
        std::vector<AST::ASTAttribute> ParseAttributes() {
            using TokenType = Lexer::Token::TokenType;
            std::vector<AST::ASTAttribute> attributes;

            while (IsAttributeStart()) {
                Advance(); // [
                Advance(); // [

                if (Current().Type == TokenType::CloseBracket) {
                    Error("expected an attribute name, but found an empty attribute list");
                }

                while (true) {
                    AST::ASTAttribute attribute;
                    attribute.Location = Current().Location;
                    attribute.Name = Expect(TokenType::Identifier, "as an attribute name").Value;

                    while (Current().Type == TokenType::ScopeResolution) {
                        Advance();
                        attribute.Name += "::" + Expect(
                            TokenType::Identifier,
                            "as an attribute name after '::'"
                        ).Value;
                    }

                    if (Match(TokenType::OpenParen)) {
                        int paren_depth = 0;
                        while (true) {
                            if (Current().Type == TokenType::EndOfFile) {
                                Error(
                                    "expected ')' to close arguments of attribute '" +
                                    attribute.Name + "', but reached end of file"
                                );
                            }
                            if (Current().Type == TokenType::OpenParen) {
                                ++paren_depth;
                            } else if (Current().Type == TokenType::CloseParen) {
                                if (paren_depth == 0) {
                                    break;
                                }
                                --paren_depth;
                            }
                            attribute.Arguments.push_back(Current());
                            Advance();
                        }
                        Expect(TokenType::CloseParen, "to close arguments of attribute '" + attribute.Name + "'");
                    }

                    attributes.push_back(std::move(attribute));

                    if (Match(TokenType::Comma)) {
                        continue;
                    }
                    break;
                }

                Expect(TokenType::CloseBracket, "to close the attribute list with ']]'");
                Expect(TokenType::CloseBracket, "to close the attribute list with ']]'");
            }

            return attributes;
        }

        AST::ASTRawDeclaration ParseRawDeclaration(const std::string& kind = "declaration") {
            AST::ASTRawDeclaration raw;
            raw.Kind = kind;

            while (Current().Type != Lexer::Token::TokenType::EndOfFile) {
                raw.Tokens.push_back(Current());
                if (Current().Type == Lexer::Token::TokenType::Semicolon) {
                    Advance();
                    break;
                }

                if (Current().Type == Lexer::Token::TokenType::OpenBrace) {
                    int brace_depth = 1;
                    Advance();
                    while (brace_depth > 0 && Current().Type != Lexer::Token::TokenType::EndOfFile) {
                        raw.Tokens.push_back(Current());
                        if (Current().Type == Lexer::Token::TokenType::OpenBrace) {
                            brace_depth++;
                        } else if (Current().Type == Lexer::Token::TokenType::CloseBrace) {
                            brace_depth--;
                        }
                        Advance();
                    }

                    if (Current().Type == Lexer::Token::TokenType::Semicolon) {
                        raw.Tokens.push_back(Current());
                        Advance();
                    }
                    break;
                }

                Advance();
            }

            if (Current().Type == Lexer::Token::TokenType::EndOfFile && raw.Tokens.empty()) {
                Error("expected a declaration, but reached end of file");
            }

            return raw;
        }

        const Lexer::Token& Expect(
            Lexer::Token::TokenType type,
            const std::string& context = {}
        ) {
            if (Current().Type != type) {
                std::string message = "expected " + TokenTypeName(type);

                if (!context.empty()) {
                    message += " " + context;
                }

                message += ", but found " + TokenDescription(Current());

                Error(message);
            }

            return mTokens[mPosition++];
        }

        [[noreturn]] void Error(
            const std::string& message,
            const Lexer::Token& token
        ) {
            throw Exceptions::ParserError(message, token.Location);
        }

        [[noreturn]] void Error(const std::string& message) {
            Error(message, Current());
        }

        const Lexer::Token& Peek(size_t offset = 1) {
            size_t idx = mPosition + offset;
            if (idx >= mTokens.size()) {
                return mTokens.back();
            }
            return mTokens[idx];
        }

        bool IsTypeRefAhead() {
            const size_t saved_position = mPosition;

            try {
                ParseTypeRef();

                const bool result = Current().Type == Lexer::Token::TokenType::Identifier;

                mPosition = saved_position;
                return result;
            } catch (const Exceptions::ParserError&) {
                mPosition = saved_position;
                return false;
            }
        }

        AST::ASTImport ParseImport() {
            AST::ASTImport result;
            result.Location = Current().Location;

            // consume either 'import' or 'using'
            if (Current().Type != Lexer::Token::TokenType::KeywordImport &&
                Current().Type != Lexer::Token::TokenType::KeywordUsing) {
                throw Exceptions::ParserError(
                    "Expected 'import' or 'using'",
                    Current().Location
                );
            }

            // store whether this is 'using' vs 'import'
            result.IsUsing =
                (Current().Type == Lexer::Token::TokenType::KeywordUsing);
            Advance();

            // parse the first identifier
            if (Current().Type != Lexer::Token::TokenType::Identifier) {
                throw Exceptions::ParserError(
                    "Expected identifier",
                    Current().Location
                );
            }

            std::string first_part = Current().Value;
            Advance();

            // check if we have a scope resolution (::)
            if (Current().Type == Lexer::Token::TokenType::ScopeResolution) {
                Advance(); // consume ::

                // we have module::symbol
                if (Current().Type != Lexer::Token::TokenType::Identifier) {
                    throw Exceptions::ParserError(
                        "Expected symbol name after '::'",
                        Current().Location
                    );
                }

                result.Module = first_part;
                result.Symbol = Current().Value;
                result.Path.push_back(first_part); // keep path for compatibility
                result.Path.push_back(Current().Value);
                Advance();
            } else {
                // we just have a module/file import
                result.Module = first_part;
                result.Path.push_back(first_part);
                // result.Symbol remains nullopt)
            }

            Expect(Lexer::Token::TokenType::Semicolon);
            return result;
        }


        AST::ASTAssert ParseAssert() {
            AST::ASTAssert assertion;
            assertion.Location = Current().Location;

            Expect(
                Lexer::Token::TokenType::KeywordAssert,
                "to begin a static assertion"
            );
            Expect(
                Lexer::Token::TokenType::OpenParen,
                "after 'static_assert'"
            );

            int paren_depth = 0;
            int bracket_depth = 0;
            int brace_depth = 0;

            // Capture the condition until its top-level comma.
            while (Current().Type != Lexer::Token::TokenType::EndOfFile) {
                const auto type = Current().Type;

                if (type == Lexer::Token::TokenType::Comma &&
                    paren_depth == 0 &&
                    bracket_depth == 0 &&
                    brace_depth == 0) {
                    break;
                }

                if (type == Lexer::Token::TokenType::CloseParen &&
                    paren_depth == 0) {
                    Error(
                        "expected ',' after the static assertion condition"
                    );
                }

                if (type == Lexer::Token::TokenType::OpenParen) {
                    ++paren_depth;
                } else if (type == Lexer::Token::TokenType::CloseParen) {
                    --paren_depth;
                } else if (type == Lexer::Token::TokenType::OpenBracket) {
                    ++bracket_depth;
                } else if (type == Lexer::Token::TokenType::CloseBracket) {
                    if (bracket_depth == 0) {
                        Error("unexpected ']' in static assertion condition");
                    }
                    --bracket_depth;
                } else if (type == Lexer::Token::TokenType::OpenBrace) {
                    ++brace_depth;
                } else if (type == Lexer::Token::TokenType::CloseBrace) {
                    if (brace_depth == 0) {
                        Error("unexpected '}' in static assertion condition");
                    }
                    --brace_depth;
                }

                assertion.Condition.push_back(Current());
                Advance();
            }

            if (Current().Type == Lexer::Token::TokenType::EndOfFile) {
                Error(
                    "expected ',' and an assertion message, "
                    "but reached end of file"
                );
            }

            if (assertion.Condition.empty()) {
                Error("expected a condition in static assertion");
            }

            Expect(
                Lexer::Token::TokenType::Comma,
                "between the static assertion condition and message"
            );

            const Lexer::Token& message_token = Expect(
                Lexer::Token::TokenType::String,
                "as the static assertion message"
            );

            // The lexer retains the quotes in string token values.
            assertion.Message = message_token.Value;

            if (assertion.Message.size() >= 2) {
                const char quote = assertion.Message.front();

                if ((quote == '"' || quote == '\'') &&
                    assertion.Message.back() == quote) {
                    assertion.Message = assertion.Message.substr(
                        1,
                        assertion.Message.size() - 2
                    );
                }
            }

            Expect(
                Lexer::Token::TokenType::CloseParen,
                "to close 'static_assert'"
            );
            Expect(
                Lexer::Token::TokenType::Semicolon,
                "after 'static_assert'"
            );

            return assertion;
        }

        AST::ASTFunction ParseFunction(
            AST::ASTTypeRef type,
            std::string name
        ) {
            AST::ASTFunction func;
            func.Name = name;
            func.ReturnType = type;

            Expect(
                Lexer::Token::TokenType::OpenParen,
                "after function name '" + name + "'"
            );

            while (Current().Type != Lexer::Token::TokenType::CloseParen) {
                if (Current().Type ==
                    Lexer::Token::TokenType::EndOfFile) {
                    Error(
                        "expected ')' to close parameter list of function '" +
                        name + "', but reached end of file"
                    );
                }
                AST::ASTParameter param;
                param.Type = ParseTypeRef();

                if (Current().Type ==
                        Lexer::Token::TokenType::Identifier &&
                    (Current().Value == "in" ||
                     Current().Value == "out" ||
                     Current().Value == "inout")) {
                    param.Direction = Current().Value;
                    Advance();
                }

                if (Current().Type == Lexer::Token::TokenType::Identifier) {
                    param.Name = Current().Value;
                    Advance();
                }
                func.Parameters.push_back(param);

                if (Current().Type == Lexer::Token::TokenType::Assignment) {
                    Advance();
                    int paren_depth = 0;
                    int bracket_depth = 0;
                    int brace_depth = 0;
                    while (Current().Type != Lexer::Token::TokenType::EndOfFile) {
                        if (Current().Type == Lexer::Token::TokenType::OpenParen) ++paren_depth;
                        else if (Current().Type == Lexer::Token::TokenType::CloseParen) {
                            if (paren_depth == 0) break;
                            --paren_depth;
                        } else if (Current().Type == Lexer::Token::TokenType::OpenBracket) ++bracket_depth;
                        else if (Current().Type == Lexer::Token::TokenType::CloseBracket) {
                            if (bracket_depth == 0) break;
                            --bracket_depth;
                        } else if (Current().Type == Lexer::Token::TokenType::OpenBrace) ++brace_depth;
                        else if (Current().Type == Lexer::Token::TokenType::CloseBrace) {
                            if (brace_depth == 0) break;
                            --brace_depth;
                        }
                        if (Current().Type == Lexer::Token::TokenType::Comma && paren_depth == 0 && bracket_depth == 0 &&
                            brace_depth == 0) {
                            break;
                        }
                        Advance();
                    }
                    if (Current().Type == Lexer::Token::TokenType::Comma) {
                        Advance();
                        continue;
                    }
                }

                if (Current().Type !=
                    Lexer::Token::TokenType::CloseParen) {
                    Expect(
                        Lexer::Token::TokenType::Comma,
                        "between parameters of function '" + name + "'"
                    );
                }
            }

            Expect(
                Lexer::Token::TokenType::CloseParen,
                "to close parameter list of function '" + name + "'"
            );

            if (Current().Type == Lexer::Token::TokenType::Semicolon) {
                Advance();
                return func;
            }

            size_t body_start_idx = mPosition;
            Expect(
                Lexer::Token::TokenType::OpenBrace,
                "to begin body of function '" + name + "'"
            );

            int brace_depth = 1;
            while (brace_depth > 0 &&
                   Current().Type !=
                       Lexer::Token::TokenType::EndOfFile) {
                if (IsTypeRefAhead()) {
                    size_t saved_pos = mPosition;

                    AST::ASTLocalVariable local;
                    local.Type = ParseTypeRef();
                    local.Name = Expect(
                        Lexer::Token::TokenType::Identifier,
                        "as the name of a local variable in function '" +
                            name + "'"
                    ).Value;

                    func.LocalVariables.push_back(local);

                    mPosition = saved_pos;
                }

                if (Current().Type ==
                    Lexer::Token::TokenType::OpenBrace) {
                    brace_depth++;
                } else if (Current().Type ==
                           Lexer::Token::TokenType::CloseBrace) {
                    brace_depth--;
                }

                Advance();
            }

            if (brace_depth != 0) {
                Error(
                    "expected '}' to close body of function '" +
                    name + "', but reached end of file"
                );
            }

            func.Body.assign(
                mTokens.begin() + static_cast<std::ptrdiff_t>(body_start_idx),
                mTokens.begin() + static_cast<std::ptrdiff_t>(mPosition)
            );

            return func;
        }

        AST::ASTGlobal ParseGlobal(
            AST::ASTTypeRef type,
            std::string name
        ) {
            AST::ASTGlobal global;

            global.Type = type;
            global.Name = name;

            if (Current().Type == Lexer::Token::TokenType::Assignment) {
                Advance();

                std::vector<Lexer::Token> initializer;
                int paren_count = 0;

                while (Current().Type !=
                       Lexer::Token::TokenType::Semicolon) {
                    if (Current().Type ==
                        Lexer::Token::TokenType::EndOfFile) {
                        Error(
                            "expected ';' after initializer of global '" +
                            name + "', but reached end of file"
                        );
                    }

                    if (Current().Type ==
                        Lexer::Token::TokenType::OpenParen) {
                        paren_count++;
                    } else if (Current().Type ==
                               Lexer::Token::TokenType::CloseParen) {
                        if (paren_count == 0) {
                            Error(
                                "unexpected ')' in initializer of global '" +
                                name + "'"
                            );
                        }
                        paren_count--;
                    }

                    initializer.push_back(Current());
                    Advance();
                }

                if (paren_count > 0) {
                    Error(
                        "expected ')' in initializer of global '" +
                        name + "', but reached ';'"
                    );
                }
                global.Initializer = std::move(initializer);
            }

            Expect(
                Lexer::Token::TokenType::Semicolon,
                "after global declaration '" + name + "'"
            );
            return global;
        }

        AST::ASTType ParseType() {
            AST::ASTType type;

            const bool is_class =
                Current().Type == Lexer::Token::TokenType::KeywordClass;
            const std::string type_keyword =
                is_class ? "class" : "struct";
            // skip class/struct keyword
            Advance();

            type.Name = Expect(
                Lexer::Token::TokenType::Identifier,
                "as the name of " + type_keyword
            ).Value;

            // AngelScript classes may implement one or more interfaces. The
            // compiler does not need to interpret that list; it only needs to
            // retain it while lowering the source to AngelScript.
            if (Current().Type == Lexer::Token::TokenType::Symbol && Current().Value == ":") {
                while (Current().Type != Lexer::Token::TokenType::OpenBrace &&
                       Current().Type != Lexer::Token::TokenType::EndOfFile) {
                    type.BaseTypes.push_back(Current());
                    Advance();
                }
            }
            Expect(
                Lexer::Token::TokenType::OpenBrace,
                "to begin " + type_keyword + " '" + type.Name + "'"
            );

            // parse the body
            std::vector<Lexer::Token> body;
            int brace_depth = 1;

            // [[attributes]] on members are removed from the body and recorded
            // against the name of the member that follows them.
            std::vector<AST::ASTAttribute> pending_attributes;
            std::string pending_member;
            bool awaiting_member = false;
            int angle_depth = 0;         // inside dictionary<K, V>
            bool in_initializer = false; // after '=' on an attributed member
            int nesting = 0;             // (), [] and {} inside that initializer

            while (brace_depth > 0 &&
                   Current().Type !=
                       Lexer::Token::TokenType::EndOfFile) {
                if (brace_depth == 1 && IsAttributeStart()) {
                    auto attributes = ParseAttributes();
                    pending_attributes.insert(
                        pending_attributes.end(),
                        std::make_move_iterator(attributes.begin()),
                        std::make_move_iterator(attributes.end())
                    );
                    awaiting_member = true;
                    continue;
                }

                if (in_initializer) {
                    using TT = Lexer::Token::TokenType;
                    const auto t = Current().Type;

                    if (t == TT::OpenParen || t == TT::OpenBracket || t == TT::OpenBrace) {
                        ++nesting;
                    } else if (t == TT::CloseParen || t == TT::CloseBracket || t == TT::CloseBrace) {
                        --nesting;
                    } else if (nesting == 0 && t == TT::Comma) {
                        Error("attributes cannot be applied to a multi-member declaration");
                    } else if (nesting == 0 && t == TT::Semicolon) {
                        in_initializer = false;
                    }
                }

                if (awaiting_member && brace_depth == 1) {
                    const auto token_type = Current().Type;
                    if (token_type == Lexer::Token::TokenType::OpenParen ||
                        token_type == Lexer::Token::TokenType::Semicolon ||
                        token_type == Lexer::Token::TokenType::Assignment ||
                        token_type == Lexer::Token::TokenType::OpenBrace) {
                        if (pending_member.empty()) {
                            Error("attribute list is not followed by a member declaration");
                        }
                        type.MemberAttributes.push_back({pending_member, std::move(pending_attributes)});
                        pending_attributes.clear();
                        pending_member.clear();
                        awaiting_member = false;
                        angle_depth = 0;
                        nesting = 0;
                        in_initializer = token_type == Lexer::Token::TokenType::Assignment;
                    } else if (IsSymbol("<")) {
                        ++angle_depth;
                    } else if (IsSymbol(">")) {
                        --angle_depth;
                    } else if (token_type == Lexer::Token::TokenType::Comma && angle_depth == 0) {
                        Error("attributes cannot be applied to a multi-member declaration");
                    } else if (token_type == Lexer::Token::TokenType::Identifier) {
                        pending_member = Current().Value;
                    }
                }

                if (Current().Type ==
                    Lexer::Token::TokenType::OpenBrace) {
                    brace_depth++;
                }

                if (Current().Type ==
                    Lexer::Token::TokenType::CloseBrace) {
                    brace_depth--;
                }

                if (brace_depth > 0) {
                    body.push_back(Current());
                }

                Advance();
            }

            if (awaiting_member) {
                Error("attribute list is not followed by a member declaration");
            }

            if (Current().Type ==
                Lexer::Token::TokenType::EndOfFile) {
                Error(
                    "expected '}' to close " + type_keyword +
                    " '" + type.Name + "', but reached end of file"
                );
            }
            type.Body = std::move(body);

            Expect(
                Lexer::Token::TokenType::Semicolon,
                "after " + type_keyword + " '" + type.Name + "'"
            );
            return type;
        }

        AST::ASTTypeRef ParseTypeRef() {
            AST::ASTTypeRef typeref;

            // Check for const.
            if (Current().Type == Lexer::Token::TokenType::KeywordConst) {
                typeref.IsConst = true;
                Advance();
            }

            if (Current().Type == Lexer::Token::TokenType::KeywordAuto) {
                typeref.IsAuto = true;
                Advance();
                return typeref;
            }

            typeref.Name = Expect(
                Lexer::Token::TokenType::Identifier,
                "as a type name"
            ).Value;

            // Parse qualified type names, e.g. CE::Graphics::Vec3.
            while (Current().Type == Lexer::Token::TokenType::ScopeResolution) {
                Advance();

                typeref.Name += "::" + Expect(
                    Lexer::Token::TokenType::Identifier,
                    "as a type name after '" + typeref.Name + "::'"
                ).Value;
            }

            // Parse template arguments, e.g. array<int>.
            if (MatchSymbol("<")) {
                if (IsSymbol(">")) {
                    Error("expected at least one template argument for type '" + typeref.Name + "'");
                }

                while (true) {
                    typeref.TemplateArguments.push_back(ParseTypeRef());

                    if (Match(Lexer::Token::TokenType::Comma)) {
                        continue;
                    }

                    if (MatchSymbol(">")) {
                        break;
                    }

                    Error(
                        "expected ',' or '>' after template argument for type '" +
                        typeref.Name + "'"
                    );
                }
            }

            // Parse type modifiers.
            while (true) {
                if (Current().Type == Lexer::Token::TokenType::Handle) {
                    typeref.IsHandle = true;
                    Advance();
                } else if (Current().Type == Lexer::Token::TokenType::Reference) {
                    typeref.IsReference = true;
                    Advance();
                } else if (Current().Type == Lexer::Token::TokenType::OpenBracket) {
                    typeref.ArrayDepth++;
                    Advance();

                    Expect(
                        Lexer::Token::TokenType::CloseBracket,
                        "to close array type"
                    );
                } else {
                    break;
                }
            }

            return typeref;
        }
        AST::ASTNamespace ParseNamespace() {
            AST::ASTNamespace ns;

            Expect(
                Lexer::Token::TokenType::KeywordNamespace,
                "to begin a namespace declaration"
            );

            ns.Name = Expect(
                Lexer::Token::TokenType::Identifier,
                "as the namespace name"
            ).Value;
            while (Current().Type == Lexer::Token::TokenType::ScopeResolution) {
                Advance();
                ns.Name += "::" + Expect(
                    Lexer::Token::TokenType::Identifier,
                    "as a namespace segment after '::'"
                ).Value;
            }

            Expect(
                Lexer::Token::TokenType::OpenBrace,
                "after namespace '" + ns.Name + "'"
            );

            while (Current().Type !=
                       Lexer::Token::TokenType::CloseBrace &&
                   Current().Type !=
                       Lexer::Token::TokenType::EndOfFile) {
                AST::ASTDeclaration decl = ParseDeclaration();

                decl.NameSpace =
                    decl.NameSpace.empty()
                        ? ns.Name
                        : ns.Name + "::" + decl.NameSpace;

                ns.Declarations.push_back(std::move(decl));
            }

            Expect(
                Lexer::Token::TokenType::CloseBrace,
                "to close namespace '" + ns.Name + "'"
            );
            return ns;
        }

        AST::ASTDeclaration ParseDeclaration() {
            AST::ASTDeclaration decl;

            decl.Attributes = ParseAttributes();
            if (!decl.Attributes.empty()) {
                switch (Current().Type) {
                    case Lexer::Token::TokenType::EndOfFile:
                    case Lexer::Token::TokenType::CloseBrace:
                    case Lexer::Token::TokenType::Semicolon:
                        Error("attribute list must be followed by a declaration");
                    case Lexer::Token::TokenType::KeywordImport:
                    case Lexer::Token::TokenType::KeywordUsing:
                    case Lexer::Token::TokenType::KeywordAssert:
                        Error("attributes cannot be applied to imports, 'using' or 'static_assert'");
                    default:
                        break;
                }
            }

            decl.Exported =
                Match(Lexer::Token::TokenType::KeywordExport);
            decl.Location = Current().Location;

            if (Current().Type ==
                Lexer::Token::TokenType::KeywordNamespace) {
                auto ns =
                    std::make_shared<AST::ASTNamespace>(ParseNamespace());

                decl.Type = AST::ASTDeclaration::Kind::Namespace;
                decl.Name = ns->Name;
                decl.Data = ns;

                return decl;
            }

            if (Current().Type ==
                    Lexer::Token::TokenType::KeywordClass ||
                Current().Type ==
                    Lexer::Token::TokenType::KeywordStruct) {
                auto type = ParseType();

                decl.Type = AST::ASTDeclaration::Kind::Type;
                decl.Name = type.Name;
                decl.Data = std::move(type);

                return decl;
            }

            if (Current().Type ==
                Lexer::Token::TokenType::KeywordImport ||
                Current().Type ==
                    Lexer::Token::TokenType::KeywordUsing) {
                Error("module imports must be at module scope; 'import' and 'using' are not declarations inside a namespace or type");
            }

            if (Current().Type ==
                Lexer::Token::TokenType::EndOfFile) {
                Error("expected declaration, but reached end of file");
            }

            if (Current().Type == Lexer::Token::TokenType::Identifier) {
                const std::string& value = Current().Value;
                if (IsAngelScriptGrammarKeyword(value) && value != "class" && value != "struct" && value != "namespace") {
                    auto raw = ParseRawDeclaration(value);
                    decl.Type = AST::ASTDeclaration::Kind::Raw;
                    decl.Name = value;
                    decl.Data = std::move(raw);
                    return decl;
                }
            }

            if (Current().Type == Lexer::Token::TokenType::Handle ||
                Current().Type == Lexer::Token::TokenType::OpenBrace ||
                Current().Type == Lexer::Token::TokenType::CloseBrace ||
                Current().Type == Lexer::Token::TokenType::Semicolon) {
                auto raw = ParseRawDeclaration("attribute");
                decl.Type = AST::ASTDeclaration::Kind::Raw;
                decl.Name = "attribute";
                decl.Data = std::move(raw);
                return decl;
            }

            AST::ASTTypeRef type = ParseTypeRef();

            std::string name = Expect(
                Lexer::Token::TokenType::Identifier,
                "as the declaration name"
            ).Value;

            if (Current().Type ==
                Lexer::Token::TokenType::OpenParen) {
                auto fn = ParseFunction(type, name);

                decl.Type = AST::ASTDeclaration::Kind::Function;
                decl.Name = name;
                decl.Data = std::move(fn);

                return decl;
            }

            auto global = ParseGlobal(type, name);

            decl.Type = AST::ASTDeclaration::Kind::Global;
            decl.Name = name;
            decl.Data = std::move(global);

            return decl;
        }

        const std::vector<Lexer::Token>& mTokens;
        size_t mPosition = 0;
    };

    AST::ASTModule ParseLexerOutput(std::vector<Lexer::Token> tokens) {
        Parser parser(tokens);
        return parser.Parse();
    }
} // namespace CE::Scripting::Impl::Parser
