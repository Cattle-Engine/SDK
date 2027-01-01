---
title: 3D Rendering Types
category: Rendering
subcategory: 3D Types
tags:
- rendering
- 3d
- camera
- cubemap
- model
- mesh
- types
order: 27
since: 0.1.0
stability: Stable
---

# Description
Defines 3D camera, cubemap, model, mesh node, and model instance types used
throughout the 3D renderer.


# CE::Graphics::Render3D

Registration priority: `90`

## CubemapFace
C++ type: `CE::Scripting::Bindings::ASCubemap::Face`

Flags: `Reference`, `NoCount`

The `CubemapFace` value type.

### Methods
#### GetTexture
Return type: `Texture`

Returns the texture.

**Returns:**

The requested texture.

### Operators
#### =
Return type: `CubemapFace&`

Signature:
```angelscript
const Texture& in
```

Implements the `=` operator.

#### =
Return type: `CubemapFace&`

Signature:
```angelscript
const CubemapFace& in
```

Implements the `=` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const CubemapFace& in
```

Implements the `==` operator.


## ModelNode
C++ type: `CE::Renderer::Resources::Model::Node`

Flags: `Value`, `AutoGetFlags`

The `ModelNode` value type.

### Properties
#### Transform
Type: `Mat4`

The Transform property of type `Mat4`.

#### mesh_indices
Type: `CE::Containers::Uint32Vector`

The mesh indices property of type `CE::Containers::Uint32Vector`.

#### children
Type: `CE::Containers::Uint32Vector`

The children property of type `CE::Containers::Uint32Vector`.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
const ModelNode& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Operators
#### =
Return type: `ModelNode&`

Signature:
```angelscript
const ModelNode& in
```

Implements the `=` operator.


## Model
C++ type: `CE::Renderer::Resources::Model`

Flags: `Value`, `AutoGetFlags`

The `Model` value type.

### Properties
#### meshes
Type: `CE::Containers::MeshVector`

The meshes property of type `CE::Containers::MeshVector`.

#### materials
Type: `CE::Containers::MaterialVector`

The materials property of type `CE::Containers::MaterialVector`.

#### mesh_material_indices
Type: `CE::Containers::Uint32Vector`

The mesh material indices property of type `CE::Containers::Uint32Vector`.

#### nodes
Type: `CE::Containers::ModelNodeVector`

The nodes property of type `CE::Containers::ModelNodeVector`.

#### root_node
Type: `uint`

The root node property of type `uint`.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
const Model& in
```

Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Methods
#### SetAllMeshMaterials
Return type: `void`

Signature:
```angelscript
const Material& in
```

Sets the all mesh materials.

**Parameters:**

- `in`: The in value.

### Operators
#### =
Return type: `Model&`

Signature:
```angelscript
const Model& in
```

Implements the `=` operator.


## Cubemap
C++ type: `CE::Scripting::Bindings::ASCubemap`

Flags: `Value`

The `Cubemap` value type.

### Properties
#### right
Type: `CubemapFace`

The right property of type `CubemapFace`.

#### left
Type: `CubemapFace`

The left property of type `CubemapFace`.

#### top
Type: `CubemapFace`

The top property of type `CubemapFace`.

#### bottom
Type: `CubemapFace`

The bottom property of type `CubemapFace`.

#### front
Type: `CubemapFace`

The front property of type `CubemapFace`.

#### back
Type: `CubemapFace`

The back property of type `CubemapFace`.

### Behaviours
#### Construct
Constructs a new value.

#### Construct
Signature:
```angelscript
const Texture& in left, const Texture& in right = NoTexture, const Texture& in top = NoTexture, const Texture& in bottom = NoTexture, const Texture& in front = NoTexture, const Texture& in back = NoTexture
```

Constructs a new value.

#### Destructor
Destroys the value and releases owned resources.

### Operators
#### =
Return type: `Cubemap&`

Signature:
```angelscript
Cubemap& in
```

Implements the `=` operator.


## Camera3D
C++ type: `CE::Renderer::Camera3D`

Flags: `Value`, `AutoGetFlags`

The `Camera3D` value type.

### Properties
#### position
Type: `Vec3`

The position property of type `Vec3`.

#### rotation
Type: `Vec3`

The rotation property of type `Vec3`.

#### target
Type: `Vec3`

The target property of type `Vec3`.

#### up
Type: `Vec3`

The up property of type `Vec3`.

#### fov
Type: `float`

The fov property of type `float`.

#### near_clip
Type: `float`

The near clip property of type `float`.

#### far_clip
Type: `float`

The far clip property of type `float`.

#### ortho_size
Type: `float`

The ortho size property of type `float`.

#### aspect_override
Type: `float`

The aspect override property of type `float`.

#### use_target
Type: `bool`

The use target property of type `bool`.

#### projection_mode
Type: `Camera3DProjectionMode`

The projection mode property of type `Camera3DProjectionMode`.

### Behaviours
#### Construct
Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.


## CE::Graphics::Render3D
## Enums
### Camera3DProjectionMode
C++ type: `CE::Renderer::Camera3D::ProjectionMode`

Available values for Camera3 DProjection Mode.

#### Values
- `Perspective`: The Perspective value.
- `Orthographic`: The Orthographic value.
