#!/usr/bin/env python3

import argparse
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

import markdown_generator
import yaml


@dataclass
class DocumentationMetadata:
    category: str = ""
    subcategory: str = ""
    tags: list[str] = field(default_factory=list)
    order: int = 0
    since: str = ""
    stability: str = ""
    deprecated: str = ""
    thread_safety: str = ""
    availability: str = ""
    see_also: list[str] = field(default_factory=list)
    examples: list[str] = field(default_factory=list)
    notes: list[str] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)
    side_effects: list[str] = field(default_factory=list)
    requirements: list[str] = field(default_factory=list)
    extra: dict[str, Any] = field(default_factory=dict)


@dataclass
class DocumentationInfo:
    name: str
    namespace: str = ""
    description: str = ""
    return_type: str = ""
    signature: str = ""
    documentation: DocumentationMetadata = field(
        default_factory=DocumentationMetadata
    )
    parameters: list[dict[str, Any]] = field(default_factory=list)
    returns: dict[str, Any] = field(default_factory=dict)


@dataclass
class TypeDocumentation:
    name: str
    cpp_type: str = ""
    namespace: str = ""
    flags: list[str] = field(default_factory=list)
    description: str = ""
    properties: list[dict[str, Any]] = field(default_factory=list)
    constructors: list[dict[str, Any]] = field(default_factory=list)
    behaviours: list[dict[str, Any]] = field(default_factory=list)
    methods: list[dict[str, Any]] = field(default_factory=list)
    operators: list[dict[str, Any]] = field(default_factory=list)
    documentation: DocumentationMetadata = field(
        default_factory=DocumentationMetadata
    )


@dataclass
class EnumDocumentation:
    name: str
    cpp_type: str = ""
    namespace: str = ""
    values: list[Any] = field(default_factory=list)
    description: str = ""
    documentation: DocumentationMetadata = field(
        default_factory=DocumentationMetadata
    )


@dataclass
class InterfaceDocumentation:
    name: str
    methods: list[str] = field(default_factory=list)
    namespace: str = ""
    description: str = ""
    documentation: DocumentationMetadata = field(
        default_factory=DocumentationMetadata
    )


@dataclass
class BindingDocumentation:
    namespace: str = ""
    global_description: str = ""
    title: str = ""
    documentation: DocumentationMetadata = field(
        default_factory=DocumentationMetadata
    )
    registration_priority: int = 0

    types: list[TypeDocumentation] = field(default_factory=list)
    functions: list[DocumentationInfo] = field(default_factory=list)
    external_functions: list[DocumentationInfo] = field(default_factory=list)
    enums: list[EnumDocumentation] = field(default_factory=list)
    interfaces: list[InterfaceDocumentation] = field(default_factory=list)

    constants: list[dict[str, Any]] = field(default_factory=list)
    aliases: list[dict[str, Any]] = field(default_factory=list)
    declarations: list[dict[str, Any]] = field(default_factory=list)
    class_functions: list[DocumentationInfo] = field(default_factory=list)


# ---------------------------------------------------------------------------
# Parsing
# ---------------------------------------------------------------------------

def humanize_identifier(name: str) -> str:
    import re

    text = re.sub(r"([a-z0-9])([A-Z])", r"\1 \2", str(name))
    text = re.sub(r"[_-]+", " ", text)
    return " ".join(text.replace("::", " ").split())


