---
title: Virtual File System
category: Filesystem
subcategory: VFS
tags:
- vfs
- filesystem
- files
- io
- mounts
order: 60
since: 0.1.0
stability: Stable
---

# Description
Provides access to the instance's virtual file system. All paths are virtual
paths and resolve through mounts configured by the engine. File handles are scoped.


# CE::VFS

Registration priority: `100`

## File
C++ type: `CE::Scripting::Bindings::ASIFile`

Flags: `Reference`, `Scoped`

A scoped handle to an open virtual file.

### Behaviours
#### Release
Closes the file and releases its scoped handle.

### Methods
#### IsOpen
Return type: `bool`

Const method

Returns whether the underlying file is still open.

**Returns:**

True when the condition is met; otherwise false.

#### Size
Return type: `uint64`

Const method

Gets the file size in bytes.

**Returns:**

The resulting `uint64` value.

#### TellRead
Return type: `uint64`

Gets the current read cursor position in bytes.

**Returns:**

The resulting `uint64` value.

#### TellWrite
Return type: `uint64`

Gets the current write cursor position in bytes.

**Returns:**

The resulting `uint64` value.

#### DateModified
Return type: `int64`

Gets the last-modified Unix timestamp in milliseconds, or zero when unavailable.

**Returns:**

The resulting `int64` value.

#### SeekRead
Return type: `bool`

Signature:
```angelscript
int64 offset, SeekOrigin origin
```

Moves the read cursor by an offset relative to an origin.

**Parameters:**

- `offset`: The offset value.
- `origin`: The origin value.

**Returns:**

The resulting `bool` value.

#### SeekWrite
Return type: `bool`

Signature:
```angelscript
int64 offset, SeekOrigin origin
```

Moves the write cursor by an offset relative to an origin.

**Parameters:**

- `offset`: The offset value.
- `origin`: The origin value.

**Returns:**

The resulting `bool` value.

#### ReadString
Return type: `string`

Signature:
```angelscript
uint64 bytes
```

Reads exactly the requested number of bytes as a string; returns an empty string on failure.

**Parameters:**

- `bytes`: The bytes value.

**Returns:**

The resulting `string` value.

#### WriteString
Return type: `bool`

Signature:
```angelscript
const string& in text
```

Writes the bytes of a string at the current write cursor.

**Parameters:**

- `text`: The text value.

**Returns:**

The resulting `bool` value.

#### Flush
Return type: `bool`

Flushes buffered writes to the backing file provider.

**Returns:**

The resulting `bool` value.

#### Eof
Return type: `bool`

Const method

Returns whether the read cursor has reached end-of-file.

**Returns:**

The resulting `bool` value.


## CE::VFS
## Enums
### SeekOrigin
C++ type: `CE::Common::FS::VFS::SeekOrigin`

Available values for Seek Origin.

#### Values
- `Begin`: The Begin value.
- `Current`: The Current value.
- `End`: The End value.

### OpenFlags
C++ type: `CE::Common::FS::VFS::OpenFlags`

Available values for Open Flags.

#### Values
- `None`: The None value.
- `Read`: The Read value.
- `Write`: The Write value.
- `Create`: The Create value.
- `Append`: The Append value.

## Functions
### FileExists
Return type: `bool`

Signature:
```angelscript
const string& in path
```

Returns whether a virtual path resolves to an existing file.

**Parameters:**

- `path`: The path value.

**Returns:**

The resulting `bool` value.

### GetFileSize
Return type: `uint64`

Signature:
```angelscript
const string& in path
```

Gets a file's size in bytes, or zero if the path cannot be resolved.

**Parameters:**

- `path`: The path value.

**Returns:**

The requested file size.

### IsWritable
Return type: `bool`

Signature:
```angelscript
const string& in path
```

Returns whether a writable mount can service a virtual path.

**Parameters:**

- `path`: The path value.

**Returns:**

True when the condition is met; otherwise false.

### CreateFile
Return type: `bool`

Signature:
```angelscript
const string& in path
```

Creates an empty file in the selected writable mount.

**Parameters:**

- `path`: The path value.

**Returns:**

The newly created create file.

### DeleteFile
Return type: `bool`

Signature:
```angelscript
const string& in path
```

Deletes a file from the writable provider selected for a virtual path.

**Parameters:**

- `path`: The path value.

**Returns:**

The resulting `bool` value.

### MoveFile
Return type: `bool`

Signature:
```angelscript
const string& in from, const string& in to
```

Moves a file when both paths resolve to the same writable provider.

**Parameters:**

- `from`: The from value.
- `to`: The to value.

**Returns:**

The resulting `bool` value.

### OpenFile
Return type: `File@`

Signature:
```angelscript
const string& in path, OpenFlags flags
```

Opens a scoped file handle using the requested access flags; returns null on failure.

**Parameters:**

- `path`: The path value.
- `flags`: The flags value.

**Returns:**

The resulting `File@` value.
