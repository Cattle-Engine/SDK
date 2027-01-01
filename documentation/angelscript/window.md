---
title: Window Management
category: Windowing
subcategory: Windowing
tags:
- window
- windowing
- display
- fullscreen
- resolution
- window-size
- window-title
order: 20
since: 0.1.0
stability: Stable
---

# Description
Provides functionality for controlling and querying the application window.
This includes window visibility, minimisation, display modes, dimensions,
title, resizability, and window icons.


# CE::Window

Registration priority: `100`

## WindowSize
C++ type: `CE::Common::Window::WindowSize`

Flags: `Value`, `POD`, `AutoGetFlags`

Represents the dimensions of an application window.
Width and height are expressed in pixels.

### Properties
#### w
Type: `int`

The width of the window in pixels.

#### h
Type: `int`

The height of the window in pixels.


## CE::Window
## Enums
### WindowMode
C++ type: `CE::Common::Window::WindowMode`

Specifies how the application window is displayed.

- Fullscreen: Uses the configured fullscreen resolution.
- Borderless: Uses the desktop resolution and occupies the desktop area.
- Windowed: Displays the application in a standard resizable or fixed-size window.

#### Values
- `Fullscreen`: The Fullscreen value.
- `Borderless`: The Borderless value.
- `Windowed`: The Windowed value.

## Functions
### HideWindow
Return type: `void`

Signature:
```angelscript
bool hidden
```

Controls the visibility of the application window.

When hidden, the window is no longer displayed and its taskbar entry
is hidden. This differs from minimising the window, which retains
its taskbar entry.

**Parameters:**

- `hidden`: Whether the application window should be hidden.
Set to true to hide the window or false to show it.


### IsWindowHidden
Return type: `bool`

Returns whether the application window is currently hidden.
Returns true if the window is hidden, otherwise false.

**Returns:**

true if the window is hidden; otherwise false.


### MinimiseWindow
Return type: `void`

Signature:
```angelscript
bool hidden
```

Controls whether the application window is minimised.

Unlike hiding the window, minimising retains its taskbar entry.

**Parameters:**

- `hidden`: Whether the application window should be minimised.
Set to true to minimise the window or false to restore it.


### IsWindowMinimised
Return type: `bool`

Returns whether the application window is currently minimised.

**Returns:**

true if the window is minimised; otherwise false.


### SetWindowMode
Return type: `bool`

Signature:
```angelscript
WindowMode mode
```

Changes the display mode of the application window.

Available modes:

- Fullscreen: Uses the configured fullscreen resolution.
- Borderless: Uses the desktop resolution and occupies the desktop area.
- Windowed: Uses the configured windowed resolution.

Changing the window mode does not necessarily change the renderer's
internal render resolution. Use CE::Graphics::SetRenderResolution
to configure the render resolution independently.

**Parameters:**

- `mode`: The display mode to apply to the application window.


**Returns:**

true if the requested window mode was successfully applied; otherwise false.


### GetWindowMode
Return type: `WindowMode`

Returns the current display mode of the application window.

**Returns:**

The current window display mode.


### SetWindowSize
Return type: `bool`

Signature:
```angelscript
WindowSize size, WindowMode mode
```

Sets the configured dimensions for the specified window mode.

The supplied dimensions determine the window size associated with
that mode. This function does not change the renderer's internal
render resolution.

For example, changing the window dimensions from 1280x720 to
1920x1080 does not automatically cause the renderer to render
at 1920x1080.

Use CE::Graphics::SetRenderResolution to change the render resolution.

**Parameters:**

- `size`: The desired window dimensions, expressed in pixels.

- `mode`: The window mode whose configured dimensions should be changed.


**Returns:**

true if the requested window size was successfully set; otherwise false.


### GetWindowSize
Return type: `WindowSize`

Signature:
```angelscript
WindowMode mode
```

Returns the configured window dimensions for the specified display mode.

The returned dimensions represent the window size, not necessarily
the renderer's internal render resolution.

**Parameters:**

- `mode`: The window mode whose configured dimensions should be retrieved.


**Returns:**

The configured width and height for the specified window mode.


### SetWindowTitle
Return type: `void`

Signature:
```angelscript
string title
```

Sets the title displayed by the application window.

The title is typically displayed in the window's title bar and may
also be used by the operating system when identifying the window.

**Parameters:**

- `title`: The new title to display in the application window.


### GetWindowTitle
Return type: `string`

Returns the current title of the application window.
If no title has been set, an empty string is returned.

**Returns:**

The current application window title, or an empty string if no title is set.


### SetWindowResizable
Return type: `void`

Signature:
```angelscript
bool resizable
```

Enables or disables user-controlled resizing of the application window.

When disabled, users cannot manually change the window dimensions
through the operating system's window controls.

**Parameters:**

- `resizable`: Whether the application window should allow user-controlled resizing.


### IsWindowResizable
Return type: `bool`

Returns whether the application window currently allows
user-controlled resizing.

**Returns:**

true if the window is resizable; otherwise false.


### SetWindowIcon
Return type: `bool`

Signature:
```angelscript
string path
```

Sets the application window icon using the image at the specified path.

The icon may be displayed by the operating system in the window title bar,
taskbar, or other window-management interfaces.

**Parameters:**

- `path`: The path to the image that should be used as the application window icon.


**Returns:**

true if the window icon was successfully applied; otherwise false.
