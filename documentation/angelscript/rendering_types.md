---
title: Core Types
category: Core
subcategory: Types
tags:
- types
- math
- vector
- matrix
- colour
- transform
- mesh
- resource-handle
order: 10
since: 0.1.0
stability: Stable
---

# Description
The core value types used across the engine: vectors, matrices, colours,
transforms, mesh data, and resource handles.


# CE

Registration priority: `100`

## Vec4
C++ type: `glm::vec4`

Flags: `Value`, `AppClassCDAK`, `AppClassAllFloats`

A four-component float vector. Arithmetic between two vectors is
component-wise.

### Properties
#### x
Type: `float`

The x component.

#### y
Type: `float`

The y component.

#### z
Type: `float`

The z component.

#### w
Type: `float`

The w component.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
float, float, float, float
```

Constructs a new value.

#### Construct
Signature:
```angelscript
const Vec4& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Methods
#### Length
Return type: `float`

Const method

Returns the length of the vector.

**Returns:**

The length.

#### LengthSquared
Return type: `float`

Const method

Returns the squared length, which is cheaper to compute than Length.

**Returns:**

The squared length.

#### Normalize
Return type: `Vec4`

Const method

Returns a unit-length copy. Do not call this on a zero-length vector.

**Returns:**

The normalised vector.

#### Dot
Return type: `float`

Signature:
```angelscript
const Vec4& in
```

Const method

Returns the dot product of this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The dot product.

#### Distance
Return type: `float`

Signature:
```angelscript
const Vec4& in
```

Const method

Returns the distance between this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The distance.

#### Lerp
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in, float
```

Const method

Linearly interpolates towards a target vector. The second argument is
the interpolation factor, where 0 gives this vector and 1 the target.
It is not clamped.

**Parameters:**

- `in`: The in value.

**Returns:**

The interpolated vector.

#### Clamp
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in, const Vec4& in
```

Const method

Clamps each component between a minimum (first) and a maximum (second).

**Parameters:**

- `in`: The in value.

**Returns:**

The clamped vector.

#### Abs
Return type: `Vec4`

Const method

Returns the absolute value of each component.

**Returns:**

The absolute vector.

#### ToString
Return type: `string`

Const method

Returns a text representation of the vector.

**Returns:**

The formatted string.

#### NormalizeInPlace
Return type: `void`

Scales this vector to unit length. Do not call this on a zero-length vector.

#### Set
Return type: `void`

Signature:
```angelscript
float, float, float, float
```

Sets x, y, z, and w.

#### IsZero
Return type: `bool`

Const method

Returns whether the vector is close to zero (squared length below 0.0001).

**Returns:**

true if close to zero; otherwise false.

### Operators
#### =
Return type: `Vec4 &`

Signature:
```angelscript
const Vec4& in
```

Implements the `=` operator.

#### +
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in
```

Implements the `+` operator.

#### -
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in
```

Implements the `-` operator.

#### /
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in
```

Implements the `/` operator.

#### *
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in
```

Implements the `*` operator.

#### *
Return type: `Vec4`

Signature:
```angelscript
float
```

Implements the `*` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const Vec4& in
```

Implements the `==` operator.


## Colour
C++ type: `CE::Renderer::Colour`

Flags: `Value`, `POD`

A colour with red, green, blue, and alpha components.

### Properties
#### r
Type: `float`

The red component.

#### g
Type: `float`

The green component.

#### b
Type: `float`

The blue component.

#### a
Type: `float`

The alpha (opacity) component.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
float, float, float, float
```

Constructs a new value.


## Material
C++ type: `CE::Renderer::Resources::MaterialHandle`

Flags: `Value`, `POD`

A handle to a material.

### Properties
#### handle
Type: `uint64`

The numeric ID of the material.

### Operators
#### ==
Return type: `bool`

Signature:
```angelscript
const Material & in
```

Implements the `==` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
int64
```

Implements the `==` operator.


## Mesh
C++ type: `CE::Renderer::Resources::MeshHandle`

Flags: `Value`, `POD`

A handle to a compiled mesh.

### Properties
#### handle
Type: `uint64`

The numeric ID of the mesh.

### Operators
#### ==
Return type: `bool`

Signature:
```angelscript
const Mesh & in
```

Implements the `==` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
int64
```

Implements the `==` operator.


## Shader
C++ type: `CE::Renderer::Resources::ShaderHandle`

Flags: `Value`, `AutoGetFlags`

A handle to a shader.

### Properties
#### handle
Type: `uint64`

The numeric ID of the shader.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
const Shader& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Operators
#### ==
Return type: `bool`

