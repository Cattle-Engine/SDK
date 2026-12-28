# Takes a yaml file and generates a C++ binding for angelscript
from __future__ import annotations

import argparse
import os
import re
from dataclasses import dataclass, field
from enum import Enum
from pathlib import Path
from typing import Any, Final
import json

import yaml

import as_binding_gen
import generator


CLASS_NAME: Final = generator.generate_symbol_name()


@dataclass
class ASProperty:
    type: str
    cpp_member: str
    as_member: str


@dataclass
class ASConstructor:
    signature: str
    cpp_function: str


@dataclass
class ASBindableCallable:
    cpp_function: str = ""
    inline_body: str = ""
    generated_name: str = ""
    calling_convention: str = ""
    # When true (Generic calling convention only), the callable is already an
    # `void f(asIScriptGeneric*)` function and is NOT passed through WRAP_FN & co.
    no_wrapper: bool = False


@dataclass
class ASBehaviour(ASBindableCallable):
    type: str = ""
    cpp_function: str = ""
    signature: str = ""
    cpp_signature: str = ""
    calling_convention: str = "CDecl"


@dataclass
class ASMethod(ASBindableCallable):
    name: str = ""
    return_type: str = ""
    signature: str = ""
    is_const: bool = False
    cpp_signature: str = ""
    cpp_return_type: str = ""
    calling_convention: str = "ThisCall"


@dataclass
class ASOperator(ASBindableCallable):
    operator: str = ""
    return_type: str = ""
    signature: str = ""
    cpp_signature: str = ""
    cpp_return_type: str = ""
    calling_convention: str = "CDeclObjFirst"
    is_const: bool = True

@dataclass
class ASType:
    name: str
    registration_priority: int = 0 
    cpp_type: str = ""
    namespace: str = ""
    after_register: str = ""
    flags: list[str] = field(default_factory=list)
    properties: list[ASProperty] = field(default_factory=list)
    constructors: list[ASConstructor] = field(default_factory=list)
    behaviours: list[ASBehaviour] = field(default_factory=list)
    methods: list[ASMethod] = field(default_factory=list)
    operators: list[ASOperator] = field(default_factory=list)


@dataclass
class ASFunction(ASBindableCallable):
    name: str = ""
    return_type: str = ""
    signature: str = ""
    cpp_signature: str = ""
    cpp_return_type: str = ""
    namespace: str = ""
    calling_convention: str = "CDecl"


@dataclass
class ASEnum:
    name: str
    cpp_type: str
    values: list[str]
    namespace: str = ""


@dataclass
class ASConstant:
    name: str
    type: str
    value: Any
    cpp_type: str = ""
    namespace: str = ""


@dataclass
class ASTypeAlias:
    type: str
    alias: str
    namespace: str = ""


@dataclass
class ASDeclaration:
    name: str
    namespace: str = ""

@dataclass
class ASInterface:
    name: str
    methods: list[str] = field(default_factory=list)
    namespace: str = ""


@dataclass
class ASClassFunction(ASBindableCallable):
    name: str = ""
    return_type: str = ""
    cpp_return_type: str = ""
    signature: str = ""
    cpp_signature: str = "" # used for the actual function
    cpp_class: str = ""
    cpp_method: str = ""
    as_namespace: str = ""
    calling_convention: str = "ThisCallAsGlobal"


@dataclass
class ASBindingFile:
    required_cpp_headers: list[str]
    namespace: str
    registration_priority: int = 0
    types: list[ASType] = field(default_factory=list)
    functions: list[ASFunction] = field(default_factory=list)
    enums: list[ASEnum] = field(default_factory=list)
    constants: list[ASConstant] = field(default_factory=list)
    aliases: list[ASTypeAlias] = field(default_factory=list)
    declarations: list[ASDeclaration] = field(default_factory=list)
    interfaces: list[ASInterface] = field(default_factory=list)
    class_functions: list[ASClassFunction] = field(default_factory=list)


class LogLevel(Enum):
    Debug = 1
    Info = 2
    Warn = 3
    Fatal = 4


def _maybe_get(data: dict[str, Any], *keys: str, default: Any = None) -> Any:
    for key in keys:
        if key in data:
            return data[key]
    return default


def _no_wrapper(
    data: dict[str, Any],
    calling_convention: str,
    type_default: bool = False,
) -> bool:
    if "NoWrapper" in data:
        return bool(data["NoWrapper"])
    return bool(type_default and calling_convention == "Generic")


def parse_as_property(data: dict[str, Any]) -> ASProperty:
    return ASProperty(
        type=data["Type"],
        cpp_member=data["CppMember"],
        as_member=data["ASMember"],
    )


def parse_as_constructor(data: dict[str, Any]) -> ASConstructor:
    return ASConstructor(
        signature=data.get("Signature", ""),
        cpp_function=data["CppFunction"],
    )


