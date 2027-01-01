---
title: 2D Fonts and Text
category: Rendering
subcategory: 2D Text
tags:
- rendering
- 2d
- text
- font
- glyph
order: 25
since: 0.1.0
stability: Stable
---

# Description
Loads fonts and draws text in the 2D renderer.


# CE::Graphics::Render2D::Text

## Functions
### DrawText
Return type: `void`

Signature:
```angelscript
const string& in text, int x, int y, float size
```

Draws text using the default font, and the colour is black

**Parameters:**

- `text`: The text value.
- `x`: The x value.
- `y`: The y value.
- `size`: The size value.

### DrawText
Return type: `void`

Signature:
```angelscript
const string& in text, int x, int y, float size, Colour& in colour
```

Draws text using the default font

**Parameters:**

- `text`: The text value.
- `x`: The x value.
- `y`: The y value.
- `size`: The size value.
- `colour`: The colour value.

### DrawText
Return type: `void`

Signature:
```angelscript
const string& in text, const string& in name, int x, int y, float size, Colour& in colour
```

Draws text using the font name specified

**Parameters:**

- `text`: The text value.
- `name`: The name value.
- `x`: The x value.
- `y`: The y value.
- `size`: The size value.
- `colour`: The colour value.

### LoadFont
Return type: `bool`

Signature:
```angelscript
const string& in path, const string& in name
```

Loads a font from the VFS, returns false if failed, true if succeded

**Parameters:**

- `path`: The path value.
- `name`: The name value.

**Returns:**

The newly loaded load font.

### SetDefaultFont
Return type: `void`

Signature:
```angelscript
const string& in font_name
```

Sets the default font for DrawText to use

**Parameters:**

- `font_name`: The font name value.

### UnloadFont
Return type: `void`

Signature:
```angelscript
const string& in font_name
```

Unloads the specified font

**Parameters:**

- `font_name`: The font name value.

### UnloadAllFonts
Return type: `void`

Unloads all loaded fonts
