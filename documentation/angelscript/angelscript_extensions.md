# CE Scripting Language

CE provides several extensions to its AngelScript-based scripting language. These extensions include a module system, a source preprocessor, and compile-time assertions.

## Implemented Extensions

- **Module system** - Import and export symbols between script files.
- **Preprocessor** - Define macros and conditionally include source code.
- **Compile-time assertions** - Validate constant expressions during semantic analysis using `static_assert`.
- **Attributes** - Attach metadata to declarations with `[[...]]`, with checks defined by the engine.

## Planned Extensions

- **Type aliases** - Introduce alternative names for types. AngelScript technically supports `typedef`, but its functionality is limited to basic types.

# Preprocessor

CE includes a built-in C-style preprocessor that processes script source code before it is passed to the lexer and parser. It supports macros and conditional compilation.

Directives begin with `#` and must appear at the start of a line, apart from optional whitespace or comments. A line ending in `\` continues onto the next line.

## Defining Macros

```angelscript
#define MAX_PLAYERS 16
#define GAME_NAME "My Game"
#define ENABLE_AUDIO

int players = MAX_PLAYERS; // Becomes: int players = 16;
```

A macro without a replacement value expands to nothing, and still counts as defined for conditional compilation.

A later `#define` of the same name replaces the earlier one. Use `#undef` to remove a macro:

```angelscript
#undef MAX_PLAYERS
```

### Function-Like Macros

A macro can take parameters. The `(` must directly follow the name.

```angelscript
#define SQUARE(x) ((x) * (x))
#define OFFSET (10)       // Object-like, because of the space.

int a = SQUARE(1 + 2);    // ((1 + 2) * (1 + 2))
```

As in C, an argument is substituted wherever its parameter appears, so `SQUARE(Next())` calls `Next` twice. Calls may span multiple lines.

### Variadic Macros

Use `...` to accept extra arguments, and `__VA_ARGS__` to insert them.

```angelscript
#define LOG(format, ...) Print(format, ##__VA_ARGS__)

LOG("Ready");              // Print("Ready");
LOG("Score: {}", score);   // Print("Score: {}", score);
```

Placing `##` between a comma and `__VA_ARGS__` removes the comma when there are no extra arguments.

### Stringizing and Token Pasting

`#` turns an argument into a string literal. `##` joins two tokens into one.

```angelscript
#define NAME_OF(x) #x
#define HANDLER(event) On##event

string s = NAME_OF(health);  // "health"
void HANDLER(Spawn)() {}     // void OnSpawn() {}
```

Arguments used directly with `#` or `##` are not macro-expanded first. Use a second macro layer if they need to be.

### Macro Replacement Rules

- Replacement is performed on identifier tokens, not arbitrary substrings. `VALUE` does not affect `VALUE_COUNT`.
- Macros are not replaced inside string literals (including `"""` heredocs), character literals or comments.
- Replacements are rescanned for further macros. A macro does not expand again inside its own expansion.
- A function-like macro name not followed by `(` is left unchanged.
- `__LINE__` expands to the current line number.

## Macro Scope

A `#define` or `#undef` in a script applies only to that file, from that line onward.

Importing a module does **not** import its macros. To share a macro between files, register it from C++ with `AddDefine`.

## Conditional Compilation

CE supports `#if`, `#ifdef`, `#ifndef`, `#elif`, `#elifdef`, `#elifndef`, `#else` and `#endif`. Blocks can be nested, and only one branch of each block is active.

```angelscript
#if defined(DEBUG_BUILD) && MAX_PLAYERS > 8
    // Large debug sessions.
#elifdef DEBUG_BUILD
    // Other debug builds.
#else
    // Default implementation.
#endif
```

### `#if` and `#elif` Expressions

Expressions are integer-only and support:

- Integer literals, simple character literals, `true` and `false`.
- `defined(NAME)` and `defined NAME`.
- Arithmetic, comparison, logical, bitwise and shift operators, `?:` and parentheses.

Macros are expanded before evaluation, and any remaining identifier evaluates to `0`. The `and`, `or` and `not` keywords are not supported here, and neither are floating-point values or strings.

`#if` cannot read `const` variables. Use `static_assert` to check those.

**Note:** `#elif NAME` tests the value of `NAME`, not whether it exists. For example, an empty macro causes an error. Use `#elifdef NAME` or `#elif defined(NAME)` to test existence.

## Diagnostics

`#error` stops preprocessing with a message, and `#warning` logs a message and continues.

```angelscript
#ifndef MAX_PLAYERS
    #error MAX_PLAYERS must be defined
#endif
```

## Preprocessing Errors

Preprocessing fails on, among other things:

- Malformed directives or `#if` expressions.
- Unmatched or unterminated conditional blocks.
- Unknown directives in active code, including `#include` and `#pragma`.
- Wrong macro argument counts, unterminated macro calls or invalid token pasting.
- Unterminated block comments or heredoc strings.
- `#error` in active code.

If preprocessing fails, the module does not proceed to the lexer, parser or semantic analysis.

