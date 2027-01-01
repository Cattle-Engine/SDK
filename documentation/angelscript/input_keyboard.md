---
title: Keyboard Input
category: Input
subcategory: Keyboard
tags:
- input
- keyboard
- keys
order: 52
since: 0.1.0
stability: Stable
---

# Description
Provides keyboard state queries for checking whether a key is released,
pressed this frame, or currently held.


# CE::Input::Keyboard

Registration priority: `100`

## Functions
### IsKeyRleased
Return type: `bool`

Signature:
```angelscript
KeyboardKeys key
```

Returns true if a key is released

**Parameters:**

- `key`: The key value.

**Returns:**

True when the condition is met; otherwise false.

### IsKeyPressed
Return type: `bool`

Signature:
```angelscript
KeyboardKeys key
```

Returns true if a key is pressed

**Parameters:**

- `key`: The key value.

**Returns:**

True when the condition is met; otherwise false.

### IsKeyDown
Return type: `bool`

Signature:
```angelscript
KeyboardKeys key
```

Returns true if a key is held down

**Parameters:**

- `key`: The key value.

**Returns:**

True when the condition is met; otherwise false.