def parse_as_behaviour(data: dict[str, Any], type_no_wrapper: bool = False) -> ASBehaviour:
    cc = data.get("CallingConvention", "CDecl")
    return ASBehaviour(
        type=data["Type"],
        cpp_function=data.get("CppFunction", ""),
        signature=data.get("Signature", ""),
        cpp_signature=data.get("CppSignature", ""),
        inline_body=data.get("Body", ""),
        calling_convention=cc,
        no_wrapper=_no_wrapper(data, cc, type_no_wrapper),
    )

def parse_as_method(data: dict[str, Any], type_no_wrapper: bool = False) -> ASMethod:
    cc = data.get("CallingConvention", "ThisCall")
    return ASMethod(
        name=data["Name"],
        return_type=data["ReturnType"],
        signature=data.get("Signature", ""),
        cpp_signature=data.get("CppSignature", ""),
        cpp_return_type=data.get("CppReturnType", data.get("ReturnType", "")),
        cpp_function=data.get("CppFunction", data.get("Signature", "")),
        inline_body=data.get("Body", ""),
        is_const=data.get("IsConst", False),
        calling_convention=cc,
        no_wrapper=_no_wrapper(data, cc, type_no_wrapper),
    )


def parse_as_operator(data: dict[str, Any], type_no_wrapper: bool = False) -> ASOperator:
    cc = data.get("CallingConvention", "CDeclObjFirst")
    return ASOperator(
        operator=data["Operator"],
        return_type=data["ReturnType"],
        signature=data.get("Signature", ""),
        cpp_signature=data.get("CppSignature", ""),
        cpp_return_type=data.get("CppReturnType", data.get("ReturnType", "")),
        cpp_function=data.get("CppFunction", ""),
        inline_body=data.get("Body", ""),
        calling_convention=cc,
        is_const=data.get("IsConst", True),
        no_wrapper=_no_wrapper(data, cc, type_no_wrapper),
    )


def parse_as_type(data: dict[str, Any], default_namespace: str = "") -> ASType:
    type_nw = bool(data.get("NoWrapper", False))
    return ASType(
        name=data["Name"],
        cpp_type=data["CppType"],
        namespace=data.get("Namespace", default_namespace),
        after_register=data.get("AfterRegister", ""),
        flags=list(_maybe_get(data, "Flags", "ASFlags", default=[])),
        properties=[parse_as_property(x) for x in data.get("Properties", [])],
        constructors=[parse_as_constructor(x) for x in data.get("Constructors", [])],
        behaviours=[parse_as_behaviour(x, type_nw) for x in data.get("Behaviours", [])],
        methods=[parse_as_method(x, type_nw) for x in data.get("Methods", [])],
        operators=[parse_as_operator(x, type_nw) for x in data.get("Operators", [])],
    )


def parse_binding_file(data: dict[str, Any]) -> ASBindingFile:
    default_namespace = data.get("ASNamespace", "")

    return ASBindingFile(
        required_cpp_headers=data.get("RequiredCppHeaders", []),
        registration_priority=data.get("RegistrationPriority", 0),
        namespace=default_namespace,
        types=[parse_as_type(x, default_namespace) for x in data.get("ASTypes", [])],
        functions=[
            ASFunction(
                name=x["Name"],
                namespace=x.get("Namespace", default_namespace),
                return_type=x["ReturnType"],
                signature=x.get("Signature", ""),
                cpp_signature=x.get("CppSignature", ""),
                cpp_return_type=x.get("CppReturnType", x.get("ReturnType", "")),
                cpp_function=x.get("CppFunction", ""),
                inline_body=x.get("Body", ""),
                generated_name=x.get("GeneratedName", ""),
                calling_convention=x.get("CallingConvention", "CDecl"),
                no_wrapper=bool(x.get("NoWrapper", False)),
            )
            for x in data.get("ASFunctions", [])
        ],
        enums=[
            ASEnum(
                name=x["Name"],
                cpp_type=x.get("CppType", ""),
                values=x.get("Values", []),
                namespace=x.get("Namespace", default_namespace),
            )
            for x in data.get("ASEnums", [])
        ],
        constants=[
            ASConstant(
                name=x["Name"],
                type=x["Type"],
                value=x["Value"],
                cpp_type=x.get("CppType", ""),
                namespace=x.get("Namespace", default_namespace),
            )
            for x in data.get("ASConstants", [])
        ],
        aliases=[
            ASTypeAlias(
                type=x["Target"],
                alias=x["Name"],
                namespace=x.get("Namespace", default_namespace),
            )
            for x in data.get("ASTypeAliases", [])
        ],
        declarations=[
            ASDeclaration(
                name=x["Name"],
                namespace=x.get("Namespace", default_namespace),
            )
            for x in data.get("ASDeclarations", [])
        ],
        interfaces=[
            ASInterface(
                name=x["Name"],
                methods=list(x.get("Methods", [])),
                namespace=x.get("Namespace", default_namespace),
            )
            for x in data.get("ASInterfaces", [])
        ],
        class_functions=[
            ASClassFunction(
                name=x["Name"],
                return_type=x["ReturnType"],
                signature=x.get("Signature", ""),
                cpp_return_type=x.get("CppReturnType", x.get("ReturnType", "")),
                cpp_class=x.get("Class", ""),
                cpp_method=x.get("CppMethod", ""),
                inline_body=x.get("Function", x.get("Body", "")),
                generated_name=x.get("GeneratedName", ""),
                cpp_signature=x.get("CppSignature", ""),
                as_namespace=x.get("Namespace", default_namespace),
                calling_convention=x.get(
                    "CallingConvention",
                    "ThisCallAsGlobal"
                ),
                no_wrapper=bool(x.get("NoWrapper", False)),
            )
            for x in data.get("ASClassFunctions", [])
        ],
    )


