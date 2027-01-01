---
title: Animated Textures
category: Rendering
subcategory: Rendering
tags:
- graphics
- rendering
- 2d
- animation
- animated-texture
- sprite
- playback
order: 24
since: 0.1.0
stability: Stable
---

# Description
Provides functionality for loading 2D animations and controlling their
playback and appearance.

Load an animation definition with Load, then use CreateInstance to get an
AnimationInstance that can be controlled independently.


# CE::Graphics::Render2D::AnimatedTextures

## AnimationInstance
C++ type: `CE::Assets::Animations::AnimationInstanceHandle`

Flags: `Value`, `POD`, `AppClass`, `AppClassAllInts`

A handle to an animation instance.

### Properties
#### index
Type: `uint`

The index part of the handle.

#### generation
Type: `uint`

The generation part of the handle.

### Methods
#### IsValid
Return type: `bool`

Const method

Returns whether the handle is valid.

**Returns:**

true if the handle is valid; otherwise false.



## Functions
### Load
Return type: `bool`

Signature:
```angelscript
const string& in name, const string& in path
```

Loads an animation definition from the VFS.

**Parameters:**

- `name`: The name used to refer to the animation.

- `path`: The VFS path of the animation definition.


**Returns:**

true if the animation was loaded; otherwise false.


### Unload
Return type: `bool`

Signature:
```angelscript
const string& in name
```

Unloads an animation and invalidates its active instances.

**Parameters:**

- `name`: The name of the animation to unload.


**Returns:**

true if the animation was unloaded; otherwise false.


### IsLoaded
Return type: `bool`

Signature:
```angelscript
const string& in name
```

Returns whether an animation is loaded.

**Parameters:**

- `name`: The name of the animation to check.


**Returns:**

true if the animation is loaded; otherwise false.


### CreateInstance
Return type: `AnimationInstance`

Signature:
```angelscript
const string& in animation_name
```

Creates an instance of a loaded animation.

**Parameters:**

- `animation_name`: The name of the animation to create an instance of.


**Returns:**

A handle to the new instance.


### DestroyInstance
Return type: `bool`

Signature:
```angelscript
const AnimationInstance& in instance
```

Destroys an animation instance.

**Parameters:**

- `instance`: The instance to destroy.


**Returns:**

true if the instance was destroyed; otherwise false.


### IsInstanceValid
Return type: `bool`

Signature:
```angelscript
const AnimationInstance& in instance
```

Returns whether the animation manager considers an instance valid.

**Parameters:**

- `instance`: The instance to check.


**Returns:**

true if the instance is valid; otherwise false.


### Play
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

Plays an animation instance.

**Parameters:**

- `instance`: The instance to play.


### Pause
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

Pauses an animation instance. Keeps the current frame

**Parameters:**

- `instance`: The instance to pause.


### Stop
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

Stops an animation instance. Sets the current frame to 0

**Parameters:**

- `instance`: The instance to stop.


### Restart
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

Restarts an animation instance.

**Parameters:**

- `instance`: The instance to restart.


### Seek
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, uint frame
```

Moves an animation instance to a specific frame.

**Parameters:**

- `instance`: The instance to seek.

- `frame`: The frame to move to.


### SetLooping
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, bool loop
```

Sets whether an animation instance loops.

**Parameters:**

- `instance`: The instance to change.

- `loop`: Set to true to loop the animation or false to play it without looping.


### SetPlaybackSpeed
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float speed
```

Sets the playback speed of an animation instance.

**Parameters:**

- `instance`: The instance to change.

- `speed`: The playback speed.


### SetPosition
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float x, float y
```

Sets the position of an animation instance.

**Parameters:**

- `instance`: The instance to move.

- `x`: The x position.

- `y`: The y position.


### SetRotation
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float rotation
```

Sets the rotation of an animation instance.

**Parameters:**

- `instance`: The instance to rotate.

- `rotation`: The rotation to apply.


### SetTransform
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, float x, float y, float rotation
```

Sets the position and rotation of an animation instance in one call.

**Parameters:**

- `instance`: The instance to change.

- `x`: The x position.

- `y`: The y position.

- `rotation`: The rotation to apply.


### SetTint
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, const Colour& in tint
```

Sets the tint colour of an animation instance.

**Parameters:**

- `instance`: The instance to tint.

- `tint`: The tint colour.


### SetAutoRender
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance, bool enabled
```

Enables or disables automatic rendering of an animation instance.

**Parameters:**

- `instance`: The instance to change.

- `enabled`: Set to true to render the instance automatically.


### DrawFrame
Return type: `void`

Signature:
```angelscript
const AnimationInstance& in instance
```

Draws the current frame, regardless of auto-render mode.

**Parameters:**

- `instance`: The instance to draw.
