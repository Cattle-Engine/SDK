---
title: Input Bindings
category: Input
subcategory: Bindings
tags:
- input
- bindings
- actions
- keyboard
- mouse
order: 51
since: 0.1.0
stability: Stable
---

# Description
Provides named input bindings for checking press, held, and release states.
Bindings are not loaded automatically and must be added or loaded explicitly.


# CE::Input::Bindings

Registration priority: `90`

## Functions
### IsBindingPressed
Return type: `bool`

Signature:
```angelscript
const string& in binding_name
```

Returns true or false if a binding is pressed for this frame

**Parameters:**

- `binding_name`: The binding name value.

**Returns:**

True when the condition is met; otherwise false.

### IsBindingDown
Return type: `bool`

Signature:
```angelscript
const string& in binding_name
```

Returns true or false if a binding is down at the current frame

**Parameters:**

- `binding_name`: The binding name value.

**Returns:**

True when the condition is met; otherwise false.

### IsBindingReleased
Return type: `bool`

Signature:
```angelscript
const string& in binding_name
```

Returns true or false if a key was released this frame

**Parameters:**

- `binding_name`: The binding name value.

**Returns:**

True when the condition is met; otherwise false.

### AddBinding
Return type: `void`

Signature:
```angelscript
const string& in name, const CE::Input::Keyboard::KeyboardKeys& in key
```

Adds a binding using the name and keyboard key

**Parameters:**

- `name`: The name value.
- `key`: The key value.

### AddBinding
Return type: `void`

Signature:
```angelscript
const string& in name, const CE::Input::Mouse::MouseButtons& in key
```

Adds a binding using the name and mouse button

**Parameters:**

- `name`: The name value.
- `key`: The key value.

### RemoveBinding
Return type: `void`

Signature:
```angelscript
const string& in name, const CE::Input::Keyboard::KeyboardKeys& in key
```

Removes just one keyboard binding

**Parameters:**

- `name`: The name value.
- `key`: The key value.

### RemoveBinding
Return type: `void`

Signature:
```angelscript
const string& in name, const CE::Input::Mouse::MouseButtons& in key
```

Removes just one button binding

**Parameters:**

- `name`: The name value.
- `key`: The key value.

### RemoveEntireBinding
Return type: `void`

Signature:
```angelscript
const string& in binding_name
```

Removes all keys/buttons from a binding

**Parameters:**

- `binding_name`: The binding name value.

### FlushBindings
Return type: `void`

Signature:
```angelscript
const string& in path
```

Flushes the current bindings to a file.
The path is on the VFS and must be writeable. 
Check the VFS docs to see what mounts are writeable.

**Parameters:**

- `path`: The path value.

### LoadBindings
Return type: `void`

Signature:
```angelscript
const string& in path
```

Loads a binding file from the VFS

**Parameters:**

- `path`: The path value.

### ResetBindings
Return type: `void`

Remove all bindings set