def validate_binding_file(binding: ASBindingFile) -> list[str]:
    errors: list[str] = []

    def validate_generic_arity(description: str, signature: str) -> None:
        # AngelScript's bundled autowrapper generates overloads for up to four
        # script arguments. Fail at IDL validation instead of producing an
        # opaque C++ template-instantiation error.
        if len(_signature_parts(signature)) > 10:
            errors.append(
                f"Generic {description} has more than 4 parameters; "
                "the AngelScript autowrapper supports at most 4"
            )

    def validate_generic(
        description: str,
        item: ASBindableCallable,
        signature: str,
    ) -> None:
        """Generic-convention checks, including NoWrapper."""
        if item.no_wrapper:
            if item.calling_convention != "Generic":
                errors.append(
                    f"NoWrapper on {description} requires CallingConvention: Generic"
                )
            if not item.cpp_function and not item.inline_body:
                errors.append(f"NoWrapper on {description} needs CppFunction or Body")
            # Without the autowrapper there is no 4-argument limit.
            return
        if item.calling_convention == "Generic":
            validate_generic_arity(description, signature)

    if not binding.namespace:
        errors.append("Missing ASNamespace")

    type_names: set[str] = set()
    for as_type in binding.types:
        if not as_type.name:
            errors.append("ASType is missing Name")
            continue

        if as_type.name in type_names:
            errors.append(f"Duplicate ASType '{as_type.name}'")
        type_names.add(as_type.name)

        if not as_type.cpp_type:
            errors.append(f"ASType '{as_type.name}' is missing CppType")

        if not as_type.flags:
            errors.append(f"ASType '{as_type.name}' is missing Flags")
        else:
            for flag in as_type.flags:
                if flag not in generator.FLAG_MAP:
                    errors.append(f"ASType '{as_type.name}' has unknown flag '{flag}'")

        property_names: set[str] = set()
        for prop in as_type.properties:
            if not prop.type:
                errors.append(f"Property in '{as_type.name}' is missing Type")
            if not prop.cpp_member:
                errors.append(f"Property in '{as_type.name}' is missing CppMember")
            if not prop.as_member:
                errors.append(f"Property in '{as_type.name}' is missing ASMember")
            if prop.as_member in property_names:
                errors.append(
                    f"Duplicate property '{prop.as_member}' in '{as_type.name}'"
                )
            property_names.add(prop.as_member)

        for constructor in as_type.constructors:
            if not constructor.cpp_function:
                errors.append(f"Constructor in '{as_type.name}' missing CppFunction")

        for behaviour in as_type.behaviours:
            if not behaviour.type:
                errors.append(f"Behaviour in '{as_type.name}' missing Type")
            elif behaviour.type not in generator.BEHAVIOUR_MAP:
                errors.append(
                    f"Behaviour '{behaviour.type}' in '{as_type.name}' is not supported"
                )
            if not behaviour.cpp_function and not behaviour.inline_body:
                errors.append(
                    f"Behaviour '{behaviour.type}' in '{as_type.name}' missing CppFunction or Body"
                )
            if behaviour.calling_convention not in generator.CALL_CONV_MAP:
                errors.append(
                    f"Behaviour '{behaviour.type}' in '{as_type.name}' has unknown calling convention '{behaviour.calling_convention}'"
                )
            if (
                behaviour.calling_convention == "Generic"
                and behaviour.type in {"Construct", "Constructor"}
                and not behaviour.no_wrapper
                and not behaviour.inline_body
                and not behaviour.cpp_signature
            ):
                errors.append(
                    f"Generic constructor in '{as_type.name}' requires CppSignature"
                )
            validate_generic(
                f"behaviour '{behaviour.type}' in '{as_type.name}'",
                behaviour,
                behaviour.signature,
            )

        method_signatures: set[tuple[str, str]] = set()
        for method in as_type.methods:
            if not method.name:
                errors.append(f"Method in '{as_type.name}' missing Name")
            if not method.return_type:
                errors.append(
                    f"Method '{method.name}' in '{as_type.name}' missing ReturnType"
                )
            if not method.cpp_function and not method.inline_body:
                errors.append(
                    f"Method '{method.name}' in '{as_type.name}' missing CppFunction or Body"
                )
            if method.calling_convention not in generator.CALL_CONV_MAP:
                errors.append(
                    f"Method '{method.name}' in '{as_type.name}' has unknown calling convention '{method.calling_convention}'"
                )
            validate_generic(
                f"method '{method.name}' in '{as_type.name}'",
                method,
                method.signature,
            )
            if method.calling_convention == "Generic":
                if not method.inline_body and method.cpp_function.startswith("asMETHOD("):
                    errors.append(
                        f"Generic method '{method.name}' in '{as_type.name}' "
                        "must use an unwrapped CppFunction name"
                    )
            method_key = (method.name, method.signature)
            if method_key in method_signatures:
                errors.append(
                    f"Duplicate method '{method.name}({method.signature})' in '{as_type.name}'"
                )
            method_signatures.add(method_key)

        for operator in as_type.operators:
            if not operator.operator:
                errors.append(f"Operator in '{as_type.name}' missing Operator")
            if not operator.return_type:
                errors.append(
                    f"Operator '{operator.operator}' in '{as_type.name}' missing ReturnType"
                )
            if not operator.cpp_function and not operator.inline_body:
                errors.append(
                    f"Operator '{operator.operator}' in '{as_type.name}' missing CppFunction or Body"
                )
            if operator.calling_convention not in {"CDeclObjFirst", "CDeclObjLast", "Generic"}:
                errors.append(
                    f"Operator '{operator.operator}' in '{as_type.name}' has unsupported calling convention '{operator.calling_convention}'"
                )
            validate_generic(
                f"operator '{operator.operator}' in '{as_type.name}'",
                operator,
                operator.signature,
            )

    function_names: set[str] = set()
    for function in binding.functions:
        if not function.name:
            errors.append("ASFunction missing Name")
        if not function.return_type:
            errors.append(f"Function '{function.name}' missing ReturnType")
        if not function.cpp_function and not function.inline_body:
            errors.append(f"Function '{function.name}' missing CppFunction or Body")
        if function.calling_convention not in generator.CALL_CONV_MAP:
            errors.append(
                f"Function '{function.name}' has unknown calling convention '{function.calling_convention}'"
            )
        validate_generic(f"function '{function.name}'", function, function.signature)
        function_names.add(function.name)

    enum_names: set[str] = set()
    for enum in binding.enums:
        if not enum.name:
            errors.append("ASEnum missing Name")
        if not enum.values:
            errors.append(f"Enum '{enum.name}' has no values")
        if enum.name in enum_names:
            errors.append(f"Duplicate ASEnum '{enum.name}'")
        enum_names.add(enum.name)

    constant_names: set[str] = set()
    for constant in binding.constants:
        if not constant.name:
            errors.append("ASConstant missing Name")
        if not constant.type:
            errors.append(f"Constant '{constant.name}' missing Type")
        if constant.name in constant_names:
            errors.append(f"Duplicate ASConstant '{constant.name}'")
        constant_names.add(constant.name)

    alias_names: set[str] = set()
    for alias in binding.aliases:
        if not alias.alias:
            errors.append("ASTypeAlias missing Name")
        if not alias.type:
            errors.append(f"ASTypeAlias '{alias.alias}' missing Target")
        if alias.alias in alias_names:
            errors.append(f"Duplicate ASTypeAlias '{alias.alias}'")
        alias_names.add(alias.alias)

    declaration_names: set[str] = set()
    for declaration in binding.declarations:
        if not declaration.name:
            errors.append("ASDeclaration missing Name")
        if declaration.name in declaration_names:
            errors.append(f"Duplicate ASDeclaration '{declaration.name}'")
        declaration_names.add(declaration.name)

    class_function_names: set[str] = set()
    for class_function in binding.class_functions:
        if not class_function.name:
            errors.append("ASClassFunction missing Name")

        if not class_function.return_type:
            errors.append(
                f"ASClassFunction '{class_function.name}' missing ReturnType"
            )

        if not class_function.inline_body:
            if not class_function.cpp_class:
                errors.append(
                    f"ASClassFunction '{class_function.name}' missing Class"
                )

            if not class_function.cpp_method:
                errors.append(
                    f"ASClassFunction '{class_function.name}' missing CppMethod"
                )

        if class_function.calling_convention not in generator.CALL_CONV_MAP:
            errors.append(
                f"ASClassFunction '{class_function.name}' has unknown "
                f"calling convention '{class_function.calling_convention}'"
            )
        if class_function.no_wrapper and not class_function.inline_body:
            errors.append(
                f"NoWrapper ASClassFunction '{class_function.name}' requires a Function/Body"
            )
        validate_generic(
            f"class function '{class_function.name}'",
            class_function,
            class_function.signature,
        )

    return errors


