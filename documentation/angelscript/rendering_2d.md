---
title: 2D Rendering
category: Rendering
subcategory: Rendering
tags:
- graphics
- rendering
- 2d
- sprite
- texture
- primitives
- camera
order: 22
since: 0.1.0
stability: Stable
---

# Description
Provides functionality for drawing textures and primitive shapes in 2D,
and for controlling the 2D camera.


# CE::Graphics::Render2D

Registration priority: `80`

## Functions
### DrawSprite
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, float w, float h, const Colour& in tint, float rotation, TextureFlip flip = TextureFlip::None, Vec2 scale = Vec2(1.0f, 1.0f)
```

Draws a texture with a given size, tint, and rotation. Nothing is drawn
if the texture cannot be retrieved.

The scale argument is currently not applied.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `w`: The width to draw the sprite at.

- `h`: The height to draw the sprite at.

- `tint`: The colour used to tint the texture.

- `rotation`: The rotation of the sprite.

- `flip`: How to flip the texture. Defaults to TextureFlip::None.

- `scale`: The scale of the sprite. Defaults to (1, 1). Currently not applied.


### DrawSprite
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, const Colour& in tint, float rotation, TextureFlip flip = TextureFlip::None, Vec2 scale = Vec2(1.0f, 1.0f)
```

Draws a texture at its own size, with a tint and rotation. Nothing is
drawn if the texture cannot be retrieved.

The scale argument is currently not applied.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `tint`: The colour used to tint the texture.

- `rotation`: The rotation of the sprite.

- `flip`: How to flip the texture. Defaults to TextureFlip::None.

- `scale`: The scale of the sprite. Defaults to (1, 1). Currently not applied.


### DrawSprite
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, const Colour& in tint
```

Draws a tinted texture at its own size, without rotation. Nothing is
drawn if the texture cannot be retrieved.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `tint`: The colour used to tint the texture.


### DrawSprite
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y
```

Draws a texture at its own size, with a white tint and no rotation.
Nothing is drawn if the texture cannot be retrieved.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.


### DrawSpriteUV
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, float u0, float v0, float u1, float v1, const Colour& in tint, float rotation, TextureFlip flip = TextureFlip::None
```

Draws a texture using UV coordinates, with a tint, rotation, and flip.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `u0`: The first U texture coordinate.

- `v0`: The first V texture coordinate.

- `u1`: The second U texture coordinate.

- `v1`: The second V texture coordinate.

- `tint`: The colour used to tint the texture.

- `rotation`: The rotation of the sprite.

- `flip`: How to flip the texture. Defaults to TextureFlip::None.


### DrawSpriteUV
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, float u0, float v0, float u1, float v1, const Colour& in tint, float rotation
```

Draws a texture using UV coordinates, with a tint and rotation.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `u0`: The first U texture coordinate.

- `v0`: The first V texture coordinate.

- `u1`: The second U texture coordinate.

- `v1`: The second V texture coordinate.

- `tint`: The colour used to tint the texture.

- `rotation`: The rotation of the sprite.


### DrawSpriteUV
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, float u0, float v0, float u1, float v1, const Colour& in tint
```

Draws a tinted texture using UV coordinates, without rotation.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `u0`: The first U texture coordinate.

- `v0`: The first V texture coordinate.

- `u1`: The second U texture coordinate.

- `v1`: The second V texture coordinate.

- `tint`: The colour used to tint the texture.


### DrawSpriteUV
Return type: `void`

Signature:
```angelscript
const Texture& in, float x, float y, float u0, float v0, float u1, float v1
```

Draws a texture using UV coordinates, with a white tint and no rotation.

**Parameters:**

- `texture`: The texture to draw.

- `x`: The x position of the sprite.

- `y`: The y position of the sprite.

- `u0`: The first U texture coordinate.

- `v0`: The first V texture coordinate.

- `u1`: The second U texture coordinate.

- `v1`: The second V texture coordinate.


### Set2DCameraPos
Return type: `void`

Signature:
```angelscript
Camera2D& in camera
```

Sets the 2D camera position and zoom.

**Parameters:**

- `camera`: The camera whose position and zoom are applied.


## CE::Graphics::Render2D::Primitves
### DrawTriangle
Return type: `void`

Signature:
```angelscript
float x0, float y0, float x1, float y1, float x2, float y2, const Colour& in tint, float rotation
```

Draws a 2D triangle between three points.

**Parameters:**

- `x0`: The x position of the first point.

- `y0`: The y position of the first point.

- `x1`: The x position of the second point.

- `y1`: The y position of the second point.

- `x2`: The x position of the third point.

- `y2`: The y position of the third point.

- `tint`: The colour of the triangle.

- `rotation`: The rotation of the triangle.


### DrawRectangleLines
Return type: `void`

Signature:
```angelscript
float x, float y, float w, float h, float thickness, const Colour& in tint
```

Draws a 2D rectangle outline.

**Parameters:**

- `x`: The x position of the rectangle.

- `y`: The y position of the rectangle.

- `w`: The width of the rectangle.

- `h`: The height of the rectangle.

- `thickness`: The thickness of the outline.

- `tint`: The colour of the outline.


### DrawRectangle
Return type: `void`

Signature:
```angelscript
float x, float y, float w, float h, const Colour& in tint, float rotation
```

Draws a filled 2D rectangle.

**Parameters:**

- `x`: The x position of the rectangle.

- `y`: The y position of the rectangle.

- `w`: The width of the rectangle.

- `h`: The height of the rectangle.

- `tint`: The fill colour.

- `rotation`: The rotation of the rectangle.


### DrawCircle
Return type: `void`

Signature:
```angelscript
float x, float y, float radius, int segments, const Colour& in tint
```

Draws a filled 2D circle.

**Parameters:**

- `x`: The x position of the circle.

- `y`: The y position of the circle.

- `radius`: The radius of the circle.

- `segments`: The number of segments used to draw the circle. More segments give a
smoother edge.

- `tint`: The fill colour.


### DrawCircleLines
Return type: `void`

Signature:
```angelscript
float x, float y, float radius, int segments, float thickness, const Colour& in tint
```

Draws a 2D circle outline.

**Parameters:**

- `x`: The x position of the circle.

- `y`: The y position of the circle.

- `radius`: The radius of the circle.

- `segments`: The number of segments used to draw the circle. More segments give a
smoother edge.

- `thickness`: The thickness of the outline.

- `tint`: The colour of the outline.


### DrawLine
Return type: `void`

Signature:
```angelscript
float x1, float y1, float x2, float y2, float thickness, const Colour& in tint
```

Draws a 2D line between two points.

**Parameters:**

- `x1`: The x position of the start point.

- `y1`: The y position of the start point.

- `x2`: The x position of the end point.

- `y2`: The y position of the end point.

- `thickness`: The thickness of the line.

- `tint`: The colour of the line.
