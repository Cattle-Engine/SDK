---
title: Graphics
category: Rendering
subcategory: Rendering
tags:
- graphics
- rendering
- clear-colour
- background
- render-resolution
- texture-filter
- pixel-art
order: 21
since: 0.1.0
stability: Stable
---

# Description
Provides functionality for controlling the renderer, including the clear
colour and the internal render resolution.


# CE::Graphics

Registration priority: `99`

## Functions
### SetClearColour
Return type: `void`

Signature:
```angelscript
const Colour& in colour
```

Sets the background colour for 2D rendering. The colour is also used
when a skybox face is missing.

**Parameters:**

- `colour`: The clear colour, including its red, green, blue, and alpha components.


### SetRenderResolution
Return type: `void`

Signature:
```angelscript
CE::Window::WindowSize& in size, CE::TextureFilter filter
```

Sets the renderer's internal resolution, independently of the window size.

For example, a small pixel art render resolution can be displayed in a
1920x1080 window.

**Parameters:**

- `size`: The render resolution, in pixels.

- `filter`: The texture filter to use with the render resolution.