Signature:
```angelscript
const Shader & in
```

Implements the `==` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
int64
```

Implements the `==` operator.

#### =
Return type: `Shader`

Signature:
```angelscript
Shader & in
```

Implements the `=` operator.


## Texture
C++ type: `CE::Renderer::Resources::TextureHandle`

Flags: `Value`, `AutoGetFlags`

A handle to a texture.

### Properties
#### handle
Type: `uint64`

The numeric ID of the texture.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
const Texture& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Operators
#### ==
Return type: `bool`

Signature:
```angelscript
const Texture & in
```

Implements the `==` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
int64
```

Implements the `==` operator.

#### =
Return type: `Texture`

Signature:
```angelscript
Texture & in
```

Implements the `=` operator.


## Vec2
C++ type: `glm::vec2`

Flags: `Value`, `AppClassCDAK`, `AppClassAllFloats`

A two-component float vector. Arithmetic between two vectors is
component-wise.

### Properties
#### x
Type: `float`

The x component.

#### y
Type: `float`

The y component.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
float, float
```

Constructs a new value.

#### Construct
Signature:
```angelscript
const Vec2& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Methods
#### Length
Return type: `float`

Const method

Returns the length of the vector.

**Returns:**

The length.

#### LengthSquared
Return type: `float`

Const method

Returns the squared length, which is cheaper to compute than Length.

**Returns:**

The squared length.

#### Normalize
Return type: `Vec2`

Const method

Returns a unit-length copy. Do not call this on a zero-length vector.

**Returns:**

The normalised vector.

#### Dot
Return type: `float`

Signature:
```angelscript
const Vec2 & in
```

Const method

Returns the dot product of this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The dot product.

#### Distance
Return type: `float`

Signature:
```angelscript
const Vec2 & in
```

Const method

Returns the distance between this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The distance.

#### Lerp
Return type: `Vec2`

Signature:
```angelscript
const Vec2 & in, float
```

Const method

Linearly interpolates towards a target vector. The second argument is
the interpolation factor, where 0 gives this vector and 1 the target.
It is not clamped.

**Parameters:**

- `in`: The in value.

**Returns:**

The interpolated vector.

#### Reflect
Return type: `Vec2`

Signature:
```angelscript
const Vec2 & in
```

Const method

Reflects this vector about a surface normal, which should be unit length.

**Parameters:**

- `in`: The in value.

**Returns:**

The reflected vector.

#### Clamp
Return type: `Vec2`

Signature:
```angelscript
const Vec2 & in, const Vec2 & in
```

Const method

Clamps each component between a minimum (first) and a maximum (second).

**Parameters:**

- `in`: The in value.

**Returns:**

The clamped vector.

#### Abs
Return type: `Vec2`

Const method

Returns the absolute value of each component.

**Returns:**

The absolute vector.

#### ToString
Return type: `string`

Const method

Returns a text representation of the vector.

**Returns:**

The formatted string.

#### NormalizeInPlace
Return type: `void`

Scales this vector to unit length. Do not call this on a zero-length vector.

#### Set
Return type: `void`

Signature:
```angelscript
float, float
```

Sets x and y.

#### IsZero
Return type: `bool`

Const method

Returns whether the vector is close to zero (squared length below 0.0001).

**Returns:**

true if close to zero; otherwise false.

#### Angle
Return type: `float`

Const method

Returns the angle of the vector from the positive x axis, in radians.

**Returns:**

The angle in radians.

#### Rotate
Return type: `Vec2`

Signature:
```angelscript
float
```

Const method

Returns a copy rotated by an angle in radians. A positive angle turns
the positive x axis towards the positive y axis.

**Returns:**

The rotated vector.

### Operators
#### =
Return type: `Vec2 &`

Signature:
```angelscript
const Vec2& in
```

Implements the `=` operator.

#### +
Return type: `Vec2`

Signature:
```angelscript
const Vec2& in
```

Implements the `+` operator.

#### -
Return type: `Vec2`

Signature:
```angelscript
const Vec2& in
```

Implements the `-` operator.

#### /
Return type: `Vec2`

Signature:
```angelscript
const Vec2& in
```

Implements the `/` operator.

#### *
Return type: `Vec2`

Signature:
```angelscript
const Vec2& in
```

Implements the `*` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const Vec2 & in
```

Implements the `==` operator.


## Vec3
C++ type: `glm::vec3`

Flags: `Value`, `AppClassCDAK`, `AppClassAllFloats`

A three-component float vector. Arithmetic between two vectors is
component-wise.

### Properties
#### x
Type: `float`

The x component.

#### y
Type: `float`

The y component.

#### z
Type: `float`

The z component.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
float, float, float
```

