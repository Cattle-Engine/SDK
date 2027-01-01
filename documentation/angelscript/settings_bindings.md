---
title: Settings
category: Core
subcategory: Settings
tags:
- settings
- configuration
- persistence
- window
order: 13
since: 0.1.0
stability: Stable
---

# Description
Provides access to persisted engine settings and window configuration.
Scripts can load, reload, flush, and read or update typed setting values.


# CE::Settings

## SettingsInfo
C++ type: `CE::Settings::SettingsInfo`

Flags: `Value`, `AutoGetFlags`

The `SettingsInfo` value type.

### Properties
#### window_height
Type: `int`

The window height property of type `int`.

#### window_width
Type: `int`

The window width property of type `int`.

#### max_fps
Type: `int`

The max fps property of type `int`.

#### enable_vsync
Type: `bool`

The enable vsync property of type `bool`.

#### renderer_name
Type: `string`

The renderer name property of type `string`.

#### window_mode
Type: `CE::Window::WindowMode`

The window mode property of type `CE::Window::WindowMode`.

#### master_volume
Type: `float`

The master volume property of type `float`.

#### music_volume
Type: `float`

The music volume property of type `float`.

#### sfx_volume
Type: `float`

The sfx volume property of type `float`.

#### audio_device_name
Type: `string`

The audio device name property of type `string`.

### Behaviours
#### Construct
Constructs a new value.

#### Destructor
Destroys the value and releases owned resources.


## Functions
### GetSettingsInfo
Return type: `SettingsInfo`

Gets the current SettingsInfo

**Returns:**

The requested settings info.

### SetSettingsInfo
Return type: `void`

Signature:
```angelscript
const SettingsInfo& in
```

Sets a SettingsInfo to the settings manager

**Parameters:**

- `in`: The in value.

### ReloadSettings
Return type: `bool`

Reloads settings from disk and applies them

**Returns:**

The resulting `bool` value.

### FlushSettings
Return type: `void`

Flushes the current set SettingsInfo to disk

### GetInteger
Return type: `int`

Signature:
```angelscript
const string& in key, const string& in section, const int fallback
```

Gets a 32bit integer from settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `fallback`: The fallback value.

**Returns:**

The requested integer.

### GetFloat
Return type: `float`

Signature:
```angelscript
const string& in key, const string& in section, const float fallback
```

Gets a 32bit float from settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `fallback`: The fallback value.

**Returns:**

The requested float.

### GetBool
Return type: `bool`

Signature:
```angelscript
const string& in key, const string& in section, const bool fallback
```

Gets a bool from settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `fallback`: The fallback value.

**Returns:**

The requested bool.

### GetString
Return type: `string`

Signature:
```angelscript
const string& in key, const string& in section, const string& in fallback
```

Gets a string from settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `fallback`: The fallback value.

**Returns:**

The requested string.

### SetInteger
Return type: `void`

Signature:
```angelscript
const string& in key, const string& in section, const int value
```

Sets an int into settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `value`: The value value.

### SetFloat
Return type: `void`

Signature:
```angelscript
const string& in key, const string& in section, const float value
```

Sets a float into settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `value`: The value value.

### SetBool
Return type: `void`

Signature:
```angelscript
const string& in key, const string& in section, const bool value
```

Sets a boolean into settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `value`: The value value.

### SetString
Return type: `void`

Signature:
```angelscript
const string& in key, const string& in section, const string& in value
```

Sets a string into settings

**Parameters:**

- `key`: The key value.
- `section`: The section value.
- `value`: The value value.
