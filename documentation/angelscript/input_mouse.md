---
title: Mouse Input
category: Input
subcategory: Mouse
tags:
- input
- mouse
- cursor
- wheel
- buttons
order: 53
since: 0.1.0
stability: Stable
---

# Description
Provides mouse position, movement, wheel, cursor, and button state bindings.


# CE::Input::Mouse

Registration priority: `100`

## CE::Input::Mouse
## Enums
### MouseButtons
C++ type: `CE::Input::MouseButtons`

Available values for Mouse Buttons.

#### Values
- `Left`: The Left value.
- `Middle`: The Middle value.
- `Right`: The Right value.
- `X1`: The X1 value.
- `X2`: The X2 value.

### MouseVisiblity
C++ type: `CE::Input::MouseVisibility`

Available values for Mouse Visiblity.

#### Values
- `Hidden`: The Hidden value.
- `Shown`: The Shown value.

## Functions
### GetX
Return type: `int`

Gets the X position of the mouse pointer

**Returns:**

The requested x.

### GetY
Return type: `int`

Gets the Y position of the mouse pointer

**Returns:**

The requested y.

### GetDeltaX
Return type: `int`

Gets how much the mouse pointer has moved since the last frame, on the X axis

**Returns:**

The requested delta x.

### GetDeltaY
Return type: `int`

Gets how much the mousep ointer has moved since the last frame, on the Y axis

**Returns:**

The requested delta y.

### GetWheelX
Return type: `int`

Gets how much the mouse wheel has moved since the last frame, on the X axis (up/down)

**Returns:**

The requested wheel x.

### GetWheelY
Return type: `int`

Gets how much the mouse wheel has moved since the last frame on the Y axis (left/right).
This is really a feature of trackpads and not mouse wheels, or trackballs ig.

**Returns:**

The requested wheel y.

### SetCursorVisibilty
Return type: `void`

Signature:
```angelscript
MouseVisiblity visiblity
```

Shows or hides the cursor

**Parameters:**

- `visiblity`: The visiblity value.

### LockCursor
Return type: `void`

Signature:
```angelscript
bool lock
```

Locks the cursor to the center of the screen if true

**Parameters:**

- `lock`: The lock value.

### IsButtonDown
Return type: `bool`

Signature:
```angelscript
MouseButtons button
```

Checks if a mouse button is down

**Parameters:**

- `button`: The button value.

**Returns:**

True when the condition is met; otherwise false.

### IsButtonPressed
Return type: `bool`

Signature:
```angelscript
MouseButtons button
```

Checks if a mouse button is pressed

**Parameters:**

- `button`: The button value.

**Returns:**

True when the condition is met; otherwise false.

### IsButtonReleased
Return type: `bool`

Signature:
```angelscript
MouseButtons
```

Checks if a mouse button is not pressed

**Returns:**

True when the condition is met; otherwise false.