def log(level: LogLevel, message: str, *args: object) -> None:
    message = message.format(*args)
    print(f"[{level.name}] {message}")


def _signature_parts(signature: str) -> list[str]:
    signature = signature.strip()
    if not signature:
        return []

    parts: list[str] = []
    start = 0
    angle_depth = 0
    paren_depth = 0
    bracket_depth = 0

    for index, char in enumerate(signature):
        if char == "<":
            angle_depth += 1
        elif char == ">":
            angle_depth = max(0, angle_depth - 1)
        elif char == "(":
            paren_depth += 1
        elif char == ")":
            paren_depth = max(0, paren_depth - 1)
        elif char == "[":
            bracket_depth += 1
        elif char == "]":
            bracket_depth = max(0, bracket_depth - 1)
        elif (
            char == ","
            and angle_depth == 0
            and paren_depth == 0
            and bracket_depth == 0
        ):
            part = signature[start:index].strip()
            if part:
                parts.append(part)
            start = index + 1

    tail = signature[start:].strip()
    if tail:
        parts.append(tail)

    return parts


def _registration_signature(signature: str) -> str:
    return ", ".join(_signature_parts(signature))


def _cpp_parameter_type(part: str) -> str:
    tokens = part.split()
    if len(tokens) <= 1:
        return part

    tail = tokens[-1]
    if tail in {
        "const",
        "volatile",
        "signed",
        "unsigned",
        "short",
        "long",
        "int",
        "float",
        "double",
        "bool",
        "char",
        "void",
    }:
        return part
    if tail.endswith("&") or tail.endswith("*"):
        return part
    return " ".join(tokens[:-1])


