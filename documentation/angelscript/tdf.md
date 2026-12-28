# Description
TDF is CE's typed data-file format. A TDF value can contain a primitive, bytes, an
object, or a uniform array.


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

No description given

#### Construct
Signature:
```angelscript
int value
```

No description given

#### Construct
Signature:
```angelscript
uint value
```

No description given

#### Construct
Signature:
```angelscript
int64 value
```

No description given

#### Construct
Signature:
```angelscript
uint64 value
```

No description given

#### Construct
Signature:
```angelscript
float value
```

No description given

#### Construct
Signature:
```angelscript
double value
```

No description given

#### Construct
Signature:
```angelscript
const string& in value
```

No description given

#### Construct
Signature:
```angelscript
array<uint8>@ value
```

No description given

### Methods
#### Type
Return type: `TDFValueType`

Const method

No description given

#### IsNull
Return type: `bool`

Const method

No description given

#### IsObject
Return type: `bool`

Const method

No description given

#### IsArray
Return type: `bool`

Const method

No description given

#### IsString
Return type: `bool`

Const method

No description given

#### IsBool
Return type: `bool`

Const method

No description given

#### Size
Return type: `uint64`

No description given

#### Empty
Return type: `bool`

Const method

No description given

#### GetBool
Return type: `bool`

Const method

No description given

#### GetInt
Return type: `int`

Const method

No description given

#### GetUInt
Return type: `uint`

Const method

No description given

#### GetInt64
Return type: `int64`

Const method

No description given

#### GetUInt64
Return type: `uint64`

Const method

No description given

#### GetFloat
Return type: `float`

Const method

No description given

#### GetDouble
Return type: `double`

Const method

No description given

#### GetString
Return type: `string`

Const method

No description given

#### Find
Return type: `TDF`

Signature:
```angelscript
const string& in key
```

Const method

No description given

#### FindPath
Return type: `TDF`

Signature:
```angelscript
const string& in path, int separator = 47
```

Const method

No description given

