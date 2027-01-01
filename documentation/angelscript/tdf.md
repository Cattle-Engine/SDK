---
title: Typed Data Files
category: Data
subcategory: TDF
tags:
- tdf
- data
- serialization
- config
- bytes
- json-like
order: 61
since: 0.1.0
stability: Stable
---

# Description
TDF is Cattle Engine's typed data-file format. A TDF value can contain a
primitive, bytes, an object, or a uniform array.


# CE

Registration priority: `100`

## TDF
C++ type: `CE::TDF`

Flags: `Value`, `AutoGetFlags`

A typed TDF value, including complete TDF documents.

### Behaviours
#### Construct
Constructs a null TDF value.

#### Destruct
Destroys the TDF value and its contents.

#### Construct
Signature:
```angelscript
bool value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
int value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
uint value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
int64 value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
uint64 value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
float value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
double value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
const string& in value
```

Constructs a new value.

#### Construct
Signature:
```angelscript
array<uint8>@ value
```

Constructs a new value.

### Methods
#### Type
Return type: `TDFValueType`

Const method

Returns the type.

**Returns:**

The resulting `TDFValueType` value.

#### IsNull
Return type: `bool`

Const method

Returns whether null.

**Returns:**

True when the condition is met; otherwise false.

#### IsObject
Return type: `bool`

Const method

Returns whether object.

**Returns:**

True when the condition is met; otherwise false.

#### IsArray
Return type: `bool`

Const method

Returns whether array.

**Returns:**

True when the condition is met; otherwise false.

#### IsString
Return type: `bool`

Const method

Returns whether string.

**Returns:**

True when the condition is met; otherwise false.

#### IsBool
Return type: `bool`

Const method

Returns whether bool.

**Returns:**

True when the condition is met; otherwise false.

#### Size
Return type: `uint64`

Returns the size.

**Returns:**

The resulting `uint64` value.

#### Empty
Return type: `bool`

Const method

Returns the empty.

**Returns:**

The resulting `bool` value.

#### GetBool
Return type: `bool`

Const method

Returns the bool.

**Returns:**

The requested bool.

#### GetInt
Return type: `int`

Const method

Returns the int.

**Returns:**

The requested int.

#### GetUInt
Return type: `uint`

Const method

Returns the uint.

**Returns:**

The requested uint.

#### GetInt64
Return type: `int64`

Const method

Returns the int64.

**Returns:**

The requested int64.

#### GetUInt64
Return type: `uint64`

Const method

Returns the uint64.

**Returns:**

The requested uint64.

#### GetFloat
Return type: `float`

Const method

Returns the float.

**Returns:**

The requested float.

#### GetDouble
Return type: `double`

Const method

Returns the double.

**Returns:**

The requested double.

#### GetString
Return type: `string`

Const method

Returns the string.

**Returns:**

The requested string.

#### Find
Return type: `TDF`

Signature:
```angelscript
const string& in key
```

Const method

Returns the find.

**Parameters:**

- `key`: The key value.

**Returns:**

The resulting `TDF` value.

#### FindPath
Return type: `TDF`

Signature:
```angelscript
const string& in path, int separator = 47
```

Const method

Returns the find path.

**Parameters:**

- `path`: The path value.
- `separator`: The separator value.

**Returns:**

The resulting `TDF` value.

#### ToBytes
Return type: `array<uint8>@`

Const method

Returns the to bytes.

**Returns:**

The resulting `array<uint8>@` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
bool &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
int &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
uint &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
int64 &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
uint64 &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
float &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
double &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
string &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### TryGet
Return type: `bool`

Signature:
```angelscript
array<uint8>@ &out value
```

Const method

Returns the try get.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

#### Value
Return type: `bool`

Signature:
```angelscript
const string& in key, bool fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `bool` value.

#### Value
Return type: `int`

Signature:
```angelscript
const string& in key, int fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `int` value.

#### Value
Return type: `uint`

Signature:
```angelscript
const string& in key, uint fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `uint` value.

#### Value
Return type: `int64`

Signature:
```angelscript
const string& in key, int64 fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `int64` value.

#### Value
Return type: `uint64`

Signature:
```angelscript
const string& in key, uint64 fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `uint64` value.

#### Value
Return type: `float`

Signature:
```angelscript
const string& in key, float fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `float` value.