def infer_description(data: dict[str, Any], kind: str = "") -> str:
    explicit = str(data.get("Description", "")).strip()
    if explicit:
        return explicit

    name = data.get("ASMember") or data.get("Name") or ""
    return_type = str(data.get("ReturnType", "")).strip()
    signature = str(data.get("Signature", "")).strip()
    label = humanize_identifier(name)

    if kind == "property":
        prop_type = str(data.get("Type", "")).strip()
        suffix = f" of type `{prop_type}`" if prop_type else ""
        return f"The {label or 'value'} property{suffix}."

    if kind == "behaviour":
        behaviour_type = str(data.get("Type", "")).strip()
        if behaviour_type in ("Construct", "Constructor"):
            return "Constructs a new value."
        if behaviour_type in ("Destruct", "Destructor"):
            return "Destroys the value and releases owned resources."
        return f"Defines the {humanize_identifier(behaviour_type).lower() or 'behaviour'} operation."

    if kind == "operator":
        operator = str(data.get("Operator", "")).strip()
        if operator:
            return f"Implements the `{operator}` operator."

    if kind == "enum":
        return f"Available values for {label or 'this enumeration'}."

    if kind == "enum-value":
        return f"The {label or 'enumeration'} value."

    if kind == "constant":
        return f"The constant `{name}`."

    if kind == "type":
        return f"The `{name}` value type."

    if kind == "type-alias":
        target = str(data.get("Target", "")).strip()
        return f"An alias for `{target}`." if target else f"The `{name}` type alias."

    if name:
        lower = name.lower()
        if lower.startswith("to") and lower.endswith("radians"):
            return "Converts an angle from degrees to radians."
        if lower.startswith("to") and lower.endswith("degrees"):
            return "Converts an angle from radians to degrees."
        if lower.startswith("is"):
            subject = label[3:].strip() if label else "value"
            return f"Returns whether {subject.lower()}."
        if lower.endswith("exists"):
            subject = label[:-6].strip() if label else "resource"
            return f"Returns whether {subject.lower()} exists."
        if lower.startswith("get"):
            subject = label[3:].strip() if label else "value"
            return f"Returns the {subject.lower()}."
        if lower.startswith("set"):
            subject = label[3:].strip() if label else "value"
            return f"Sets the {subject.lower()}."
        if lower.startswith("add"):
            subject = label[3:].strip() if label else "item"
            return f"Adds {subject.lower()}."
        if lower.startswith("remove"):
            subject = label[6:].strip() if label else "item"
            return f"Removes {subject.lower()}."
        if lower.startswith("create"):
            subject = label[6:].strip() if label else "object"
            return f"Creates {subject.lower()}."
        if lower.startswith("destroy"):
            subject = label[7:].strip() if label else "object"
            return f"Destroys {subject.lower()}."
        if lower.startswith("load"):
            subject = label[4:].strip() if label else "resource"
            return f"Loads {subject.lower()}."
        if lower.startswith("unload"):
            subject = label[6:].strip() if label else "resource"
            return f"Unloads {subject.lower()}."
        if lower.startswith("draw"):
            subject = label[4:].strip() if label else "content"
            return f"Draws {subject.lower()}."
        if lower.startswith("begin"):
            subject = label[5:].strip() if label else "operation"
            return f"Begins {subject.lower()}."
        if lower.startswith("end"):
            subject = label[3:].strip() if label else "operation"
            return f"Ends {subject.lower()}."
        if lower.startswith("finalize"):
            return "Returns the result after all input has been added."
        if lower.startswith("quit"):
            return "Requests that the current instance exit."

        if return_type and return_type != "void":
            return f"Returns the {label.lower()}."
        if signature:
            return f"Performs the {label.lower()} operation."

    return f"Provides the {kind or 'API'} binding."


def _description(data: dict[str, Any], kind: str = "") -> str:
    return infer_description(data, kind)


def _namespace(data: dict[str, Any], default: str) -> str:
    return data.get("Namespace") or default


def _as_mapping(value: Any, field_name: str) -> dict[str, Any]:
    if value is None:
        return {}

    if not isinstance(value, dict):
        raise ValueError(f"{field_name} must be a YAML mapping.")

    return value


def parse_documentation_metadata(
    data: dict[str, Any] | None,
    inherited: DocumentationMetadata | None = None,
) -> DocumentationMetadata:
    data = _as_mapping(data, "Documentation")
    inherited = inherited or DocumentationMetadata()

    known_fields = {
        "Category": "category",
        "Subcategory": "subcategory",
        "Tags": "tags",
        "Order": "order",
        "Since": "since",
        "Stability": "stability",
        "Deprecated": "deprecated",
        "ThreadSafety": "thread_safety",
        "Availability": "availability",
        "SeeAlso": "see_also",
        "Examples": "examples",
        "Notes": "notes",
        "Warnings": "warnings",
        "SideEffects": "side_effects",
        "Requirements": "requirements",
    }

    values = {}

    for yaml_name, attribute in known_fields.items():
        if yaml_name in data:
            values[attribute] = data[yaml_name]
        else:
            inherited_value = getattr(inherited, attribute)

            if isinstance(inherited_value, list):
                inherited_value = inherited_value.copy()

            values[attribute] = inherited_value

    inherited_extra = inherited.extra.copy()
    inherited_extra.update({
        key: value
        for key, value in data.items()
        if key not in known_fields
        and key not in ("Title", "Description")
    })

    values["extra"] = inherited_extra

    for attribute in (
        "tags",
        "see_also",
        "examples",
        "notes",
        "warnings",
        "side_effects",
        "requirements",
    ):
        if not isinstance(values[attribute], list):
            raise ValueError(
                f"Documentation field '{attribute}' must be a list."
            )

    if not isinstance(values["order"], int):
        raise ValueError(
            "Documentation field 'Order' must be an integer."
        )

    return DocumentationMetadata(**values)


