---
title: Hashing
category: Utilities
subcategory: Hashing
tags:
- hash
- hashing
- string-hash
- streaming-hash
- utilities
- xxh3
order: 40
since: 0.1.0
stability: Stable
thread_safety: A StreamingHasher instance must not be used concurrently.
examples:
- 'uint64 hash = CE::Utils::HashString("hello");

  string text = CE::Utils::HashToString(hash);

  '
- 'CE::Utils::StreamingHasher hasher;

  hasher.AddString("hello");

  hasher.AddString("world");

  uint64 hash = hasher.Finalize();

  '
---

# Description
Fast 64-bit hashing helpers based on XXH3.

Use HashString for a single string. Use StreamingHasher when data is added
incrementally; call Finalize once all values have been added.


# CE::Utils

Registration priority: `100`

## StreamingHasher
C++ type: `CE::Utils::StreamingHasher`

Flags: `Value`

A scoped incremental 64-bit hasher. Add strings with AddString, then call
Finalize to get the hash.

### Behaviours
#### Construct
Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Methods
#### AddString
Return type: `void`

Signature:
```angelscript
const string& in text
```

Adds the bytes of a string to the hash stream.

**Parameters:**

- `text`: The string whose bytes are added to the hash.


#### Finalize
Return type: `uint64`

Returns the 64-bit hash of all data added so far.

**Returns:**

The accumulated 64-bit hash.



## Functions
### HashString
Return type: `uint64`

Signature:
```angelscript
const string& in text
```

Returns the 64-bit hash of a string.

**Parameters:**

- `text`: The string to hash.


**Returns:**

The 64-bit hash of the string.


### HashToString
Return type: `string`

Signature:
```angelscript
uint64 hash
```

Converts a 64-bit hash to its printable string representation.

**Parameters:**

- `hash`: The hash value to convert.


**Returns:**

The printable string representation of the hash.
