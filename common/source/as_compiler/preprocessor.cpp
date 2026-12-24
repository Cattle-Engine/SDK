#include "ce_common/tracelog.hpp"

#include "ce_common/as_compiler/preprocessor.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <deque>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace CE::Scripting::Impl {
    namespace {
        using Define = Preprocessor::Define;
        using Macros = std::unordered_map<std::string, Define>;

        enum class Kind { Identifier, Number, String, Char, Punct, End };

        struct Token {
            Kind kind = Kind::End;
            std::string text;
            std::string space;             // whitespace/comments before the token
            std::size_t line = 1;
            bool line_start = false;
            std::set<std::string> hidden;  // macros that may not expand this token
        };

        using Tokens = std::vector<Token>;

        [[noreturn]] void Fail(const std::string& message) {
            throw std::runtime_error(message);
        }

        bool IsIdentifierStart(char c) {
            return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
        }

        bool IsIdentifierChar(char c) {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        }

        bool IsDigit(char c) {
            return std::isdigit(static_cast<unsigned char>(c)) != 0;
        }

        bool IsIdentifier(const std::string& str) {
            return !str.empty() && IsIdentifierStart(str[0]) &&
                   std::all_of(str.begin(), str.end(), IsIdentifierChar);
        }

        // Longest first. Includes AngelScript's >>>, **, !is, etc.
        const char* const kPunctuators[] = {
            ">>>=", "<<=", ">>=", ">>>", "...", "**=", "##", "::", "++", "--",
            "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "^^", "+=", "-=",
            "*=", "/=", "%=", "&=", "|=", "^=", "**", "->"
        };

        // Always ends with one End token, which holds any trailing whitespace.
        Tokens Lex(const std::string& src) {
            Tokens tokens;
            Token token;
            std::size_t line = 1;
            bool line_start = true;
            std::size_t i = 0;
            const std::size_t size = src.size();

            auto at = [&](std::size_t n) { return n < size ? src[n] : '\0'; };

            while (i < size) {
                const char c = src[i];

                if (c == '\n') {
                    token.space += c;
                    ++line;
                    line_start = true;
                    ++i;
                } else if (std::isspace(static_cast<unsigned char>(c))) {
                    token.space += c;
                    ++i;
                } else if (c == '\\' && (at(i + 1) == '\n' ||
                           (at(i + 1) == '\r' && at(i + 2) == '\n'))) {
                    // Line continuation: keep the newline, but stay on the same logical line.
                    i += at(i + 1) == '\r' ? 3 : 2;
                    token.space += '\n';
                    ++line;
                } else if (c == '/' && at(i + 1) == '/') {
                    while (i < size && src[i] != '\n') {
                        ++i;
                    }
                } else if (c == '/' && at(i + 1) == '*') {
                    const std::size_t close = src.find("*/", i + 2);
                    if (close == std::string::npos) {
                        Fail("Unterminated block comment");
                    }
                    // Blank the comment out so columns and line numbers survive.
                    for (; i < close + 2; ++i) {
                        token.space += src[i] == '\n' ? '\n' : ' ';
                        line += src[i] == '\n';
                    }
                } else {
                    const std::size_t start = i;

                    if (IsIdentifierStart(c)) {
                        token.kind = Kind::Identifier;
                        while (IsIdentifierChar(at(i))) ++i;
                    } else if (IsDigit(c) || (c == '.' && IsDigit(at(i + 1)))) {
                        token.kind = Kind::Number;
                        ++i;
                        while (i < size) {
                            const char n = src[i];
                            const char prev = static_cast<char>(std::tolower(static_cast<unsigned char>(src[i - 1])));
                            const bool hex = at(start + 1) == 'x' || at(start + 1) == 'X';
                            if (IsIdentifierChar(n) || n == '.' ||
                                ((n == '+' || n == '-') && (prev == 'p' || (prev == 'e' && !hex))) ||
                                (n == '\'' && IsIdentifierChar(at(i + 1)))) {
                                ++i;
                            } else {
                                break;
                            }
                        }
                    } else if (src.compare(i, 3, "\"\"\"") == 0) {
                        // AngelScript heredoc string
                        token.kind = Kind::String;
                        const std::size_t close = src.find("\"\"\"", i + 3);
                        if (close == std::string::npos) {
                            Fail("Unterminated heredoc string");
                        }
                        i = close + 3;
                    } else if (c == '"' || c == '\'') {
                        token.kind = c == '"' ? Kind::String : Kind::Char;
                        ++i;
                        // An unterminated literal ends at the newline; the compiler reports it.
                        while (i < size && src[i] != c && src[i] != '\n') {
                            i += (src[i] == '\\' && i + 1 < size) ? 2 : 1;
                        }
                        if (at(i) == c) ++i;
                    } else {
                        token.kind = Kind::Punct;
                        std::size_t length = 1;
                        for (const char* punct : kPunctuators) {
                            const std::string p = punct;
                            if (src.compare(i, p.size(), p) == 0) {
                                length = p.size();
                                break;
                            }
                        }
                        i += length;
                    }

                    token.text = src.substr(start, i - start);
                    token.line = line;
                    token.line_start = line_start;
                    line += std::count(token.text.begin(), token.text.end(), '\n');
                    line_start = false;
                    tokens.push_back(std::move(token));
                    token = Token{};
                }
            }

            token.line = line;
            token.line_start = true;
            tokens.push_back(std::move(token));
            return tokens;
        }

        std::string Newlines(const std::string& space) {
            return std::string(std::count(space.begin(), space.end(), '\n'), '\n');
        }

        // Joins tokens as macro text: any run of whitespace becomes one space.
        std::string Spell(const Tokens& tokens) {
            std::string result;
            for (const auto& token : tokens) {
                if (!result.empty() && !token.space.empty()) result += ' ';
                result += token.text;
            }
            return result;
        }

        // ---------------------------------------------------------------- macros

        Tokens Expand(std::deque<Token> input, const Macros& macros, std::string* trailing);

        Token Stringize(const Tokens& arg) {
            Token result;
            result.kind = Kind::String;
            result.text = "\"";
            for (std::size_t i = 0; i < arg.size(); ++i) {
                if (i > 0 && !arg[i].space.empty()) result.text += ' ';
                const bool literal = arg[i].kind == Kind::String || arg[i].kind == Kind::Char;
                for (char c : arg[i].text) {
                    if (literal && (c == '"' || c == '\\')) result.text += '\\';
                    result.text += c;
                }
            }
            result.text += '"';
            return result;
        }

        void Paste(Tokens& left, const Tokens& right) {
            if (right.empty()) return;
            if (left.empty()) {
                left = right;
                return;
            }

            const Tokens joined = Lex(left.back().text + right.front().text);
            if (joined.size() != 2) {
                Fail("'##' does not form a valid token: " + left.back().text + right.front().text);
            }

            left.back().kind = joined[0].kind;
            left.back().text = joined[0].text;
            left.insert(left.end(), right.begin() + 1, right.end());
        }

        Tokens Substitute(
            const Define& macro,
            const std::vector<Tokens>& args,
            const Macros& macros
        ) {
            Tokens body = Lex(macro.data);
            body.pop_back();

            auto param_index = [&](std::size_t i) -> int {
                if (!macro.function_like || i >= body.size()) return -1;
                const auto found = std::find(macro.params.begin(), macro.params.end(), body[i].text);
                return found == macro.params.end()
                    ? -1
                    : static_cast<int>(found - macro.params.begin());
            };

            // Reads one operand starting at i and advances i past it.
            auto operand = [&](std::size_t& i, bool raw) -> Tokens {
                const Token& token = body[i];
                Tokens result;

                if (macro.function_like && token.text == "#") {
                    const int index = param_index(i + 1);
                    if (index < 0) Fail("'#' is not followed by a parameter in " + macro.name);
                    result = {Stringize(args[index])};
                    i += 2;
                } else if (const int index = param_index(i); index >= 0) {
                    result = raw
                        ? args[index]
                        : Expand({args[index].begin(), args[index].end()}, macros, nullptr);
                    ++i;
                } else {
                    result = {token};
                    ++i;
                }

                if (!result.empty()) result.front().space = token.space.empty() ? "" : " ";
                return result;
            };

            Tokens result;

            for (std::size_t i = 0; i < body.size();) {
                if (body[i].text == "##") Fail("'##' cannot start a macro body: " + macro.name);

                const std::size_t after = i + (macro.function_like && body[i].text == "#" ? 2 : 1);
                const bool pasted = after < body.size() && body[after].text == "##";
                Tokens chain = operand(i, pasted);

                while (i < body.size() && body[i].text == "##") {
                    if (++i >= body.size()) Fail("'##' cannot end a macro body: " + macro.name);

                    const bool is_va = macro.variadic && body[i].text == "__VA_ARGS__";
                    const Tokens right = operand(i, true);

                    // GNU/MSVC extension: ", ##__VA_ARGS__" drops the comma when empty.
                    if (is_va && !chain.empty() && chain.back().text == ",") {
                        if (right.empty()) chain.pop_back();
                        else chain.insert(chain.end(), right.begin(), right.end());
                    } else {
                        Paste(chain, right);
                    }
                }

                result.insert(result.end(), chain.begin(), chain.end());
            }

            return result;
        }

        // `input.front()` is "(". Consumes through the matching ")".
        std::vector<Tokens> ReadArguments(
            std::deque<Token>& input,
            const Define& macro,
            std::string& newlines,
            Token& close
        ) {
            std::vector<Tokens> args(1);
            int depth = 0;

            while (true) {
                if (input.empty()) Fail("Unterminated call to macro " + macro.name);

                Token token = std::move(input.front());
                input.pop_front();
                newlines += Newlines(token.space);
                if (!token.space.empty()) token.space = " ";

                if (token.text == "(") {
                    if (++depth == 1) continue;
                } else if (token.text == ")") {
                    if (--depth == 0) {
                        close = std::move(token);
                        break;
                    }
                } else if (token.text == "," && depth == 1 &&
                           !(macro.variadic && args.size() == macro.params.size())) {
                    args.emplace_back();
                    continue;
                }

                args.back().push_back(std::move(token));
            }

            if (macro.params.empty() && args.size() == 1 && args[0].empty()) args.clear();
            if (macro.variadic && args.size() + 1 == macro.params.size()) args.emplace_back();

            if (args.size() != macro.params.size()) {
                Fail("Wrong number of arguments for macro " + macro.name);
            }

            return args;
        }

        Tokens Expand(std::deque<Token> input, const Macros& macros, std::string* trailing) {
            Tokens output;
            std::size_t budget = 1000000; // guards against exponential expansion

            auto carry = [&](const std::string& space) {
                if (!input.empty()) input.front().space.insert(0, space);
                else if (trailing) *trailing += space;
            };

            while (!input.empty()) {
                if (--budget == 0) Fail("Macro expansion is too large");

                Token token = std::move(input.front());
                input.pop_front();

                if (token.kind != Kind::Identifier || token.hidden.count(token.text)) {
                    output.push_back(std::move(token));
                    continue;
                }

                if (token.text == "__LINE__") {
                    token.kind = Kind::Number;
                    token.text = std::to_string(token.line);
                    output.push_back(std::move(token));
                    continue;
                }

                const auto found = macros.find(token.text);
                if (found == macros.end() ||
                    (found->second.function_like &&
                     (input.empty() || input.front().text != "("))) {
                    output.push_back(std::move(token));
                    continue;
                }

                const Define& macro = found->second;
                std::set<std::string> hidden = token.hidden;
                std::vector<Tokens> args;
                std::string newlines;

                if (macro.function_like) {
                    Token close;
                    args = ReadArguments(input, macro, newlines, close);

                    hidden.clear();
                    std::set_intersection(
                        token.hidden.begin(), token.hidden.end(),
                        close.hidden.begin(), close.hidden.end(),
                        std::inserter(hidden, hidden.begin()));
                }
                hidden.insert(macro.name);

                Tokens replacement = Substitute(macro, args, macros);
                for (auto& t : replacement) {
                    t.hidden.insert(hidden.begin(), hidden.end());
                    t.line = token.line;
                }

                carry(newlines); // keep line numbers for multi-line calls

                if (replacement.empty()) {
                    carry(token.space);
                } else {
                    replacement.front().space = token.space;
                    input.insert(input.begin(), replacement.begin(), replacement.end());
                }
            }

            return output;
        }

        // Would writing b directly after a change how they tokenize?
        bool Glues(const Token& a, const Token& b) {
            const Tokens joined = a.text.empty() || b.text.empty()
                ? Tokens{} : Lex(a.text + ((a.text == "/" && (b.text[0] == '/' || b.text[0] == '*')) ? " " : "") + b.text);
            return !joined.empty() && (joined.size() != 3 || joined[0].text != a.text);
        }

        void Emit(const Tokens& tokens, std::string& out) {
            Token previous;
            for (const auto& token : tokens) {
                out += token.space;
                if (token.space.empty() && (!token.hidden.empty() || !previous.hidden.empty()) &&
                    Glues(previous, token)) {
                    out += ' ';
                }
                out += token.text;
                previous = token;
            }
        }

        // ------------------------------------------------------- #if expressions

        struct Value {
            std::uint64_t bits = 0;
            bool is_unsigned = false;

            std::int64_t Signed() const { return static_cast<std::int64_t>(bits); }
        };

        class Expression {
        public:
            explicit Expression(const Tokens& tokens) : mTokens(tokens) {}

            bool Evaluate() {
                const Value value = Ternary(true);
                if (mPosition != mTokens.size()) Fail("Unexpected '" + Peek() + "' in #if");
                return value.bits != 0;
            }

        private:
            std::string Peek() const {
                return mPosition < mTokens.size() ? mTokens[mPosition].text : "";
            }

            bool Accept(const std::string& text) {
                if (Peek() != text) return false;
                ++mPosition;
                return true;
            }

            static int Precedence(const std::string& op) {
                if (op == "||") return 1;
                if (op == "&&") return 2;
                if (op == "|") return 3;
                if (op == "^") return 4;
                if (op == "&") return 5;
                if (op == "==" || op == "!=") return 6;
                if (op == "<" || op == ">" || op == "<=" || op == ">=") return 7;
                if (op == "<<" || op == ">>") return 8;
                if (op == "+" || op == "-") return 9;
                if (op == "*" || op == "/" || op == "%") return 10;
                return 0;
            }

            // `live` is false in unevaluated branches, so 0 && 1/0 is not an error.
            Value Ternary(bool live) {
                const Value condition = Binary(1, live);
                if (!Accept("?")) return condition;

                const Value a = Ternary(live && condition.bits);
                if (!Accept(":")) Fail("Expected ':' in #if");
                const Value b = Ternary(live && !condition.bits);

                Value result = condition.bits ? a : b;
                result.is_unsigned = a.is_unsigned || b.is_unsigned;
                return result;
            }

            Value Binary(int minimum, bool live) {
                Value left = Unary(live);

                while (true) {
                    const std::string op = Peek();
                    const int precedence = Precedence(op);
                    if (precedence < minimum) return left;
                    ++mPosition;

                    const bool right_live = live &&
                        !(op == "&&" && !left.bits) && !(op == "||" && left.bits);
                    left = Apply(op, left, Binary(precedence + 1, right_live), live);
                }
            }

            static Value Apply(const std::string& op, Value a, Value b, bool live) {
                const bool u = a.is_unsigned || b.is_unsigned;
                const auto x = a.bits, y = b.bits;
                auto boolean = [](bool v) { return Value{v, false}; };
                auto less = [u](Value l, Value r) {
                    return u ? l.bits < r.bits : l.Signed() < r.Signed();
                };

                if (op == "||") return boolean(x || y);
                if (op == "&&") return boolean(x && y);
                if (op == "==") return boolean(x == y);
                if (op == "!=") return boolean(x != y);
                if (op == "<") return boolean(less(a, b));
                if (op == ">") return boolean(less(b, a));
                if (op == "<=") return boolean(!less(b, a));
                if (op == ">=") return boolean(!less(a, b));
                if (op == "|") return {x | y, u};
                if (op == "^") return {x ^ y, u};
                if (op == "&") return {x & y, u};
                if (op == "+") return {x + y, u};
                if (op == "-") return {x - y, u};
                if (op == "*") return {x * y, u};
                if (op == "<<") return {x << (y & 63), a.is_unsigned};
                if (op == ">>") {
                    if (a.is_unsigned) return {x >> (y & 63), true};
                    return {static_cast<std::uint64_t>(a.Signed() >> (y & 63)), false};
                }

                if (y == 0) {
                    if (live) Fail("Division by zero in #if");
                    return {0, u};
                }
                if (u) return {op == "/" ? x / y : x % y, true};
                if (b.Signed() == -1) return {op == "/" ? 0 - x : 0, false};
                return {static_cast<std::uint64_t>(
                    op == "/" ? a.Signed() / b.Signed() : a.Signed() % b.Signed()), false};
            }

            Value Unary(bool live) {
                if (mPosition >= mTokens.size()) Fail("Incomplete #if expression");

                if (Accept("+")) return Unary(live);
                if (Accept("-")) { Value v = Unary(live); v.bits = 0 - v.bits; return v; }
                if (Accept("~")) { Value v = Unary(live); v.bits = ~v.bits; return v; }
                if (Accept("!")) return {!Unary(live).bits, false};

                if (Accept("(")) {
                    const Value v = Ternary(live);
                    if (!Accept(")")) Fail("Expected ')' in #if");
                    return v;
                }

                const Token& token = mTokens[mPosition++];
                if (token.kind == Kind::Identifier) return {token.text == "true", false};
                if (token.kind == Kind::Number) return Integer(token.text);
                if (token.kind == Kind::Char) return Character(token.text);
                Fail("Unexpected '" + token.text + "' in #if");
            }

            static Value Integer(std::string text) {
                text.erase(std::remove(text.begin(), text.end(), '\''), text.end());

                bool is_unsigned = false;
                while (!text.empty() && std::string("uUlL").find(text.back()) != std::string::npos) {
                    is_unsigned |= text.back() == 'u' || text.back() == 'U';
                    text.pop_back();
                }

                int base = 10;
                std::size_t skip = 0;
                if (text.size() > 1 && text[0] == '0') {
                    const char prefix = static_cast<char>(std::tolower(static_cast<unsigned char>(text[1])));
                    base = prefix == 'x' ? 16 : prefix == 'b' ? 2 : 8;
                    skip = base == 8 ? 1 : 2;
                }

                try {
                    std::size_t used = 0;
                    const std::string digits = text.substr(skip);
                    const std::uint64_t bits = std::stoull(digits, &used, base);
                    if (used == digits.size()) {
                        return {bits, is_unsigned || bits > static_cast<std::uint64_t>(INT64_MAX)};
                    }
                } catch (const std::logic_error&) {
                }
                Fail("Invalid integer in #if: " + text);
            }

            static Value Character(const std::string& text) {
                if (text.size() == 3) return {static_cast<unsigned char>(text[1]), false};
                if (text.size() == 4 && text[1] == '\\') {
                    const std::string names = "ntr0\\'\"";
                    const char values[] = {'\n', '\t', '\r', '\0', '\\', '\'', '"'};
                    const auto index = names.find(text[2]);
                    if (index != std::string::npos) return {static_cast<unsigned char>(values[index]), false};
                }
                Fail("Unsupported character constant in #if: " + text);
            }

            const Tokens& mTokens;
            std::size_t mPosition = 0;
        };

        bool EvaluateCondition(const Tokens& line, const Macros& macros) {
            // Resolve defined(X) before macro expansion.
            std::deque<Token> input;

            for (std::size_t i = 0; i < line.size(); ++i) {
                if (line[i].text != "defined") {
                    input.push_back(line[i]);
                    continue;
                }

                Token result = line[i];
                const bool parens = i + 1 < line.size() && line[i + 1].text == "(";
                i += parens ? 2 : 1;

                if (i >= line.size() || line[i].kind != Kind::Identifier ||
                    (parens && (i + 1 >= line.size() || line[i + 1].text != ")"))) {
                    Fail("Invalid use of defined");
                }

                const bool known = macros.count(line[i].text) || line[i].text == "__LINE__";
                result.kind = Kind::Number;
                result.text = known ? "1" : "0";
                input.push_back(std::move(result));
                i += parens ? 1 : 0;
            }

            const Tokens expanded = Expand(std::move(input), macros, nullptr);
            return Expression(expanded).Evaluate();
        }

        // ------------------------------------------------------------ directives

        Define ParseDefine(const Tokens& args) {
            if (args.empty() || args[0].kind != Kind::Identifier || args[0].text == "defined") {
                Fail("Invalid #define directive");
            }

            Define macro{args[0].text, ""};
            std::size_t i = 1;

            // "(" must touch the name: #define A (x) is object-like.
            if (i < args.size() && args[i].text == "(" && args[i].space.empty()) {
                macro.function_like = true;
                ++i;
                auto text = [&](std::size_t n) { return n < args.size() ? args[n].text : std::string(); };

                while (text(i) != ")") {
                    if (text(i) == "...") {
                        macro.variadic = true;
                        macro.params.push_back("__VA_ARGS__");
                    } else if (IsIdentifier(text(i))) {
                        macro.params.push_back(text(i));
                    } else {
                        Fail("Invalid parameter list for macro " + macro.name);
                    }

                    ++i;
                    if (text(i) == "," && !macro.variadic) ++i;
                    else if (text(i) != ")") Fail("Invalid parameter list for macro " + macro.name);
                }
                ++i;
            }

            macro.data = Spell(Tokens(args.begin() + std::min(i, args.size()), args.end()));
            return macro;
        }

        struct Conditional {
            bool parent_active;
            bool branch_taken;
            bool active;
            bool seen_else = false;
        };

        std::string Run(const std::string& in, Macros macros) {
            const Tokens tokens = Lex(in);

            std::string out;
            std::vector<Conditional> conditions;
            std::deque<Token> pending; // active code waiting for expansion
            std::string skipped;       // newlines from directives and inactive code

            auto flush = [&]() {
                std::string trailing;
                const Tokens expanded = Expand(std::move(pending), macros, &trailing);
                pending.clear();
                Emit(expanded, out);
                out += trailing;
            };

            auto is_active = [&]() { return conditions.empty() || conditions.back().active; };

            for (std::size_t i = 0; i < tokens.size();) {
                const Token& token = tokens[i];

                if (token.kind == Kind::End) {
                    flush();
                    out += is_active() ? token.space : Newlines(token.space);
                    break;
                }

                if (!(token.line_start && token.text == "#")) {
                    if (is_active()) {
                        pending.push_back(token);
                    } else {
                        skipped += Newlines(token.space + token.text);
                    }
                    ++i;
                    continue;
                }

                // A directive runs to the next token that starts a logical line.
                std::size_t end = i + 1;
                while (!tokens[end].line_start) ++end;

                flush();
                out += skipped + Newlines(token.space);
                skipped.clear();
                for (std::size_t n = i + 1; n < end; ++n) out += Newlines(tokens[n].space);

                const std::string directive = i + 1 < end ? tokens[i + 1].text : "";
                const Tokens args(tokens.begin() + std::min(i + 2, end), tokens.begin() + end);
                const std::size_t line = token.line;
                i = end;

                auto fail = [&](const std::string& message) {
                    Fail("Line " + std::to_string(line) + ": " + message);
                };

                auto defined_name = [&]() {
                    if (args.size() != 1 || args[0].kind != Kind::Identifier) {
                        fail("#" + directive + " expects one identifier");
                    }
                    return macros.count(args[0].text) != 0;
                };

                if (directive == "if" || directive == "ifdef" || directive == "ifndef") {
                    const bool parent = is_active();
                    bool matches = false;
                    if (parent) {
                        if (directive == "if") matches = EvaluateCondition(args, macros);
                        else matches = defined_name() == (directive == "ifdef");
                    }
                    conditions.push_back({parent, matches, matches});
                } else if (directive == "elif" || directive == "elifdef" || directive == "elifndef") {
                    if (conditions.empty() || conditions.back().seen_else) fail("Unexpected #" + directive);
                    Conditional& condition = conditions.back();
                    bool matches = false;
                    if (condition.parent_active && !condition.branch_taken) {
                        if (directive == "elif") matches = EvaluateCondition(args, macros);
                        else matches = defined_name() == (directive == "elifdef");
                    }
                    condition.active = matches;
                    condition.branch_taken |= matches;
                } else if (directive == "else") {
                    if (conditions.empty() || conditions.back().seen_else || !args.empty()) {
                        fail("Invalid, duplicate or unmatched #else");
                    }
                    Conditional& condition = conditions.back();
                    condition.active = condition.parent_active && !condition.branch_taken;
                    condition.branch_taken = true;
                    condition.seen_else = true;
                } else if (directive == "endif") {
                    if (conditions.empty() || !args.empty()) fail("Invalid or unmatched #endif");
                    conditions.pop_back();
                } else if (!is_active() || directive.empty()) {
                    // Skipped block, or the null directive "#".
                } else if (directive == "define") {
                    Define macro = ParseDefine(args);
                    macros[macro.name] = macro; // redefinition is permitted
                } else if (directive == "undef") {
                    defined_name();
                    macros.erase(args[0].text);
                } else if (directive == "error") {
                    fail("#error " + Spell(args));
                } else if (directive == "warning") {
                    CE_LOG(
                        CECommon::LogLevel::Warn,
                        "[ASPreprocessor] Line {}: #warning {}",
                        line,
                        Spell(args)
                    );
                } else {
                    fail("Unknown directive #" + directive);
                }
            }

            if (!conditions.empty()) Fail("Unterminated conditional directive");

            return out;
        }
    }

    bool Preprocessor::AddDefine(Define define_to_add) {
        if (!IsIdentifier(define_to_add.name)) {
            CE_LOG(
                CECommon::LogLevel::Error,
                "[ASPreprocessor] Invalid define name '{}'",
                define_to_add.name
            );
            return false;
        }

        for (const auto& define : mDefines) {
            if (define.name == define_to_add.name) {
                CE_LOG(
                    CECommon::LogLevel::Error,
                    "[ASPreprocessor] Define {} already exists",
                    define.name
                );
                return false;
            }
        }

        mDefines.push_back(std::move(define_to_add));
        return true;
    }

    bool Preprocessor::RemoveDefine(const std::string& name) {
        for (std::size_t i = 0; i < mDefines.size(); ++i) {
            if (name == mDefines[i].name) {
                mDefines.erase(mDefines.begin() + i);
                return true;
            }
        }

        CE_LOG(
            CECommon::LogLevel::Error,
            "[ASPreprocessor] Could not find define {}",
            name
        );
        return false;
    }

    bool Preprocessor::Process(const std::string& in, std::string& out) {
        out.clear();

        Macros macros;
        for (const auto& define : mDefines) {
            macros[define.name] = define;
        }

        try {
            out = Run(in, std::move(macros));
            return true;
        } catch (const std::runtime_error& error) {
            CE_LOG(
                CECommon::LogLevel::Error,
                "[ASPreprocessor] {}",
                error.what()
            );
            return false;
        }
    }
}