def parse_documentation_info(
    data: dict[str, Any],
    default_namespace: str,
    inherited: DocumentationMetadata | None = None,
) -> DocumentationInfo:
    return DocumentationInfo(
        name=data["Name"],
        namespace=_namespace(data, default_namespace),
        return_type=data.get("ReturnType", ""),
        signature=data.get("Signature", ""),
        description=_description(data, "function"),
        documentation=parse_documentation_metadata(
            data.get("Documentation"),
            inherited,
        ),
        parameters=data.get("Parameters", []),
        returns=data.get("Returns", {}),
    )


def parse_binding_file(binding_file: Path) -> BindingDocumentation:
    with binding_file.open(encoding="utf-8") as handle:
        data = yaml.safe_load(handle) or {}

    if not isinstance(data, dict):
        raise ValueError(
            f"IDL root must be a YAML mapping: {binding_file}"
        )

    default_namespace = data.get("ASNamespace", "")
    file_documentation = data.get("Documentation", "")

    if isinstance(file_documentation, str):
        global_description = file_documentation
        metadata = {}
    elif isinstance(file_documentation, dict):
        metadata = file_documentation
        global_description = metadata.get("Description", "")
    else:
        raise ValueError(
            f"Invalid Documentation field in {binding_file}"
        )

    file_metadata = parse_documentation_metadata(metadata)

    return BindingDocumentation(
        namespace=default_namespace,
        global_description=global_description,
        title=metadata.get(
            "Title",
            binding_file.name.removesuffix(".idl.yaml"),
        ),
        documentation=file_metadata,
        registration_priority=data.get("RegistrationPriority", 0),

        types=[
            TypeDocumentation(
                name=x["Name"],
                cpp_type=x.get("CppType", ""),
                namespace=_namespace(x, default_namespace),
                flags=x.get("Flags", x.get("ASFlags", [])),
                description=_description(x, "type"),
                properties=x.get("Properties", []),
                constructors=x.get("Constructors", []),
                behaviours=x.get("Behaviours", []),
                methods=x.get("Methods", []),
                operators=x.get("Operators", []),
                documentation=parse_documentation_metadata(
                    x.get("Documentation"),
                    file_metadata,
                ),
            )
            for x in data.get("ASTypes", [])
        ],

        functions=[
            parse_documentation_info(
                x,
                default_namespace,
                file_metadata,
            )
            for x in data.get("ASFunctions", [])
        ],

        external_functions=[
            parse_documentation_info(
                x,
                default_namespace,
                file_metadata,
            )
            for x in data.get("ASExternalFunctions", [])
        ],

        enums=[
            EnumDocumentation(
                name=x["Name"],
                cpp_type=x.get("CppType", ""),
                namespace=_namespace(x, default_namespace),
                values=x.get("Values", []),
                description=_description(x, "enum"),
                documentation=parse_documentation_metadata(
                    x.get("Documentation"),
                    file_metadata,
                ),
            )
            for x in data.get("ASEnums", [])
        ],

        interfaces=[
            InterfaceDocumentation(
                name=x["Name"],
                methods=x.get("Methods", []),
                namespace=_namespace(x, default_namespace),
                description=_description(x, "interface"),
                documentation=parse_documentation_metadata(
                    x.get("Documentation"),
                    file_metadata,
                ),
            )
            for x in data.get("ASInterfaces", [])
        ],

        constants=data.get("ASConstants", []),
        aliases=data.get("ASTypeAliases", []),
        declarations=data.get("ASDeclarations", []),

        class_functions=[
            parse_documentation_info(
                x,
                default_namespace,
                file_metadata,
            )
            for x in data.get("ASClassFunctions", [])
        ],
    )


# ---------------------------------------------------------------------------
# General writing helpers
# ---------------------------------------------------------------------------

def write_description(
    generator: markdown_generator.MarkdownWriter,
    description: str,
) -> None:
    generator.write_text(
        str(description).strip() or "No description given"
    )
    generator.newline()


def write_signature(
    generator: markdown_generator.MarkdownWriter,
    signature: str,
) -> None:
    if not signature:
        return

    generator.write_text("Signature:")
    generator.write_single_line_codeblock(signature, "angelscript")
    generator.newline()