Constructs a new value.

#### Construct
Signature:
```angelscript
const Vec3& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Methods
#### Length
Return type: `float`

Const method

Returns the length of the vector.

**Returns:**

The length.

#### LengthSquared
Return type: `float`

Const method

Returns the squared length, which is cheaper to compute than Length.

**Returns:**

The squared length.

#### Normalize
Return type: `Vec3`

Const method

Returns a unit-length copy. Do not call this on a zero-length vector.

**Returns:**

The normalised vector.

#### Dot
Return type: `float`

Signature:
```angelscript
const Vec3& in
```

Const method

Returns the dot product of this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The dot product.

#### Cross
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in
```

Const method

Returns the cross product of this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The cross product.

#### Distance
Return type: `float`

Signature:
```angelscript
const Vec3& in
```

Const method

Returns the distance between this vector and another.

**Parameters:**

- `in`: The in value.

**Returns:**

The distance.

#### Lerp
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in, float
```

Const method

Linearly interpolates towards a target vector. The second argument is
the interpolation factor, where 0 gives this vector and 1 the target.
It is not clamped.

**Parameters:**

- `in`: The in value.

**Returns:**

The interpolated vector.

#### Reflect
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in
```

Const method

Reflects this vector about a surface normal, which should be unit length.

**Parameters:**

- `in`: The in value.

**Returns:**

The reflected vector.

#### Refract
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in, float
```

Const method

Refracts this vector through a surface. The arguments are the surface
normal and the ratio of refractive indices. This vector and the normal
should be unit length.

**Parameters:**

- `in`: The in value.

**Returns:**

The refracted vector, or a zero vector on total internal reflection.

#### Clamp
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in, const Vec3& in
```

Const method

Clamps each component between a minimum (first) and a maximum (second).

**Parameters:**

- `in`: The in value.

**Returns:**

The clamped vector.

#### Abs
Return type: `Vec3`

Const method

Returns the absolute value of each component.

**Returns:**

The absolute vector.

#### ToString
Return type: `string`

Const method

Returns a text representation of the vector.

**Returns:**

The formatted string.

#### NormalizeInPlace
Return type: `void`

Scales this vector to unit length. Do not call this on a zero-length vector.

#### Set
Return type: `void`

Signature:
```angelscript
float, float, float
```

Sets x, y, and z.

#### IsZero
Return type: `bool`

Const method

Returns whether the vector is close to zero (squared length below 0.0001).

**Returns:**

true if close to zero; otherwise false.

#### Rotate
Return type: `Vec3`

Signature:
```angelscript
float, const Vec3& in
```

Const method

Returns a copy rotated around an axis. The arguments are the angle in
radians and the axis, which is normalised for you and must not be zero.

**Parameters:**

- `in`: The in value.

**Returns:**

The rotated vector.

### Operators
#### =
Return type: `Vec3&`

Signature:
```angelscript
const Vec3& in
```

Implements the `=` operator.

#### +
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in
```

Implements the `+` operator.

#### -
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in
```

Implements the `-` operator.

#### /
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in
```

Implements the `/` operator.

#### *
Return type: `Vec3`

Signature:
```angelscript
const Vec3& in
```

Implements the `*` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const Vec3& in
```

Implements the `==` operator.


## Vertex3D
C++ type: `CE::Renderer::Vertex3D`

Flags: `Value`

A single vertex of a 3D mesh.

### Properties
#### position
Type: `Vec3`

The vertex position.

#### normal
Type: `Vec3`

The surface normal.

#### colour
Type: `Colour`

The vertex colour.

#### uv
Type: `Vec2`

The texture coordinates.

#### tangent
Type: `Vec3`

The surface tangent.

#### tangent_sign
Type: `float`

The sign used to derive the bitangent.

### Behaviours
#### Construct
Constructs a new value.

#### Destructor
Destroys the value and releases owned resources.


## MeshData
C++ type: `CE::Renderer::MeshData`

Flags: `Value`, `AutoGetFlags`

Editable mesh geometry made of vertices and indices. Compile it with
CompileMesh before drawing.

### Properties
#### vertices
Type: `CE::Containers::Vertex3DVector`

The mesh vertices.

#### indices
Type: `CE::Containers::Uint32Vector`

Indices into the vertex list.

### Behaviours
#### Construct
Constructs a new value.

#### Destructor
Destroys the value and releases owned resources.

### Operators
#### =
Return type: `MeshData&`

