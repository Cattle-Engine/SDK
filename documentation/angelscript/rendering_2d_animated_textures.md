# CE::Graphics::Render2D::AnimatedTextures

## AnimationInstance
C++ type: `CE::Assets::Animations::AnimationInstanceHandle`

Flags: `Value`, `POD`, `AppClass`, `AppClassAllInts`

A handle to an animation instance.

### Properties
#### index
Type: `uint`

#### generation
Type: `uint`

### Methods
#### IsValid
Return type: `bool`

Const method

No description given


## Functions
### Load
Return type: `bool`

Signature:
```angelscript
const string& in name, const string& in path
```

Loads an animation definition from the VFS.

### Unload
Return type: `bool`

Signature:
```angelscript
const string& in name
```

Unloads an animation and invalidates its active instances.

### IsLoaded
Return type: `bool`

Signature:
```angelscript
const string& in name
```

No description given

### CreateInstance
Return type: `AnimationInstance`

Signature:
```angelscript
const string& in animation_name
```

No description given

### DestroyInstance
Return type: `bool`

Signature:
```angelscript
const AnimationInstance& in instance
```

No description given

### IsInstanceValid
Return type: `bool`

Signature:
```angelscript
const AnimationInstance& in instance
```

No description given

### Play
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

No description given

### Pause
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

No description given

### Stop
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

No description given

### Restart
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

No description given

### Seek
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, uint frame
```

No description given

### SetLooping
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, bool loop
```

No description given

### SetPlaybackSpeed
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float speed
```

No description given

### SetPosition
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float x, float y
```

No description given

### SetRotation
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float rotation
```

No description given

### SetTransform
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float x, float y, float rotation
```

No description given

### SetTint
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, const Colour& in tint
```

No description given

### SetAutoRender
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, bool enabled
```

No description given

### DrawFrame
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

Draws the current frame regardless of auto-render mode.