def _cpp_parameter_list(signature: str) -> str:
    parts = _signature_parts(signature)
    return ", ".join(
        f"{_cpp_parameter_type(part)} arg{index}"
        for index, part in enumerate(parts)
    )


_CPP_TYPE_ALIASES: dict[str, str] = {
    "string": "std::string",
    "uint8": "uint8_t",
    "uint32": "uint32_t",
    "uint64": "uint64_t",
    "int64": "int64_t",
}


def _resolve_cpp_type(type_name: str, type_map: dict[str, str]) -> str:
    stripped = type_name.strip()
    if not stripped:
        return stripped

    const_prefix = stripped.startswith("const ")
    core = stripped[len("const ") :].strip() if const_prefix else stripped

    suffix = ""
    if core.endswith("&") or core.endswith("*"):
        suffix = core[-1]
        core = core[:-1].rstrip()

    resolved = type_map.get(core, _CPP_TYPE_ALIASES.get(core, core))

    if const_prefix:
        return f"const {resolved}{suffix}"

    return f"{resolved}{suffix}"


def _argument_list(signature: str) -> str:
    parts = _signature_parts(signature)
    return ", ".join(f"arg{index}" for index, _ in enumerate(parts))


def _header_include_path(output_header: Path, output_source: Path) -> str:
    include_path = os.path.relpath(output_header, start=output_source.parent)
    return Path(include_path).as_posix()


def _format_cpp_include(include: str) -> str:
    stripped = include.strip()
    if stripped.startswith("<") and stripped.endswith(">"):
        return stripped
    if stripped.startswith('"') and stripped.endswith('"'):
        return stripped
    return f'"{stripped}"'


def _normalize_inline_body(body: str, *, operator_body: bool = False) -> str:
    # Script value-type references are emitted as C++ references, not pointers.
    body = re.sub(r"\*(arg\d+)", r"\1", body)
    body = body.replace("static_cast<uint64>", "static_cast<uint64_t>")
    body = body.replace("static_cast<uint32>", "static_cast<uint32_t>")
    body = body.replace("static_cast<uint8>", "static_cast<uint8_t>")
    body = body.replace("static_cast<int64>", "static_cast<int64_t>")
    if operator_body:
        body = body.replace("*self", "self")
    return body


def _sanitize_symbol_part(value: str) -> str:
    sanitized: list[str] = []
    last_was_underscore = False

    for char in value:
        if char.isalnum():
            sanitized.append(char)
            last_was_underscore = False
        elif not last_was_underscore:
            sanitized.append("_")
            last_was_underscore = True

    result = "".join(sanitized).strip("_")
    return result or "Symbol"


def _generic_declaration(helper_name: str) -> str:
    """Fixed signature of an inline body registered with NoWrapper."""
    return f"static void {helper_name}(asIScriptGeneric* gen)"


def _operator_helper_name(as_type: ASType, operator: ASOperator, index: int) -> str:
    return _sanitize_symbol_part(f"{as_type.name}_{operator.operator}_{index}")


def _function_helper_name(function: ASFunction, index: int) -> str:
    suffix = "" if index == 0 else f"_{index}"
    return _sanitize_symbol_part(f"{function.name}_Generated{suffix}")


def _operator_self_parameter(as_type: ASType, operator: ASOperator) -> str:
    if operator.operator in {"=", "+=", "-=", "*=", "/="}:
        return f"{as_type.cpp_type}& self"

    if operator.is_const:
        return f"const {as_type.cpp_type}& self"

    return f"{as_type.cpp_type}& self"

def _operator_cpp_parameter_type(as_type: ASType, part: str) -> str:
    normalized = part.replace(" ", "")
    script_name = as_type.name

    if normalized == script_name:
        return as_type.cpp_type
    if normalized == f"const{script_name}&":
        return f"const {as_type.cpp_type}&"
    if normalized == f"{script_name}&":
        return f"{as_type.cpp_type}&"

    return _cpp_parameter_type(part)