Signature:
```angelscript
MeshData& in other
```

Implements the `=` operator.


## Transform3D
C++ type: `CE::Renderer::Transform3D`

Flags: `Value`, `AppClassCDAK`, `AppClassAllFloats`

The position, rotation, and scale of an object in 3D.

### Properties
#### position
Type: `Vec3`

The position.

#### rotation
Type: `Vec3`

The rotation around each axis.

#### scale
Type: `Vec3`

The scale along each axis.

### Behaviours
#### Constructor
Constructs a new value.

#### Destructor
Destroys the value and releases owned resources.

### Operators
#### =
Return type: `Transform3D&`

Signature:
```angelscript
Transform3D& in other
```

Implements the `=` operator.


## Transform2D
C++ type: `CE::Renderer::Transform2D`

Flags: `Value`, `AppClassCDAK`, `AppClassAllFloats`

The position, rotation, and scale of an object in 2D.

### Properties
#### position
Type: `Vec2`

The position.

#### rotation
Type: `float`

The rotation.

#### scale
Type: `Vec2`

The scale along each axis.

### Behaviours
#### Constructor
Constructs a new value.

#### Destructor
Destroys the value and releases owned resources.

### Operators
#### =
Return type: `Transform2D&`

Signature:
```angelscript
Transform2D& in other
```

Implements the `=` operator.


## Mat4
C++ type: `glm::mat4`

Flags: `Value`, `AppClassCDAK`

A 4x4 float matrix. The default value is the identity matrix.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
float
```

Constructs a new value.

#### Construct
Signature:
```angelscript
const Mat4& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Methods
#### Transpose
Return type: `Mat4`

Const method

Returns the transpose of the matrix.

**Returns:**

The transposed matrix.

#### Inverse
Return type: `Mat4`

Const method

Returns the inverse. The result is not meaningful if the determinant is zero.

**Returns:**

The inverse matrix.

#### Determinant
Return type: `float`

Const method

Returns the determinant of the matrix.

**Returns:**

The determinant.

#### ToString
Return type: `string`

Const method

Returns a text representation of the matrix.

**Returns:**

The formatted string.

#### SetIdentity
Return type: `void`

Resets the matrix to the identity matrix.

#### Translate
Return type: `void`

Signature:
```angelscript
const Vec3& in
```

Applies a translation to this matrix, in its local space.

**Parameters:**

- `in`: The in value.

#### Scale
Return type: `void`

Signature:
```angelscript
const Vec3& in
```

Applies a scale to this matrix, in its local space.

**Parameters:**

- `in`: The in value.

#### Rotate
Return type: `void`

Signature:
```angelscript
float, const Vec3& in
```

Applies a rotation to this matrix, in its local space. The arguments
are the angle in radians and the rotation axis.

**Parameters:**

- `in`: The in value.

### Operators
#### =
Return type: `Mat4&`

Signature:
```angelscript
const Mat4& in
```

Implements the `=` operator.

#### +
Return type: `Mat4`

Signature:
```angelscript
const Mat4& in
```

Implements the `+` operator.

#### -
Return type: `Mat4`

Signature:
```angelscript
const Mat4& in
```

Implements the `-` operator.

#### *
Return type: `Mat4`

Signature:
```angelscript
const Mat4& in
```

Implements the `*` operator.

#### *
Return type: `Vec4`

Signature:
```angelscript
const Vec4& in
```

Implements the `*` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const Mat4& in
```

Implements the `==` operator.


## CE
## Enums
### ShaderStage
C++ type: `CE::Renderer::ShaderStage`

Specifies a shader stage.

- Vertex: The vertex shader stage.
- Fragment: The fragment shader stage.

#### Values
- `Vertex`: The Vertex value.
- `Fragment`: The Fragment value.

### TextureFlip
C++ type: `CE::Renderer::TextureFlip`

Specifies how a texture is flipped when drawn.

- None: No flip.
- Horizontal: Mirrored left to right.
- Vertical: Mirrored top to bottom.

#### Values
- `None`: The None value.
- `Horizontal`: The Horizontal value.
- `Vertical`: The Vertical value.

### TextureFilter
C++ type: `CE::Renderer::TextureFilter`

Specifies how a texture is sampled when scaled.

- Nearest: Uses the closest pixel, giving sharp edges (good for pixel art).
- Linear: Blends neighbouring pixels, giving smoother results.

#### Values
- `Nearest`: The Nearest value.
- `Linear`: The Linear value.

## Constants
### NoTexture
Type: `Texture`

Value: `0`

A texture handle representing no texture.
