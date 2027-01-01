---
title: 3D Rendering
category: Rendering
subcategory: Rendering
tags:
- graphics
- rendering
- 3d
- model
- mesh
- skybox
- camera
order: 23
since: 0.1.0
stability: Stable
---

# Description
Provides functionality for drawing models and meshes, setting the skybox,
and controlling the 3D camera.

MeshData must be compiled into a Mesh with CompileMesh before it can be
drawn.


# CE::Graphics::Render3D

Registration priority: `89`

## Functions
### SetSkybox
Return type: `void`

Signature:
```angelscript
const Cubemap& in skybox
```

Sets a cubemap to be the skybox.

A face with NoTexture uses the clear colour instead.

**Parameters:**

- `skybox`: The cubemap to use as the skybox.


### DrawModel
Return type: `void`

Signature:
```angelscript
const Model& in model, const Transform3D& in transform
```

Draws a model using the given transform.

**Parameters:**

- `model`: The model to draw.

- `transform`: The transform to draw the model with.


### DestroyModel
Return type: `void`

Signature:
```angelscript
Model& in model
```

Destroys a model in one call.

**Parameters:**

- `model`: The model to destroy.


### LoadModel
Return type: `Model`

Signature:
```angelscript
const string& in model_path
```

Loads a model, such as a glTF or FBX file, from the VFS.

**Parameters:**

- `model_path`: The VFS path of the model file.


**Returns:**

The loaded model.


### Set3DCameraPos
Return type: `void`

Signature:
```angelscript
const Transform3D& in transform
```

Sets the 3D camera's position, rotation, and scale.

**Parameters:**

- `transform`: The transform to apply to the camera.


### SetCamera3D
Return type: `void`

Signature:
```angelscript
Camera3D& in camera
```

Sets the 3D camera and updates its position.

**Parameters:**

- `camera`: The camera to use.


### CompileMesh
Return type: `Mesh`

Signature:
```angelscript
MeshData& in mesh_data
```

Compiles MeshData into a Mesh that the GPU can draw.

**Parameters:**

- `mesh_data`: The mesh data to compile.


**Returns:**

A handle to the compiled mesh.


### DrawMesh
Return type: `void`

Signature:
```angelscript
const Mesh& in mesh, const Transform3D& in transform, const Material& in material, bool error_texture = false
```

Draws a compiled mesh using a transform and material.

**Parameters:**

- `mesh`: The mesh to draw.

- `transform`: The transform to draw the mesh with.

- `material`: The material to draw the mesh with.

- `error_texture`: Whether to use the error texture if the material's albedo is missing.
Defaults to false.


### DrawMesh
Return type: `void`

Signature:
```angelscript
const Mesh& in mesh, const Mat4& in transform, const Material& in material, bool error_texture = false
```

Draws a compiled mesh using a transformation matrix and material.

**Parameters:**

- `mesh`: The mesh to draw.

- `transform`: The transformation matrix to draw the mesh with.

- `material`: The material to draw the mesh with.

- `error_texture`: Whether to use the error texture if the material's albedo is missing.
Defaults to false.


### DestroyMesh
Return type: `void`

Signature:
```angelscript
const Mesh& in mesh
```

Destroys a compiled mesh.

**Parameters:**

- `mesh`: The mesh to destroy.