def infer_signature_parameters(signature: str) -> dict[str, str]:
    if not signature or signature.strip() in ("", "void"):
        return {}

    parameters: dict[str, str] = {}
    depth = 0
    current = ""

    for char in signature + ",":
        if char in "(<[{":
            depth += 1
        elif char in ")>]}":
            depth -= 1
        if char == "," and depth == 0:
            parameter = current.strip()
            current = ""
            if not parameter:
                continue

            declaration = parameter.split("=", 1)[0].strip()
            words = declaration.split()
            if len(words) == 1:
                continue
            if words:
                name = words[-1].rstrip("&*@")
                name = name.replace("&", "").replace("@", "").strip()
                if name:
                    label = humanize_identifier(name)
                    parameters[name] = f"The {label.lower()} value."
        else:
            current += char

    return parameters


def infer_return_description(return_type: str, name: str = "") -> str:
    if not return_type or return_type == "void":
        return ""

    label = humanize_identifier(name)
    if name.lower().startswith("is"):
        return "True when the condition is met; otherwise false."
    if name.lower().startswith("get"):
        subject = label[3:].strip().lower() if label else "value"
        return f"The requested {subject}."
    if name.lower().startswith("has"):
        return "True when the value exists; otherwise false."
    if name.lower().startswith(("create", "load")):
        subject = label
        return f"The newly {name.lower().startswith('create') and 'created' or 'loaded'} {subject.lower()}."
    return f"The resulting `{return_type}` value."


def _metadata_differs(value: Any, inherited_value: Any) -> bool:
    return value != inherited_value


def write_metadata(
    generator: markdown_generator.MarkdownWriter,
    metadata: DocumentationMetadata,
    inherited: DocumentationMetadata | None = None,
) -> None:
    inherited = inherited or DocumentationMetadata()

    fields_to_display = [
        ("Category", metadata.category, inherited.category),
        ("Subcategory", metadata.subcategory, inherited.subcategory),
        ("Since", metadata.since, inherited.since),
        ("Stability", metadata.stability, inherited.stability),
        ("Thread safety", metadata.thread_safety, inherited.thread_safety),
        ("Availability", metadata.availability, inherited.availability),
    ]

    for label, value, inherited_value in fields_to_display:
        if value and _metadata_differs(value, inherited_value):
            generator.write_text(f"**{label}:** {value}")
            generator.newline()

    if (
        metadata.deprecated
        and metadata.deprecated != inherited.deprecated
    ):
        generator.write_text(
            f"**Deprecated:** {metadata.deprecated}"
        )
        generator.newline()

    collections = [
        ("Tags", metadata.tags, inherited.tags),
        ("See also", metadata.see_also, inherited.see_also),
        ("Examples", metadata.examples, inherited.examples),
        ("Notes", metadata.notes, inherited.notes),
        ("Warnings", metadata.warnings, inherited.warnings),
        ("Side effects", metadata.side_effects, inherited.side_effects),
        ("Requirements", metadata.requirements, inherited.requirements),
    ]

    for label, values, inherited_values in collections:
        if not values or values == inherited_values:
            continue

        generator.write_header(label, 4)

        for value in values:
            generator.write_text(f"- {value}")

        generator.newline()

    extra_items = {
        name: value
        for name, value in metadata.extra.items()
        if inherited.extra.get(name) != value
    }

    if extra_items:
        generator.write_header("Additional metadata", 4)

        for name, value in extra_items.items():
            label = name.replace("_", " ")

            if isinstance(value, bool):
                display_value = "Yes" if value else "No"
            elif isinstance(value, list):
                display_value = ", ".join(str(x) for x in value)
            elif isinstance(value, dict):
                display_value = yaml.safe_dump(
                    value,
                    sort_keys=False,
                    default_flow_style=True,
                ).strip()
            else:
                display_value = str(value)

            generator.write_text(
                f"**{label}:** {display_value}"
            )
            generator.newline()


def write_declaration_metadata(
    generator: markdown_generator.MarkdownWriter,
    declaration: dict[str, Any],
    inherited: DocumentationMetadata | None = None,
) -> None:
    inherited = inherited or DocumentationMetadata()

    metadata = parse_documentation_metadata(
        declaration.get("Documentation"),
        inherited,
    )

    write_metadata(generator, metadata, inherited)


def write_parameter_docs(
    writer: markdown_generator.MarkdownWriter,
    parameters: Any,
) -> None:
    if not parameters:
        return

    writer.write_bold("Parameters:")
    writer.newline()

    if isinstance(parameters, dict):
        for name, description in parameters.items():
            writer.write_bullet(f"`{name}`: {description}")

    elif isinstance(parameters, list):
        for parameter in parameters:
            if not isinstance(parameter, dict):
                continue

            name = parameter.get("Name", "")
            description = parameter.get("Description", "")
            param_type = parameter.get("Type", "")

            if name:
                type_text = f" (`{param_type}`)" if param_type else ""
                writer.write_bullet(
                    f"`{name}`{type_text}: {description}"
                )

    writer.newline()


