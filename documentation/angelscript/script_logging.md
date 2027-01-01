---
title: Script Logging
category: Scripting
subcategory: Logging
tags:
- logging
- diagnostics
- console
- script
order: 71
since: 0.1.0
stability: Stable
---

# Description
Writes debug, informational, warning, and error messages from AngelScript
through the engine logging system.


# CE

Registration priority: `100`

## Functions
### Log
Return type: `void`

Signature:
```angelscript
CE::LogLevel, const string &in, const ?&in ...
```

Writes a formatted message at the supplied log level.

**Parameters:**

- `level`: The severity level.
- `message`: The formatted message to write.

### Log
Return type: `void`

Signature:
```angelscript
CE::LogLevel, const string &in
```

Writes a formatted informational message.

**Parameters:**

- `in`: The in value.

## CE
## Enums
### LogLevel
C++ type: `CE::LogLevel`

Severity levels used by the engine logging system.

#### Values
- `Debug`: The Debug value.
- `Info`: The Info value.
- `Warn`: The Warn value.
- `Error`: The Error value.
- `Fatal`: The Fatal value.