#### Value
Return type: `double`

Signature:
```angelscript
const string& in key, double fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `double` value.

#### Value
Return type: `string`

Signature:
```angelscript
const string& in key, const string& in fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `string` value.

#### Value
Return type: `array<uint8>@`

Signature:
```angelscript
const string& in key, array<uint8>@ fallback
```

Const method

Returns the value.

**Parameters:**

- `key`: The key value.
- `fallback`: The fallback value.

**Returns:**

The resulting `array<uint8>@` value.

#### At
Return type: `TDF&`

Signature:
```angelscript
const string& in key
```

Returns the at.

**Parameters:**

- `key`: The key value.

**Returns:**

The resulting `TDF&` value.

#### At
Return type: `TDF&`

Signature:
```angelscript
uint64 index
```

Returns the at.

**Parameters:**

- `index`: The index value.

**Returns:**

The resulting `TDF&` value.

#### Contains
Return type: `bool`

Signature:
```angelscript
const string& in key
```

Const method

Returns the contains.

**Parameters:**

- `key`: The key value.

**Returns:**

The resulting `bool` value.

#### Erase
Return type: `bool`

Signature:
```angelscript
const string& in key
```

Returns the erase.

**Parameters:**

- `key`: The key value.

**Returns:**

The resulting `bool` value.

#### Erase
Return type: `void`

Signature:
```angelscript
uint64 index
```

Performs the erase operation.

**Parameters:**

- `index`: The index value.

#### PushBack
Return type: `void`

Signature:
```angelscript
TDF value
```

Performs the push back operation.

**Parameters:**

- `value`: The value value.

#### HasPath
Return type: `bool`

Signature:
```angelscript
const string& in path, int separator = 47
```

Const method

Returns the has path.

**Parameters:**

- `path`: The path value.
- `separator`: The separator value.

**Returns:**

True when the value exists; otherwise false.

#### SetPath
Return type: `TDF&`

Signature:
```angelscript
const string& in path, TDF value, int separator = 47
```

Sets the path.

**Parameters:**

- `path`: The path value.
- `value`: The value value.
- `separator`: The separator value.

**Returns:**

The resulting `TDF&` value.

#### ErasePath
Return type: `bool`

Signature:
```angelscript
const string& in path, int separator = 47
```

Returns the erase path.

**Parameters:**

- `path`: The path value.
- `separator`: The separator value.

**Returns:**

The resulting `bool` value.

### Operators
#### =
Return type: `TDF&`

Signature:
```angelscript
const TDF& in other
```

Implements the `=` operator.

#### []
Return type: `TDF&`

Signature:
```angelscript
const string& in key
```

Implements the `[]` operator.

#### []
Return type: `TDF&`

Signature:
```angelscript
uint64 index
```