def write_return_docs(
    writer: markdown_generator.MarkdownWriter,
    returns: Any,
) -> None:
    if not returns:
        return

    writer.write_bold("Returns:")
    writer.newline()

    if isinstance(returns, str):
        writer.write(returns)

    elif isinstance(returns, dict):
        description = returns.get("Description", "")
        return_type = returns.get("Type", "")

        if return_type:
            writer.write_single_line_codeblock(return_type, "")

        if description:
            writer.write(description)

    else:
        writer.write(str(returns))

    writer.newline()


# ---------------------------------------------------------------------------
# Type documentation
# ---------------------------------------------------------------------------

def generate_property_docs(
    generator: markdown_generator.MarkdownWriter,
    properties: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not properties:
        return

    generator.write_header("Properties", 3)

    for prop in properties:
        name = prop.get("ASMember", prop.get("Name", "Unknown"))
        prop_type = prop.get("Type", "")

        generator.write_header(name, 4)

        if prop_type:
            generator.write_text(f"Type: `{prop_type}`")
            generator.newline()

        write_description(
            generator,
            infer_description(prop, "property"),
        )
        write_declaration_metadata(generator, prop, inherited)


def generate_constructor_docs(
    generator: markdown_generator.MarkdownWriter,
    constructors: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not constructors:
        return

    generator.write_header("Constructors", 3)

    for constructor in constructors:
        signature = constructor.get("Signature", "")
        cpp_function = constructor.get("CppFunction", "")

        generator.write_header(
            signature or cpp_function or "Constructor",
            4,
        )

        write_signature(generator, signature)
        write_description(
            generator,
            infer_description(constructor, "behaviour"),
        )
        write_declaration_metadata(
            generator,
            constructor,
            inherited,
        )


def generate_behaviour_docs(
    generator: markdown_generator.MarkdownWriter,
    behaviours: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not behaviours:
        return

    generator.write_header("Behaviours", 3)

    for behaviour in behaviours:
        behaviour_type = behaviour.get("Type", "Unknown")
        signature = behaviour.get("Signature", "")

        generator.write_header(behaviour_type, 4)

        write_signature(generator, signature)
        write_description(
            generator,
            infer_description(behaviour, "behaviour"),
        )
        write_declaration_metadata(
            generator,
            behaviour,
            inherited,
        )


def generate_method_docs(
    generator: markdown_generator.MarkdownWriter,
    methods: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not methods:
        return

    generator.write_header("Methods", 3)

    for method in methods:
        name = method.get("Name", "Unknown")
        return_type = method.get("ReturnType", "")
        signature = method.get("Signature", "")

        generator.write_header(name, 4)

        if return_type:
            generator.write_text(f"Return type: `{return_type}`")
            generator.newline()

        write_signature(generator, signature)

        if method.get("IsConst", False):
            generator.write_text("Const method")
            generator.newline()

        write_description(
            generator,
            infer_description(method, "method"),
        )

        parameters = method.get("Parameters")
        if not parameters:
            parameters = infer_signature_parameters(signature)
        write_parameter_docs(generator, parameters)

        returns = method.get("Returns")
        if not returns and return_type and return_type != "void":
            returns = infer_return_description(return_type, name)
        write_return_docs(generator, returns)

        write_declaration_metadata(
            generator,
            method,
            inherited,
        )


def generate_operator_docs(
    generator: markdown_generator.MarkdownWriter,
    operators: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not operators:
        return

    generator.write_header("Operators", 3)

    for operator in operators:
        operator_name = operator.get("Operator", "Unknown")
        return_type = operator.get("ReturnType", "")
        signature = operator.get("Signature", "")

        generator.write_header(operator_name, 4)

        if return_type:
            generator.write_text(f"Return type: `{return_type}`")
            generator.newline()

        write_signature(generator, signature)
        write_description(
            generator,
            infer_description(operator, "operator"),
        )

        write_declaration_metadata(
            generator,
            operator,
            inherited,
        )


def generate_type_docs(
    generator: markdown_generator.MarkdownWriter,
    as_type: TypeDocumentation,
    inherited: DocumentationMetadata | None = None,
) -> None:
    generator.write_header(as_type.name, 2)

    if as_type.cpp_type:
        generator.write_text(f"C++ type: `{as_type.cpp_type}`")
        generator.newline()

    if as_type.flags:
        generator.write_text(
            f"Flags: {', '.join(f'`{flag}`' for flag in as_type.flags)}"
        )
        generator.newline()

    write_description(generator, as_type.description)
    write_metadata(generator, as_type.documentation, inherited)

    child_metadata = as_type.documentation

    generate_property_docs(
        generator,
        as_type.properties,
        child_metadata,
    )

    generate_constructor_docs(
        generator,
        as_type.constructors,
        child_metadata,
    )

    generate_behaviour_docs(
        generator,
        as_type.behaviours,
        child_metadata,
    )

    generate_method_docs(
        generator,
        as_type.methods,
        child_metadata,
    )

    generate_operator_docs(
        generator,
        as_type.operators,
        child_metadata,
    )

    generator.newline()


# ---------------------------------------------------------------------------
# Functions
# ---------------------------------------------------------------------------

def generate_function_entry(
    generator: markdown_generator.MarkdownWriter,
    function: DocumentationInfo,
    inherited: DocumentationMetadata | None = None,
) -> None:
    generator.write_header(function.name, 3)

    if function.return_type:
        generator.write_text(
            f"Return type: `{function.return_type}`"
        )
        generator.newline()

    write_signature(generator, function.signature)
    write_description(generator, function.description)

    parameters = function.parameters
    if not parameters:
        parameters = infer_signature_parameters(function.signature)
    write_parameter_docs(generator, parameters)

    returns = function.returns
    if not returns and function.return_type and function.return_type != "void":
        returns = infer_return_description(function.return_type, function.name)
    write_return_docs(generator, returns)

    write_metadata(
        generator,
        function.documentation,
        inherited,
    )


def generate_function_docs(
    generator: markdown_generator.MarkdownWriter,
    functions: list[DocumentationInfo],
    header: str,
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not functions:
        return

    generator.write_header(header, 2)

    for function in functions:
        generate_function_entry(
            generator,
            function,
            inherited,
        )


def generate_class_function_docs(
    generator: markdown_generator.MarkdownWriter,
    functions: list[DocumentationInfo],
    header: str,
    default_namespace: str = "",
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not functions:
        return

    namespaced_functions: dict[
        str,
        list[DocumentationInfo],
    ] = defaultdict(list)

    for function in functions:
        namespaced_functions[function.namespace].append(function)

    for namespace, namespace_functions in namespaced_functions.items():
        if namespace and namespace != default_namespace:
            generator.write_header(namespace, 2)
        else:
            generator.write_header(header, 2)

        for function in namespace_functions:
            generate_function_entry(
                generator,
                function,
                inherited,
            )


def generate_external_function_docs(
    generator: markdown_generator.MarkdownWriter,
    functions: list[DocumentationInfo],
    default_namespace: str = "",
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not functions:
        return

    grouped: dict[
        str,
        list[DocumentationInfo],
    ] = defaultdict(list)

    for function in functions:
        grouped[function.namespace].append(function)

    for namespace, namespace_functions in grouped.items():
        if namespace and namespace != default_namespace:
            generator.write_header(namespace, 2)
        else:
            generator.write_header("External Functions", 2)

        for function in namespace_functions:
            generate_function_entry(
                generator,
                function,
                inherited,
            )


# ---------------------------------------------------------------------------
# Enums
# ---------------------------------------------------------------------------

def generate_enum_docs(
    generator: markdown_generator.MarkdownWriter,
    enums: list[EnumDocumentation],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not enums:
        return

    grouped: dict[
        str,
        list[EnumDocumentation],
    ] = defaultdict(list)

    for enum in enums:
        grouped[enum.namespace].append(enum)

    for namespace, namespace_enums in grouped.items():
        if namespace:
            generator.write_header(namespace, 2)

        generator.write_header("Enums", 2)

        for enum in namespace_enums:
            generator.write_header(enum.name, 3)

            if enum.cpp_type:
                generator.write_text(f"C++ type: `{enum.cpp_type}`")
                generator.newline()

            write_description(generator, enum.description)
            write_metadata(
                generator,
                enum.documentation,
                inherited,
            )

            if enum.values:
                generator.write_header("Values", 4)

                for value in enum.values:
                    if isinstance(value, dict):
                        name = value.get("Name", "Unknown")
                        enum_value = value.get("Value")

                        if enum_value is None:
                            generator.write_text(f"- `{name}`")
                        else:
                            generator.write_text(
                                f"- `{name}` = `{enum_value}`"
                            )

                        if value.get("Description"):
                            generator.newline()
                            write_description(
                                generator,
                                value["Description"],
                            )
                        else:
                            generator.write_text(
                                infer_description(
                                    {"Name": name},
                                    "enum-value",
                                )
                            )

                    else:
                        generator.write_bullet(
                            f"`{value}`: "
                            f"{infer_description({'Name': str(value)}, 'enum-value')}"
                        )

                generator.newline()


# ---------------------------------------------------------------------------
# Constants, aliases and declarations
# ---------------------------------------------------------------------------

def generate_constant_docs(
    generator: markdown_generator.MarkdownWriter,
    constants: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not constants:
        return

    generator.write_header("Constants", 2)

    for constant in constants:
        name = constant.get("Name", "Unknown")
        constant_type = constant.get("Type", "")
        value = constant.get("Value", "")

        generator.write_header(name, 3)

        if constant_type:
            generator.write_text(f"Type: `{constant_type}`")
            generator.newline()

        generator.write_text(f"Value: `{value}`")
        generator.newline()

        write_description(
            generator,
            infer_description(constant, "constant"),
        )

        write_declaration_metadata(
            generator,
            constant,
            inherited,
        )


def generate_alias_docs(
    generator: markdown_generator.MarkdownWriter,
    aliases: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not aliases:
        return

    generator.write_header("Type Aliases", 2)

    for alias in aliases:
        name = alias.get("Name", "Unknown")
        target = alias.get("Target", "")

        generator.write_header(name, 3)

        if target:
            generator.write_text(f"Alias of: `{target}`")
            generator.newline()

        write_description(
            generator,
            infer_description(alias, "type-alias"),
        )

        write_declaration_metadata(
            generator,
            alias,
            inherited,
        )


def generate_declaration_docs(
    generator: markdown_generator.MarkdownWriter,
    declarations: list[dict[str, Any]],
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not declarations:
        return

    generator.write_header("Declarations", 2)

    for declaration in declarations:
        name = declaration.get("Name", "Unknown")

        generator.write_header(name, 3)

        write_description(
            generator,
            infer_description(declaration, "declaration"),
        )

        write_declaration_metadata(
            generator,
            declaration,
            inherited,
        )


# ---------------------------------------------------------------------------
# Interfaces
# ---------------------------------------------------------------------------

def generate_interface_docs(
    generator: markdown_generator.MarkdownWriter,
    interfaces: list[InterfaceDocumentation],
    default_namespace: str = "",
    inherited: DocumentationMetadata | None = None,
) -> None:
    if not interfaces:
        return

    grouped: dict[
        str,
        list[InterfaceDocumentation],
    ] = defaultdict(list)

    for interface in interfaces:
        grouped[interface.namespace].append(interface)

    for namespace, namespace_interfaces in grouped.items():
        if namespace and namespace != default_namespace:
            generator.write_header(namespace, 2)
        else:
            generator.write_header("Interfaces", 2)

        for interface in namespace_interfaces:
            generator.write_header(interface.name, 3)

            write_description(
                generator,
                interface.description,
            )

            write_metadata(
                generator,
                interface.documentation,
                inherited,
            )

            if interface.methods:
                generator.write_header("Methods", 4)

                for method in interface.methods:
                    generator.write_single_line_codeblock(
                        method,
                        "angelscript",
                    )
                    generator.newline()


# ---------------------------------------------------------------------------
# Front matter and final document
# ---------------------------------------------------------------------------

def generate_front_matter(
    binding: BindingDocumentation,
) -> str:
    metadata = {
        "title": binding.title or binding.namespace or "API Reference",
    }

    documentation = binding.documentation

    if documentation.category:
        metadata["category"] = documentation.category

    if documentation.subcategory:
        metadata["subcategory"] = documentation.subcategory

    if documentation.tags:
        metadata["tags"] = documentation.tags

    if documentation.order:
        metadata["order"] = documentation.order

    if documentation.since:
        metadata["since"] = documentation.since

    if documentation.stability:
        metadata["stability"] = documentation.stability

    if documentation.thread_safety:
        metadata["thread_safety"] = documentation.thread_safety

    if documentation.availability:
        metadata["availability"] = documentation.availability

    if documentation.deprecated:
        metadata["deprecated"] = documentation.deprecated

    if documentation.see_also:
        metadata["see_also"] = documentation.see_also

    if documentation.examples:
        metadata["examples"] = documentation.examples

    if documentation.notes:
        metadata["notes"] = documentation.notes

    if documentation.warnings:
        metadata["warnings"] = documentation.warnings

    if documentation.side_effects:
        metadata["side_effects"] = documentation.side_effects

    if documentation.requirements:
        metadata["requirements"] = documentation.requirements

    if documentation.extra:
        metadata["metadata"] = documentation.extra

    return (
        "---\n"
        + yaml.safe_dump(
            metadata,
            sort_keys=False,
            allow_unicode=True,
        )
        + "---\n\n"
    )


def generate_markdown(binding: BindingDocumentation) -> str:
    generator = markdown_generator.MarkdownWriter()
    inherited = binding.documentation

    if binding.global_description:
        generator.write_header("Description", 1)
        generator.write_text(binding.global_description)
        generator.newline()

    if binding.namespace:
        generator.write_header(binding.namespace, 1)
        generator.newline()

    if binding.registration_priority:
        generator.write_text(
            f"Registration priority: `{binding.registration_priority}`"
        )
        generator.newline()

    for as_type in binding.types:
        generate_type_docs(
            generator,
            as_type,
            inherited,
        )

    generate_function_docs(
        generator,
        binding.functions,
        "Functions",
        inherited,
    )

    generate_enum_docs(
        generator,
        binding.enums,
        inherited,
    )

    generate_constant_docs(
        generator,
        binding.constants,
        inherited,
    )

    generate_alias_docs(
        generator,
        binding.aliases,
        inherited,
    )

    generate_declaration_docs(
        generator,
        binding.declarations,
        inherited,
    )

    generate_class_function_docs(
        generator,
        binding.class_functions,
        "Functions",
        binding.namespace,
        inherited,
    )

    generate_interface_docs(
        generator,
        binding.interfaces,
        binding.namespace,
        inherited,
    )

    generate_external_function_docs(
        generator,
        binding.external_functions,
        binding.namespace,
        inherited,
    )

    return generate_front_matter(binding) + generator.build()


# ---------------------------------------------------------------------------
# Command line
# ---------------------------------------------------------------------------

def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Documentation generator to turn CE IDL into Markdown "
            "documentation using the documentation data in the IDL."
        )
    )

    parser.add_argument(
        "--idl_dir",
        type=Path,
        required=True,
        help="Directory containing IDL files.",
    )

    parser.add_argument(
        "--output_dir",
        type=Path,
        required=True,
        help="Directory to output Markdown documentation.",
    )

    parser.add_argument(
        "--strict",
        action="store_true",
        help="Fail when an IDL file cannot be parsed or generated.",
    )

    return parser.parse_args()


def main() -> int:
    args = parse_args()

    files = sorted(args.idl_dir.rglob("*.idl.yaml"))

    args.output_dir.mkdir(
        parents=True,
        exist_ok=True,
    )

    if not files:
        print("No IDL files found in specified IDL directory.")
        return 1

    generated_docs: list[Path] = []
    generated_bindings: dict[Path, BindingDocumentation] = {}
    failed_files: list[Path] = []

    for file in files:
        try:
            binding = parse_binding_file(file)

            if not any([
                binding.types,
                binding.functions,
                binding.external_functions,
                binding.enums,
                binding.constants,
                binding.aliases,
                binding.declarations,
                binding.class_functions,
                binding.interfaces,
            ]):
                print(f"Nothing to create documentation out of in {file}")
                continue

            output_docs = generate_markdown(binding)

            output_file = args.output_dir / (
                file.name.removesuffix(".idl.yaml") + ".md"
            )

            output_file.write_text(
                output_docs.rstrip() + "\n",
                encoding="utf-8",
            )

            generated_docs.append(output_file)
            generated_bindings[output_file] = binding

            category = (
                binding.documentation.category
                or binding.documentation.subcategory
                or "Uncategorized"
            )

            print(f"Generated: {output_file.name} [{category}]")

        except Exception as error:
            failed_files.append(file)

            print(f"Failed to process {file}: {error}")

            if args.strict:
                return 1

    index_file = args.output_dir / "angelscript_api_index.md"

    index_output = "# AngelScript API Index\n\n"
    with index_file.open("w", encoding="utf-8") as handle:
        categorized: dict[str, list[Path]] = defaultdict(list)

        for doc in generated_docs:
            binding = generated_bindings[doc]
            category = (
                binding.documentation.category
                or binding.documentation.subcategory
                or "Uncategorized"
            )

            categorized[category].append(doc)

        for category in sorted(categorized):
            index_output += f"## {category}\n\n"

            for doc in sorted(categorized[category]):
                index_output += f"- [{doc.stem}]({doc.name})\n"

            index_output += "\n"

        handle.write(index_output.rstrip() + "\n")

    print()
    print("Documentation generation completed.")
    print(f"Generated pages: {len(generated_docs)}")
    print(f"Failed files: {len(failed_files)}")
    print(f"Output: {args.output_dir}")

    return 1 if failed_files else 0


if __name__ == "__main__":
    raise SystemExit(main())