def _operator_parameter_list(
    as_type: ASType,
    operator: ASOperator,
    type_map: dict[str, str] | None = None,
) -> str:
    self_param = _operator_self_parameter(as_type, operator)
    parts = [
        _resolve_cpp_type(_operator_cpp_parameter_type(as_type, part), type_map or {})
        for part in _signature_parts(operator.cpp_signature or operator.signature)
    ]
    params = ", ".join(f"{part} arg{index}" for index, part in enumerate(parts))

    if operator.calling_convention == "CDeclObjLast":
        return ", ".join([part for part in [params, self_param] if part])

    return ", ".join([part for part in [self_param, params] if part])


def _method_helper_name(as_type: ASType, method: ASMethod, index: int) -> str:
    suffix = "" if index == 0 else f"_{index}"
    return _sanitize_symbol_part(f"{as_type.name}_{method.name}_Generated{suffix}")


def _class_function_helper_name(func: ASClassFunction, index: int) -> str:
    suffix = "" if index == 0 else f"_{index}"
    return _sanitize_symbol_part(f"{func.name}_Generated{suffix}")


def _generic_class_function_ref(func: ASClassFunction, function_name: str) -> str:
    """Wrap a binding instance method for RegisterGlobalFunction(..., Generic)."""
    if func.cpp_signature:
        return (
            f"WRAP_MFN_GLOBAL_PR({CLASS_NAME}, {function_name}, "
            f"({func.cpp_signature}), {func.cpp_return_type})"
        )
    return f"WRAP_MFN_GLOBAL({CLASS_NAME}, {function_name})"


def _method_parameter_list(
    as_type: ASType,
    method: ASMethod,
    type_map: dict[str, str] | None = None,
) -> str:
    parts = [
        _resolve_cpp_type(_cpp_parameter_type(part), type_map or {})
        for part in _signature_parts(method.cpp_signature or method.signature)
    ]
    params = ", ".join(f"{part} arg{index}" for index, part in enumerate(parts))

    if method.calling_convention == "CDeclObjLast":
        self_param = (
            f"const {as_type.cpp_type}* self" if method.is_const else f"{as_type.cpp_type}* self"
        )
        return ", ".join([part for part in [params, self_param] if part])

    self_param = (
        f"const {as_type.cpp_type}* self" if method.is_const else f"{as_type.cpp_type}* self"
    )
    return ", ".join([part for part in [self_param, params] if part])