Implements the `[]` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const TDF& in other
```

Implements the `==` operator.


## Functions
### MakeNull
Return type: `TDF`

Returns the make null.

**Returns:**

The resulting `TDF` value.

### MakeBool
Return type: `TDF`

Signature:
```angelscript
bool value
```

Returns the make bool.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeInt
Return type: `TDF`

Signature:
```angelscript
int value
```

Returns the make int.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeUInt
Return type: `TDF`

Signature:
```angelscript
uint value
```

Returns the make uint.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeInt64
Return type: `TDF`

Signature:
```angelscript
int64 value
```

Returns the make int64.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeUInt64
Return type: `TDF`

Signature:
```angelscript
uint64 value
```

Returns the make uint64.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeFloat
Return type: `TDF`

Signature:
```angelscript
float value
```

Returns the make float.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeDouble
Return type: `TDF`

Signature:
```angelscript
double value
```

Returns the make double.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeString
Return type: `TDF`

Signature:
```angelscript
const string& in value
```

Returns the make string.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeBytes
Return type: `TDF`

Signature:
```angelscript
array<uint8>@ value
```

Returns the make bytes.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `TDF` value.

### MakeObject
Return type: `TDF`

Returns the make object.

**Returns:**

The resulting `TDF` value.

### MakeObject
Return type: `TDF`

Signature:
```angelscript
array<string>@ keys, array<TDF>@ values
```

Returns the make object.

**Parameters:**

- `keys`: The keys value.
- `values`: The values value.

**Returns:**

The resulting `TDF` value.

### MakeArray
Return type: `TDF`

Returns the make array.

**Returns:**

The resulting `TDF` value.

### MakeArray
Return type: `TDF`

Signature:
```angelscript
array<TDF>@ values
```

Returns the make array.

**Parameters:**

- `values`: The values value.

**Returns:**

The resulting `TDF` value.

### ReadBool
Return type: `bool`

Signature:
```angelscript
const TDF& in value
```

Returns the read bool.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `bool` value.

### ReadInt
Return type: `int`

Signature:
```angelscript
const TDF& in value
```

Returns the read int.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `int` value.

### ReadUInt
Return type: `uint`

Signature:
```angelscript
const TDF& in value
```

Returns the read uint.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `uint` value.

### ReadInt64
Return type: `int64`

Signature:
```angelscript
const TDF& in value
```

Returns the read int64.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `int64` value.

### ReadUInt64
Return type: `uint64`

Signature:
```angelscript
const TDF& in value
```

Returns the read uint64.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `uint64` value.

### ReadFloat
Return type: `float`

Signature:
```angelscript
const TDF& in value
```

Returns the read float.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `float` value.

### ReadDouble
Return type: `double`

Signature:
```angelscript
const TDF& in value
```

Returns the read double.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `double` value.

### ReadString
Return type: `string`

Signature:
```angelscript
const TDF& in value
```

Returns the read string.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `string` value.

### ReadBytes
Return type: `array<uint8>@`

Signature:
```angelscript
const TDF& in value
```

Returns the read bytes.

**Parameters:**

- `value`: The value value.

**Returns:**

The resulting `array<uint8>@` value.

### FromBytes
Return type: `TDF`

Signature:
```angelscript
array<uint8>@ value, uint64 maxDepth = 64
```

Returns the from bytes.

**Parameters:**

- `value`: The value value.
- `maxDepth`: The max depth value.

**Returns:**

The resulting `TDF` value.

### TypeName
Return type: `string`

Signature:
```angelscript
TDFValueType type
```

Returns the type name.

**Parameters:**

- `type`: The type value.

**Returns:**

The resulting `string` value.

### Get
Return type: `TDF`

Signature:
```angelscript
const TDF& in value, const string& in key
```

Returns the .

**Parameters:**

- `value`: The value value.
- `key`: The key value.

**Returns:**

The requested .

### Set
Return type: `void`

Signature:
```angelscript
TDF& out value, const string& in key, const TDF& in child
```

Sets the .

**Parameters:**

- `value`: The value value.
- `key`: The key value.
- `child`: The child value.

### Has
Return type: `bool`

Signature:
```angelscript
const TDF& in value, const string& in key
```

Returns the has.

**Parameters:**

- `value`: The value value.
- `key`: The key value.

**Returns:**

True when the value exists; otherwise false.

### Remove
Return type: `bool`

Signature:
```angelscript
TDF& out value, const string& in key
```

Removes .

**Parameters:**

- `value`: The value value.
- `key`: The key value.

**Returns:**

The resulting `bool` value.

## CE
## Enums
### TDFValueType
C++ type: `CE::TDF::ValueType`

Available values for TDFValue Type.

#### Values
- `Null`: The Null value.
- `Bool`: The Bool value.
- `Int32`: The Int32 value.
- `UInt32`: The UInt32 value.
- `Int64`: The Int64 value.
- `UInt64`: The UInt64 value.
- `Float`: The Float value.
- `Double`: The Double value.
- `String`: The String value.
- `Bytes`: The Bytes value.
- `Object`: The Object value.
- `Array`: The Array value.

## Functions
### Save
Return type: `bool`

Signature:
```angelscript
const TDF& in value, const string& in path
```

Saves a TDF document to a virtual path.

**Parameters:**

- `value`: The value value.
- `path`: The path value.

**Returns:**

The resulting `bool` value.

### Load
Return type: `bool`

Signature:
```angelscript
TDF& out value, const string& in path
```

Loads a TDF document from a virtual path into an existing value.

**Parameters:**

- `value`: The value value.
- `path`: The path value.

**Returns:**

The newly loaded load.
