---
title: Rendering Resources
category: Rendering
subcategory: Resources
tags:
- rendering
- material
- texture
- shader
- gpu
- resources
order: 29
since: 0.1.0
stability: Stable
---

# Description
Manages materials, textures, shaders, shader programs, and GPU resources.
Scripts can create, load, configure, bind, and unload rendering resources.


# CE::Graphics

Registration priority: `90`

## CE::Graphics::Materials
### CreateMaterial
Return type: `Material`

Signature:
```angelscript
const Texture& in texture
```

Creates a material with a texture. If the texture could not be found it is an error texture

**Parameters:**

- `texture`: The texture value.

**Returns:**

The newly created create material.

### CreateMaterial
Return type: `Material`

Creates a material without the need for a texture

**Returns:**

The newly created create material.

### DestroyMaterial
Return type: `void`

Signature:
```angelscript
const Material& in handle
```

Destroys material.

**Parameters:**

- `handle`: The handle value.

### SetMaterialAlbedo
Return type: `void`

Signature:
```angelscript
const Material& in handle, const Texture& in texture
```

Sets the material albedo.

**Parameters:**

- `handle`: The handle value.
- `texture`: The texture value.

### SetMaterialTint
Return type: `void`

Signature:
```angelscript
const Material& in handle, const Colour& in colour
```

Sets the material tint.

**Parameters:**

- `handle`: The handle value.
- `colour`: The colour value.

### SetMaterialRoughness
Return type: `void`

Signature:
```angelscript
const Material& in handle, const float& in roughness
```

Sets the material roughness.

**Parameters:**

- `handle`: The handle value.
- `roughness`: The roughness value.

### SetMaterialMetallic
Return type: `void`

Signature:
```angelscript
const Material& in handle, const float& in metallic
```

Sets the material metallic.

**Parameters:**

- `handle`: The handle value.
- `metallic`: The metallic value.

### MaterialExists
Return type: `bool`

Signature:
```angelscript
const Material& in handle
```

Returns whether material exists.

**Parameters:**

- `handle`: The handle value.

**Returns:**

The resulting `bool` value.

### SetMaterialShader
Return type: `void`

Signature:
```angelscript
const Material& in, const Shader& in
```

Sets the material shader.

**Parameters:**

- `in`: The in value.

### SetMaterialEmissionColour
Return type: `bool`

Signature:
```angelscript
const Material& in material, const Colour& in colour
```

Sets the colour of the emission. Returns false on error.

**Parameters:**

- `material`: The material value.
- `colour`: The colour value.

**Returns:**

The resulting `bool` value.

### SetMaterialEmissionStrength
Return type: `bool`

Signature:
```angelscript
const Material& in material, const float strength
```

Sets the strength of an emission.

**Parameters:**

- `material`: The material value.
- `strength`: The strength value.

**Returns:**

The resulting `bool` value.

### SetMaterialEmissionTexture
Return type: `bool`

Signature:
```angelscript
const Material& in material, const Texture& in texture
```

Sets the texture of an emission texture. Returns false on a fail (eg an invalid texture handle)

**Parameters:**

- `material`: The material value.
- `texture`: The texture value.

**Returns:**

The resulting `bool` value.

## CE::Graphics::Textures
### LoadTexture
Return type: `CE::Texture`

Signature:
```angelscript
const string& in path
```

Loads texture.

**Parameters:**

- `path`: The path value.

**Returns:**

The newly loaded load texture.

### UnloadTexture
Return type: `void`

Signature:
```angelscript
const Texture& in texture
```

Unloads texture.

**Parameters:**

- `texture`: The texture value.

### TextureExists
Return type: `bool`

Signature:
```angelscript
const Texture& in texture
```

Returns whether texture exists.

**Parameters:**

- `texture`: The texture value.

**Returns:**

The resulting `bool` value.

## CE::Graphics::Shaders
### CreateProgram
Return type: `void`

Signature:
```angelscript
Shader& out shader
```

Creates program.

**Parameters:**

- `shader`: The shader value.

### LoadShader
Return type: `Shader`

Signature:
```angelscript
const string& in filepath, int fragment_sampler_count = 4
```

Loads shader.

**Parameters:**

- `filepath`: The filepath value.
- `fragment_sampler_count`: The fragment sampler count value.

**Returns:**

The newly loaded load shader.

### LoadStage
Return type: `bool`

Signature:
```angelscript
const Shader& in, const string& in, const ShaderStage& in, int sampler_count = 4
```

Loads stage.

**Parameters:**

- `in`: The in value.
- `sampler_count`: The sampler count value.

**Returns:**

The newly loaded load stage.

### UseDefaultStage
Return type: `bool`

Signature:
```angelscript
const Shader& in, const ShaderStage& in
```

Returns the use default stage.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### CompileShader
Return type: `bool`

Signature:
```angelscript
const Shader& in
```

Returns the compile shader.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### BindShader
Return type: `bool`

Signature:
```angelscript
const Shader& in
```

Returns the bind shader.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### UnbindShader
Return type: `void`

Provides the function binding.

### ShaderExists
Return type: `bool`

Signature:
```angelscript
const Shader& in
```

Returns whether shader exists.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### UnloadShader
Return type: `void`

Signature:
```angelscript
const Shader& in
```

Unloads shader.

**Parameters:**

- `in`: The in value.

### UnloadAllShaders
Return type: `void`

Unloads all shaders.

### SetFloat
Return type: `void`

Signature:
```angelscript
const string& in, float
```

Sets the float.

**Parameters:**

- `in`: The in value.

### SetVec2
Return type: `void`

Signature:
```angelscript
const string& in, const Vec2& in
```

Sets the vec2.

**Parameters:**

- `in`: The in value.

### SetVec3
Return type: `void`

Signature:
```angelscript
const string& in, const Vec3& in
```

Sets the vec3.

**Parameters:**

- `in`: The in value.

### SetVec4
Return type: `void`

Signature:
```angelscript
const string& in, const Vec4& in
```

Sets the vec4.

**Parameters:**

- `in`: The in value.

### SetMat4
Return type: `void`

Signature:
```angelscript
const string& in, const Mat4& in
```

Sets the mat4.

**Parameters:**

- `in`: The in value.

### SetInt
Return type: `void`

Signature:
```angelscript
const string& in, const int
```

Sets the int.

**Parameters:**

- `in`: The in value.
- `int`: The int value.

### SetTexture
Return type: `bool`

Signature:
```angelscript
const string& in, const Texture& in, int slot = 0
```

Sets the texture.

**Parameters:**

- `in`: The in value.
- `slot`: The slot value.

**Returns:**

The resulting `bool` value.