def generate_cpp_source(binding: ASBindingFile, header_include: str) -> str:
    gen = generator.CodeWriter()
    inline_function_helpers: list[tuple[str, ASFunction]] = []
    inline_method_helpers: list[tuple[str, ASType, ASMethod]] = []
    inline_operator_helpers: list[tuple[str, ASType, ASOperator]] = []
    inline_behaviour_helpers: list[tuple[str, ASType, ASBehaviour]] = []
    type_map = {as_type.name: as_type.cpp_type for as_type in binding.types}

    function_name_counts: dict[str, int] = {}
    class_function_name_counts: dict[str, int] = {}

    for as_function in binding.functions:
        if as_function.inline_body:
            inline_index = function_name_counts.get(as_function.name, 0)
            function_name_counts[as_function.name] = inline_index + 1
            as_function.generated_name = as_function.generated_name or _function_helper_name(
                as_function,
                inline_index,
            )
            inline_function_helpers.append((as_function.generated_name, as_function))

    for as_type in binding.types:
        behaviour_name_counts: dict[str, int] = {}
        method_name_counts: dict[str, int] = {}

        for method in as_type.methods:
            if method.inline_body:
                inline_index = method_name_counts.get(method.name, 0)
                method_name_counts[method.name] = inline_index + 1
                method.generated_name = method.generated_name or _method_helper_name(
                    as_type,
                    method,
                    inline_index,
                )
                inline_method_helpers.append(
                    (method.generated_name, as_type, method)
                )

        for index, operator in enumerate(as_type.operators):
            if operator.inline_body:
                operator.generated_name = _operator_helper_name(as_type, operator, index)
                inline_operator_helpers.append((operator.generated_name, as_type, operator))

        for behaviour in as_type.behaviours:
            if behaviour.inline_body:
                inline_index = behaviour_name_counts.get(behaviour.type, 0)
                behaviour_name_counts[behaviour.type] = inline_index + 1
                behaviour.generated_name = as_binding_gen._behaviour_helper_name(
                    as_type,
                    behaviour,
                    inline_index,
                )
                inline_behaviour_helpers.append(
                    (behaviour.generated_name, as_type, behaviour)
                )

    for class_function in binding.class_functions:
        inline_index = class_function_name_counts.get(class_function.name, 0)
        class_function_name_counts[class_function.name] = inline_index + 1
        class_function.generated_name = class_function.generated_name or _class_function_helper_name(
            class_function,
            inline_index,
        )

    gen.write(generator.generate_comment("GENERATED BY THE CE IDL, DO NOT MODIFY"))
    gen.write("#include <angelscript.h>")

    if any("glm/gtx/" in include for include in binding.required_cpp_headers):
        gen.write("#define GLM_ENABLE_EXPERIMENTAL")

    gen.write(f'#include "{header_include}"')

    for include in binding.required_cpp_headers:
        gen.write(f"#include {_format_cpp_include(include)}")

    gen.write("")
    if inline_function_helpers or inline_method_helpers or inline_operator_helpers or inline_behaviour_helpers:
        gen.begin_block("namespace")

        for helper_name, as_function in inline_function_helpers:
            if as_function.no_wrapper:
                declaration = _generic_declaration(helper_name)
            else:
                return_type = _resolve_cpp_type(as_function.return_type, type_map)
                declaration = (
                    f"static {return_type} {helper_name}"
                    f"({_cpp_parameter_list(as_function.cpp_signature or as_function.signature)})"
                )
            gen.begin_function(declaration)
            for line in as_function.inline_body.splitlines():
                gen.write(_normalize_inline_body(line))
            gen.end_block()
            gen.write("")

        for helper_name, as_type, method in inline_method_helpers:
            if method.no_wrapper:
                declaration = _generic_declaration(helper_name)
            else:
                return_type = _resolve_cpp_type(method.cpp_return_type, type_map)
                declaration = (
                    f"static {return_type} {helper_name}"
                    f"({_method_parameter_list(as_type, method, type_map)})"
                )
            gen.begin_function(declaration)
            for line in method.inline_body.splitlines():
                gen.write(_normalize_inline_body(line))
            gen.end_block()
            gen.write("")

        for helper_name, as_type, operator in inline_operator_helpers:
            if operator.no_wrapper:
                declaration = _generic_declaration(helper_name)
            else:
                return_type = _resolve_cpp_type(operator.return_type, type_map)
                declaration = (
                    f"static {return_type} {helper_name}"
                    f"({_operator_parameter_list(as_type, operator, type_map)})"
                )
            gen.begin_function(declaration)
            for line in operator.inline_body.splitlines():
                gen.write(_normalize_inline_body(line, operator_body=True))
            gen.end_block()
            gen.write("")

        for helper_name, as_type, behaviour in inline_behaviour_helpers:
            if behaviour.no_wrapper:
                declaration = _generic_declaration(helper_name)
            else:
                return_type = _resolve_cpp_type(
                    as_binding_gen._behaviour_return_type(behaviour, as_type),
                    type_map,
                )
                declaration = (
                    f"static {return_type} {helper_name}"
                    f"({as_binding_gen._behaviour_parameter_list(as_type, behaviour)})"
                )
            gen.begin_function(declaration)
            for line in behaviour.inline_body.splitlines():
                gen.write(_normalize_inline_body(line))
            gen.end_block()
            gen.write("")

        gen.end_block()
        gen.write("")

    gen.begin_namespace("CE::Scripting::Bindings")

    for class_function in binding.class_functions:
        sig = class_function.cpp_signature or class_function.signature
        params = _cpp_parameter_list(sig)
        function_name = class_function.generated_name or class_function.name

        return_type = _resolve_cpp_type(
            class_function.cpp_return_type,
            type_map,
        )

        if class_function.no_wrapper:
            # Static member with the raw generic signature. `this` is available
            # via gen->GetAuxiliary() (see the registration below).
            declaration = f"void {CLASS_NAME}::{function_name}(asIScriptGeneric* gen)"
        else:
            declaration = (
                f"{return_type} "
                f"{CLASS_NAME}::{function_name}({params})"
            )

        gen.begin_function(declaration)

        if class_function.inline_body:
            for line in class_function.inline_body.splitlines():
                gen.write(line)
        else:
            call_args = _argument_list(sig)
            call = (
                f"mRuntime.{class_function.cpp_class}."
                f"{class_function.cpp_method}({call_args})"
                if call_args
                else
                f"mRuntime.{class_function.cpp_class}."
                f"{class_function.cpp_method}()"
            )

            if return_type == "void":
                gen.write(f"{call};")
            else:
                gen.write(f"return {call};")

        gen.end_block()
        gen.write("")
    gen.begin_function(f"bool {CLASS_NAME}::RegisterBindings()")
    gen.write(f'mScriptEngine.SetDefaultNamespace("{binding.namespace}");')

    for as_enum in binding.enums:
        as_binding_gen.generate_as_enum_binding(as_enum, gen, binding.namespace)

    for as_type in binding.types:
        as_binding_gen.generate_as_type_binding(as_type, gen, binding.namespace)
        if as_type.after_register:
            for line in as_type.after_register.splitlines():
                gen.write(line)

    for as_function in binding.functions:
        as_binding_gen.generate_as_function_binding(as_function, gen, binding.namespace)

    for as_constant in binding.constants:
        as_binding_gen.generate_as_constant(as_constant, gen, binding.namespace)

    for alias in binding.aliases:
        as_binding_gen.generate_as_alias(alias, gen, binding.namespace)

    for declaration in binding.declarations:
        as_binding_gen.generate_as_declaration(declaration, gen, binding.namespace)

    for interface in binding.interfaces:
        as_binding_gen.generate_as_interface_binding(interface, gen, binding.namespace)

    for class_function in binding.class_functions:
        function_name = class_function.generated_name or class_function.name
        declaration = f"{class_function.return_type} {class_function.name}({_registration_signature(class_function.signature)})"
        gen.write(f'mScriptEngine.SetDefaultNamespace("{class_function.as_namespace}");')
        if class_function.no_wrapper:
            gen.write(
                f'if (mScriptEngine.RegisterGlobalFunction("{declaration}", '
                f"asFUNCTION({CLASS_NAME}::{function_name}), asCALL_GENERIC, this) < 0) "
                f"return false;"
            )
        elif class_function.calling_convention == "Generic":
            gen.write(
                f'CE_REGISTER_GLOBAL_GENERIC(this, "{declaration}", '
                f'{_generic_class_function_ref(class_function, function_name)});'
            )
        else:
            gen.write(
                f'CE_REGISTER_GLOBAL({CLASS_NAME}, this, "{declaration}", {function_name});'
            )

    gen.write('mScriptEngine.SetDefaultNamespace("");')
    gen.write("return true;")
    gen.end_block()
    gen.end_block()

    return gen.build()