Comments are replaced with whitespace, and line numbers are preserved for later diagnostics. Column numbers may shift on lines where macros are expanded.

# Compile-Time Assertions

CE supports `static_assert` to validate conditions during semantic analysis.

Assertions are evaluated during compilation rather than at script runtime. If an assertion evaluates to `false`, compilation fails with a semantic error. An optional message can explain the failure.

```angelscript
static_assert(1 + 1 == 2);

static_assert(true, "This condition must hold");
```

## Supported Constant Expressions

The compile-time evaluator supports:

- Integer and floating-point literals.
- Boolean literals: `true` and `false`.
- String literals.
- References to `const` global variables whose values can be evaluated at compile time.
- Arithmetic operators: `+`, `-`, `*`, `/`, `%`.
- Comparison operators: `==`, `!=`, `<`, `<=`, `>`, `>=`.
- Logical operators: `&&`, `||`, `!`.
- Alternative logical keywords: `and`, `or`, `not`.
- Parenthesised expressions.
- Unary numeric operators: `+` and `-`.
- String concatenation using `+`.

Integer arithmetic uses checked 64-bit signed values. Integer overflow, division by zero, and modulo by zero produce semantic errors.

The evaluator detects circular dependencies between constants.

Supported constant types are integers, floating-point numbers, booleans, and strings. Handles, references, arrays, and unsupported types cannot be used as compile-time constants.

Example:

```angelscript
const int MAX_ITEMS = 100;
const int ITEMS_PER_GROUP = 10;

static_assert(MAX_ITEMS > 0);
static_assert(
    MAX_ITEMS % ITEMS_PER_GROUP == 0,
    "MAX_ITEMS must be divisible by ITEMS_PER_GROUP"
);
```

The preprocessor and `static_assert` serve different purposes: the preprocessor modifies or excludes source code before parsing, while `static_assert` evaluates constant expressions during semantic analysis.

# Module System

At its core, a module is a script file on disk.

A **symbol** is a function, global variable, or type declared in a module. Symbols can be exported to make them accessible to other modules.

## Importing

You can import the exported symbols from another module using `import`:

```angelscript
import foo;
```

In this example, `foo` refers to a script module on disk.

CE searches for modules using the following paths:

```text
foo.as
foo/module.as
```

An ordinary import makes a module's exported symbols available to the importing module. These imports are not automatically re-exported to other modules that import it.

To re-export an imported module's symbols, use `export import`:

```angelscript
export import foo::bar;
```

### Importing Individual Symbols

You can use `using` to bring a specific exported symbol into scope:

```angelscript
using foo::symbol;
```

This makes the selected symbol available without bringing every exported symbol from the module into scope.

### Namespaces

Symbols declared inside a namespace retain their namespace when imported. Namespace-qualified names can be used to access these symbols.

## Exporting

To make a symbol available to other modules, declare it with the `export` keyword.

For example, to export a type:

```angelscript
export struct MyType {
};
```

Functions and global variables can also be exported.

Only exported symbols are made available through a module's exports, allowing a module to control which parts of its implementation are accessible to other scripts.

# Attributes

Attributes attach metadata to declarations. The engine can use them to run checks, collect information or warn when something is used.

Every attribute must be registered from C++ before a script can use it. The examples below WILL NOT WORK, the only attribute below that is registed is Deprecated.
For a list of attributes actually in the engine look at [attribute_list.md](attribute_list.md)

## Syntax

Write attributes in double square brackets before a declaration, and before `export` if present.

```angelscript
[[deprecated("Use SpawnEnemy instead")]]
export void Spawn() {}

[[event("start"), deprecated]]
void OnStart() {}
```

Several attributes can share one list, as above, or use separate lists: `[[a]] [[b]]`. Names can be qualified, such as `[[engine::event("start")]]`.

## Where They Can Be Used

Attributes can be applied to functions, global variables, classes, structs, namespaces and class or struct members. Each attribute declares which of these it allows.

```angelscript
struct Player {
    [[range(0, 100)]]
    int health;
};
```

They cannot be applied to `import`, `using`, `static_assert` or other declaration kinds such as enums.

Declare one member per attribute list. In `[[range(0, 100)]] int a, b;`, the attribute applies only to `b`.

## Arguments

Arguments are positional. Parameters with a default value can be omitted from the end, and `[[name]]` is the same as `[[name()]]`.

Each argument is a constant expression, using the same operators as `static_assert`, and can refer to `const` globals:

```angelscript
const int MAX_HEALTH = 100;

[[range(0, MAX_HEALTH * 2)]]
int health;
```

An unqualified constant is looked up in the declaration's namespace first, then in each enclosing namespace.

The supported parameter types are `int`, `float`, `bool` and `string`. An `int` can be passed to a `float` parameter; no other conversions are made.

## Errors

Compilation fails if:

- The attribute is unknown.
- It is not allowed on that kind of declaration.
- It is repeated on one declaration and does not allow multiple uses.
- An argument is missing, empty, of the wrong type or not constant, or there are too many.
