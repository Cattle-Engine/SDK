---
title: 3D Primitive Models
category: Rendering
subcategory: 3D Primitives
tags:
- rendering
- 3d
- primitives
- mesh
- model
order: 28
since: 0.1.0
stability: Stable
---

# Description
Creates common primitive mesh data for cubes, planes, spheres, capsules,
cylinders, toruses, cones, and other mesh helpers.


# CE::Graphics::Render3D::Primitives

## Functions
### CreateCube
Return type: `MeshData`

Signature:
```angelscript
const Vec3 size = Vec3(1.0f, 1.0f, 1.0f)
```

Creates a 3D cube mesh

**Parameters:**

- `size`: The size value.

**Returns:**

The newly created create cube.

### CreateCube
Return type: `MeshData`

Signature:
```angelscript
const Vec3 size, const Colour colour
```

Creates a 3D cube mesh with colour

**Parameters:**

- `size`: The size value.
- `colour`: The colour value.

**Returns:**

The newly created create cube.

### CreatePlane
Return type: `MeshData`

Signature:
```angelscript
const Vec2 size = Vec2(1.0f, 1.0f)
```

Creates a 3D plane mesh

**Parameters:**

- `size`: The size value.

**Returns:**

The newly created create plane.

### CreatePlane
Return type: `MeshData`

Signature:
```angelscript
const Vec2 size, const Colour colour
```

Creates a 3D plane mesh with colour

**Parameters:**

- `size`: The size value.
- `colour`: The colour value.

**Returns:**

The newly created create plane.

### CreateSphere
Return type: `MeshData`

Signature:
```angelscript
float radius = 0.5f, int segments = 16, int rings = 16
```

Creates a 3D sphere

**Parameters:**

- `radius`: The radius value.
- `segments`: The segments value.
- `rings`: The rings value.

**Returns:**

The newly created create sphere.

### CreateSphere
Return type: `MeshData`

Signature:
```angelscript
float radius, int segments, int rings, Colour colour
```

Creates a 3D sphere with colour

**Parameters:**

- `radius`: The radius value.
- `segments`: The segments value.
- `rings`: The rings value.
- `colour`: The colour value.

**Returns:**

The newly created create sphere.

### CreateCapsule
Return type: `MeshData`

Signature:
```angelscript
float radius = 0.5f, float height = 1.0f, int segments = 16
```

Creates a 3D capsule mesh

**Parameters:**

- `radius`: The radius value.
- `height`: The height value.
- `segments`: The segments value.

**Returns:**

The newly created create capsule.

### CreateCapsule
Return type: `MeshData`

Signature:
```angelscript
float radius, float height, int segments, Colour colour
```

Creates a 3D capsule mesh with colour

**Parameters:**

- `radius`: The radius value.
- `height`: The height value.
- `segments`: The segments value.
- `colour`: The colour value.

**Returns:**

The newly created create capsule.

### CreateCylinder
Return type: `MeshData`

Signature:
```angelscript
float radius = 0.5f, float height = 1.0f, int segments = 16
```

Creates a 3D cylinder mesh

**Parameters:**

- `radius`: The radius value.
- `height`: The height value.
- `segments`: The segments value.

**Returns:**

The newly created create cylinder.

### CreateCylinder
Return type: `MeshData`

Signature:
```angelscript
float radius, float height, int segments, Colour colour
```

Creates a 3D cylinder mesh with colour

**Parameters:**

- `radius`: The radius value.
- `height`: The height value.
- `segments`: The segments value.
- `colour`: The colour value.

**Returns:**

The newly created create cylinder.

### CreateTorus
Return type: `MeshData`

Signature:
```angelscript
float radius = 1.0f, float tubeRadius = 0.25f, int segments = 24, int tubeSegments = 12
```

Creates a 3D torus mesh

**Parameters:**

- `radius`: The radius value.
- `tubeRadius`: The tube radius value.
- `segments`: The segments value.
- `tubeSegments`: The tube segments value.

**Returns:**

The newly created create torus.

### CreateTorus
Return type: `MeshData`

Signature:
```angelscript
float radius, float tubeRadius, int segments, int tubeSegments, Colour colour
```

Creates a 3D torus mesh

**Parameters:**

- `radius`: The radius value.
- `tubeRadius`: The tube radius value.
- `segments`: The segments value.
- `tubeSegments`: The tube segments value.
- `colour`: The colour value.

**Returns:**

The newly created create torus.

### CreateCone
Return type: `MeshData`

Signature:
```angelscript
float radius = 0.5f, float height = 1.0f, int segments = 16
```

Creates a 3D cone mesh

**Parameters:**

- `radius`: The radius value.
- `height`: The height value.
- `segments`: The segments value.

**Returns:**

The newly created create cone.

### CreateCone
Return type: `MeshData`

Signature:
```angelscript
float radius, float height, int segments, Colour colour
```

Creates a 3D cone mesh

**Parameters:**

- `radius`: The radius value.
- `height`: The height value.
- `segments`: The segments value.
- `colour`: The colour value.

**Returns:**

The newly created create cone.

### SetMeshColour
Return type: `void`

Signature:
```angelscript
MeshData& in mesh, const Colour colour
```

Sets the colour of a mesh

**Parameters:**

- `mesh`: The mesh value.
- `colour`: The colour value.