def generate_cpp_header(binding: ASBindingFile) -> str:
    gen = generator.CodeWriter()

    type_map = {
        as_type.name: as_type.cpp_type
        for as_type in binding.types
    }

    gen.write(
        generator.generate_comment(
            "GENERATED BY THE CE IDL, DO NOT MODIFY"
        )
    )
    gen.write("#pragma once")

    if any("glm/gtx/" in include for include in binding.required_cpp_headers):
        gen.write("#define GLM_ENABLE_EXPERIMENTAL")

    for include in binding.required_cpp_headers:
        gen.write(f"#include {_format_cpp_include(include)}")

    gen.write(
        f'#include "{generator.ANGELSCRIPT_CLASS_INCLUDE}"'
    )
    gen.write(
        f'#include "{generator.ANGELSCRIPT_MACRO_INCUDE}"'
    )

    gen.write("")

    gen.begin_namespace("CE::Scripting::Bindings")

    gen.begin_class(CLASS_NAME, "public IScriptBinding")

    gen.write("public:")
    gen.indent()

    gen.write(
        f"{CLASS_NAME}(Runtime& runtime, asIScriptEngine& script_engine)"
    )
    gen.write(
        "    : IScriptBinding(runtime, script_engine) {}"
    )
    gen.write("")

    gen.write("bool RegisterBindings() override;")

    gen.dedent()

    if binding.class_functions:
        gen.write("")

        gen.write("private:")
        gen.indent()

        for class_function in binding.class_functions:
            sig = (
                class_function.cpp_signature
                or class_function.signature
            )

            params = _cpp_parameter_list(sig)

            function_name = (
                class_function.generated_name
                or class_function.name
            )

            return_type = _resolve_cpp_type(
                class_function.cpp_return_type,
                type_map,
            )

            if class_function.no_wrapper:
                gen.write(f"static void {function_name}(asIScriptGeneric* gen);")
            else:
                gen.write(
                    f"{return_type} {function_name}({params});"
                )

        gen.dedent()

    gen.end_class()

    gen.end_block()

    return gen.build()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        "Build helper for CE to turn a yaml registration file into AngelScript bindings"
    )
    parser.add_argument("--source_dir", type=Path, required=False, help="Directory for source")
    parser.add_argument("--include_dir", type=Path, required=False, help="Directory for include")
    parser.add_argument("--yaml_file", type=Path, required=True, help="Path to the yaml file")
    parser.add_argument("--output_header", type=Path, required=True, help="Output for the generated header")
    parser.add_argument("--output_source", type=Path, required=True, help="Output for the generated source")
    return parser.parse_args()


def main() -> int:
    try:
        args = parse_args()

        with args.yaml_file.open(encoding="utf-8") as handle:
            yaml_data = yaml.safe_load(handle) or {}

        bindings = parse_binding_file(yaml_data)
        errors = validate_binding_file(bindings)

        if errors:
            for error in errors:
                log(LogLevel.Fatal, error)
            return 1

        header_include = _header_include_path(args.output_header, args.output_source)
        generated_source = generate_cpp_source(bindings, header_include)
        generated_header = generate_cpp_header(bindings)

        args.output_source.parent.mkdir(parents=True, exist_ok=True)
        args.output_header.parent.mkdir(parents=True, exist_ok=True)

        args.output_source.write_text(generated_source, encoding="utf-8")
        args.output_header.write_text(generated_header, encoding="utf-8")

        metadata = args.output_header.with_suffix(".json")

        print(f"[Info] Writing metadata: {metadata.resolve()}")
        metadata.write_text(
            json.dumps(
                {
                    "class": CLASS_NAME,
                    "registration_priority": bindings.registration_priority,
                },
                indent=2,
            ),
            encoding="utf-8",
        )

    except OSError:
        log(LogLevel.Fatal, "Yaml file was not found!")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