#### ToBytes
Return type: `array<uint8>@`

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
bool &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
int &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
uint &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
int64 &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
uint64 &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
float &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
double &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
string &out value
```

Const method

No description given

#### TryGet
Return type: `bool`

Signature:
```angelscript
array<uint8>@ &out value
```

Const method

No description given

#### Value
Return type: `bool`

Signature:
```angelscript
const string& in key, bool fallback
```

Const method

No description given

#### Value
Return type: `int`

Signature:
```angelscript
const string& in key, int fallback
```

Const method

No description given

#### Value
Return type: `uint`

Signature:
```angelscript
const string& in key, uint fallback
```

Const method

No description given

#### Value
Return type: `int64`

Signature:
```angelscript
const string& in key, int64 fallback
```

Const method

No description given

#### Value
Return type: `uint64`

Signature:
```angelscript
const string& in key, uint64 fallback
```

Const method

No description given

#### Value
Return type: `float`

Signature:
```angelscript
const string& in key, float fallback
```

Const method

No description given

#### Value
Return type: `double`

Signature:
```angelscript
const string& in key, double fallback
```

Const method

No description given

#### Value
Return type: `string`

Signature:
```angelscript
const string& in key, const string& in fallback
```

Const method

No description given

#### Value
Return type: `array<uint8>@`

Signature:
```angelscript
const string& in key, array<uint8>@ fallback
```

Const method

No description given

#### At
Return type: `TDF&`

Signature:
```angelscript
const string& in key
```

No description given

#### At
Return type: `TDF&`

Signature:
```angelscript
uint64 index
```

No description given

#### Contains
Return type: `bool`

Signature:
```angelscript
const string& in key
```

Const method

No description given

#### Erase
Return type: `bool`

Signature:
```angelscript
const string& in key
```

No description given

#### Erase
Return type: `void`

Signature:
```angelscript
uint64 index
```

No description given

#### PushBack
Return type: `void`

Signature:
```angelscript
TDF value
```

No description given

#### HasPath
Return type: `bool`

Signature:
```angelscript
const string& in path, int separator = 47
```

Const method

No description given

#### SetPath
Return type: `TDF&`

Signature:
```angelscript
const string& in path, TDF value, int separator = 47
```

No description given

#### ErasePath
Return type: `bool`

Signature:
```angelscript
const string& in path, int separator = 47
```

No description given

### Operators
#### =
Return type: `TDF&`

Signature:
```angelscript
const TDF& in other
```

No description given

#### []
Return type: `TDF&`

Signature:
```angelscript
const string& in key
```

No description given

#### []
Return type: `TDF&`

Signature:
```angelscript
uint64 index
```

No description given

#### ==
Return type: `bool`

Signature:
```angelscript
const TDF& in other
```

No description given


## Functions
### MakeNull
Return type: `TDF`

No description given

### MakeBool
Return type: `TDF`

Signature:
```angelscript
bool value
```

No description given

### MakeInt
Return type: `TDF`

Signature:
```angelscript
int value
```

No description given

### MakeUInt
Return type: `TDF`

Signature:
```angelscript
uint value
```

No description given

### MakeInt64
Return type: `TDF`

Signature:
```angelscript
int64 value
```

No description given

### MakeUInt64
Return type: `TDF`

Signature:
```angelscript
uint64 value
```

No description given

### MakeFloat
Return type: `TDF`

Signature:
```angelscript
float value
```

No description given

### MakeDouble
Return type: `TDF`

Signature:
```angelscript
double value
```

No description given

### MakeString
Return type: `TDF`

Signature:
```angelscript
const string& in value
```

No description given

### MakeBytes
Return type: `TDF`

Signature:
```angelscript
array<uint8>@ value
```

No description given

### MakeObject
Return type: `TDF`

No description given

### MakeObject
Return type: `TDF`

Signature:
```angelscript
array<string>@ keys, array<TDF>@ values
```

No description given

### MakeArray
Return type: `TDF`

No description given

### MakeArray
Return type: `TDF`

Signature:
```angelscript
array<TDF>@ values
```

No description given

### ReadBool
Return type: `bool`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadInt
Return type: `int`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadUInt
Return type: `uint`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadInt64
Return type: `int64`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadUInt64
Return type: `uint64`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadFloat
Return type: `float`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadDouble
Return type: `double`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadString
Return type: `string`

Signature:
```angelscript
const TDF& in value
```

No description given

### ReadBytes
Return type: `array<uint8>@`

Signature:
```angelscript
const TDF& in value
```

No description given

### FromBytes
Return type: `TDF`

Signature:
```angelscript
array<uint8>@ value, uint64 maxDepth = 64
```

No description given

### TypeName
Return type: `string`

Signature:
```angelscript
TDFValueType type
```

No description given

### Get
Return type: `TDF`

Signature:
```angelscript
const TDF& in value, const string& in key
```

No description given

### Set
Return type: `void`

Signature:
```angelscript
TDF& out value, const string& in key, const TDF& in child
```

No description given

### Has
Return type: `bool`

Signature:
```angelscript
const TDF& in value, const string& in key
```

No description given

### Remove
Return type: `bool`

Signature:
```angelscript
TDF& out value, const string& in key
```

No description given

## CE
## Enums
### TDFValueType
C++ type: `CE::TDF::ValueType`

No description given

Values:

- `Null`
- `Bool`
- `Int32`
- `UInt32`
- `Int64`
- `UInt64`
- `Float`
- `Double`
- `String`
- `Bytes`
- `Object`
- `Array`

## Functions
### Save
Return type: `bool`

Signature:
```angelscript
const TDF& in value, const string& in path
```

Saves a TDF document to a virtual path.

### Load
Return type: `bool`

Signature:
```angelscript
TDF& out value, const string& in path
```

Loads a TDF document from a virtual path into an existing value.
