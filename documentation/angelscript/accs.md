---
title: Actor Component System
category: ECS
subcategory: Actor Components
tags:
- actor
- component
- system
- ecs
- transform
- serialization
order: 10
since: 0.1.0
stability: Stable
---

# Description
Provides the Cattle Engine actor-component-system types used for registering
components and systems and for organizing ECS frame updates.


# CE::ACCS

Registration priority: `10`

## ActorHandle
C++ type: `CE::ACCS::ActorHandle`

Flags: `Value`, `POD`, `AppClass`, `AppClassAllInts`

Stable handle that identifies an actor and distinguishes reused actor slots.

### Properties
#### index
Type: `uint`

The index property of type `uint`.

#### generation
Type: `uint`

The generation property of type `uint`.

### Methods
#### IsValid
Return type: `bool`

Const method

Returns whether valid.

**Returns:**

True when the condition is met; otherwise false.


## ComponentID
C++ type: `CE::ACCS::ComponentID`

Flags: `Value`, `POD`, `AppClass`, `AppClassAllInts`

The `ComponentID` value type.

### Properties
#### index
Type: `uint`

The index property of type `uint`.

#### generation
Type: `uint`

The generation property of type `uint`.

### Methods
#### IsValid
Return type: `bool`

Const method

Returns whether valid.

**Returns:**

True when the condition is met; otherwise false.


## Transform
C++ type: `CE::ACCS::Components::Transform`

Flags: `Reference`, `NoCount`

The `Transform` value type.

### Properties
#### transform_3d
Type: `Transform3D`

The transform 3d property of type `Transform3D`.

#### transform_2d
Type: `Transform2D`

The transform 2d property of type `Transform2D`.


## CE::ACCS
## Enums
### FrameUpdateType
C++ type: `CE::ACCS::FrameUpdateType`

Identifies the engine phase in which an ECS system is updated.

#### Values
- `None`: The None value.
- `Logic`: The Logic value.
- `Render2D`: The Render2 D value.
- `Render3D`: The Render3 D value.
- `ImGui`: The Im Gui value.

### LoadResult
C++ type: `CE::ACCS::LoadResult`

Result of loading a serialized actor or component.

#### Values
- `Ok`: The Ok value.
- `Partial`: The Partial value.
- `Failed`: The Failed value.

## Interfaces
### IComponent
Provides the interface binding.

### ISystem
Returns whether stem.

#### Methods
```angelscript
void Update(float dt, FrameUpdateType phase)
```

## External Functions
### CreateActor
Return type: `ActorHandle`

Creates actor.

**Returns:**

The newly created create actor.

### DestroyActor
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in
```

Destroys actor.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### IsActorAlive
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in
```

Returns whether actor alive.

**Parameters:**

- `in`: The in value.

**Returns:**

True when the condition is met; otherwise false.

### GetActors
Return type: `array<ActorHandle>@`

Returns the actors.

**Returns:**

The requested actors.

### SetActorName
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Sets the actor name.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### GetActorName
Return type: `string`

Signature:
```angelscript
const ActorHandle &in
```

Returns the actor name.

**Parameters:**

- `in`: The in value.

**Returns:**

The requested actor name.

### SetActorActive
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, bool
```

Sets the actor active.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### IsActorActive
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in
```

Returns whether actor active.

**Parameters:**

- `in`: The in value.

**Returns:**

True when the condition is met; otherwise false.

### AddActorTag
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Adds actor tag.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### RemoveActorTag
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Removes actor tag.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### HasActorTag
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Returns the has actor tag.

**Parameters:**

- `in`: The in value.

**Returns:**

True when the value exists; otherwise false.

### GetActorTags
Return type: `array<string>@`

Signature:
```angelscript
const ActorHandle &in
```

Returns the actor tags.

**Parameters:**

- `in`: The in value.

**Returns:**

The requested actor tags.

### RegisterComponent
Return type: `bool`

Signature:
```angelscript
const string &in name, IComponent@ component
```

Returns the register component.

**Parameters:**

- `name`: The name value.
- `component`: The component value.

**Returns:**

The resulting `bool` value.

### AddComponent
Return type: `ComponentID`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Adds component.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `ComponentID` value.

### AddComponent
Return type: `ComponentID`

Signature:
```angelscript
const ActorHandle &in, IComponent@
```

Adds component.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `ComponentID` value.

### HasComponent
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Returns the has component.

**Parameters:**

- `in`: The in value.

**Returns:**

True when the value exists; otherwise false.

### HasComponent
Return type: `bool`

Signature:
```angelscript
const ComponentID &in
```

Returns the has component.

**Parameters:**

- `in`: The in value.

**Returns:**

True when the value exists; otherwise false.

### RemoveComponent
Return type: `bool`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Removes component.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### RemoveComponent
Return type: `bool`

Signature:
```angelscript
const ComponentID &in
```

Removes component.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### GetComponent
Return type: `ref`

Signature:
```angelscript
const ActorHandle &in, const string &in
```

Returns the component.

**Parameters:**

- `in`: The in value.

**Returns:**

The requested component.

### GetComponent
Return type: `ref`

Signature:
```angelscript
const ComponentID &in
```

Returns the component.

**Parameters:**

- `in`: The in value.

**Returns:**

The requested component.

### GetComponentName
Return type: `string`

Signature:
```angelscript
const ComponentID &in
```

Returns the component name.

**Parameters:**

- `in`: The in value.

**Returns:**

The requested component name.

### GetComponents
Return type: `array<ComponentID>@`

Signature:
```angelscript
const ActorHandle &in
```

Returns the components.

**Parameters:**

- `in`: The in value.

**Returns:**

The requested components.

### SaveWorld
Return type: `bool`

Signature:
```angelscript
const string &in
```

Returns the save world.

**Parameters:**

- `in`: The in value.

**Returns:**

The resulting `bool` value.

### LoadWorld
Return type: `LoadResult`

Signature:
```angelscript
const string &in
```

Loads world.

**Parameters:**

- `in`: The in value.

**Returns:**

The newly loaded load world.

### RegisterSystem
Return type: `void`

Signature:
```angelscript
FrameUpdateType, ISystem@
```

Performs the register system operation.
