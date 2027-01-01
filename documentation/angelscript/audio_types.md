---
title: Audio Types
category: Audio
subcategory: Audio
tags:
- audio
- sound
- audio-type
- audio-effects
- audio-asset
- audio-device
order: 31
since: 0.1.0
stability: Stable
---

# Description
The types and enumerations used by the audio functions. These describe
audio categories, effects, loaded assets, playing instances, and audio
output devices.


# CE::Audio

Registration priority: `100`

## AudioEffect
C++ type: `CE::Core::Audio::AudioEffect`

Flags: `Value`

Describes an audio effect and its settings. Apply it to a PlayingAudio
instance with AddEffect.

### Properties
#### Type
Type: `AudioEffectType`

The kind of effect.

#### Enabled
Type: `bool`

Whether the effect is enabled.

#### CutoffHz
Type: `float`

The filter cutoff frequency, in hertz.

#### WetMix
Type: `float`

The amount of processed (wet) signal in the output.

#### Feedback
Type: `float`

The amount of output fed back into the effect.

#### DelayMs
Type: `float`

The delay time, in milliseconds.

#### DepthMs
Type: `float`

The modulation depth, in milliseconds.

#### RateHz
Type: `float`

The modulation rate, in hertz.

#### RoomSize
Type: `float`

The size of the simulated room.

#### Damping
Type: `float`

How strongly reflections are damped.

### Behaviours
#### Constructor
Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.


## AudioAsset
C++ type: `CE::Audio::Resources::AudioHandle`

Flags: `Value`, `POD`, `AutoGetFlags`

A handle to loaded audio, returned by LoadSound. Use CreatePlayingAudio
to create a playable instance from it.

### Properties
#### handle
Type: `uint32`

The numeric ID of the audio asset.

### Operators
#### ==
Return type: `bool`

Signature:
```angelscript
const AudioAsset& in
```

Implements the `==` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
uint32
```

Implements the `==` operator.

#### =
Return type: `AudioAsset`

Signature:
```angelscript
AudioAsset & in
```

Implements the `=` operator.


## PlayingAudio
C++ type: `CE::Audio::Resources::PlayingAudioHandle`

Flags: `Value`, `POD`, `AutoGetFlags`

A handle to an audio instance, returned by CreatePlayingAudio. Use it to
control playback, effects, and sound settings.

### Properties
#### handle
Type: `uint32`

The numeric ID of the audio instance.

### Operators
#### ==
Return type: `bool`

Signature:
```angelscript
const PlayingAudio& in
```

Implements the `==` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
uint32
```

Implements the `==` operator.

#### =
Return type: `PlayingAudio`

Signature:
```angelscript
const PlayingAudio & in
```

Implements the `=` operator.


## AudioDeviceInfo
C++ type: `CE::Core::Audio::AudioDeviceInfo`

Flags: `Value`, `AutoGetFlags`

Information about an audio device, as returned by ListAudioDevices.

### Properties
#### id
Type: `uint32`

The ID of the audio device.

#### stereo
Type: `bool`

Whether the device supports stereo playback.

#### name
Type: `string`

The name of the audio device.

### Behaviours
#### Construct
Constructs a new value.

#### Destruct
Destroys the value and releases owned resources.

### Operators
#### =
Return type: `AudioDeviceInfo`

Signature:
```angelscript
const AudioDeviceInfo & in
```

Implements the `=` operator.

#### ==
Return type: `bool`

Signature:
```angelscript
const AudioDeviceInfo & in
```

Implements the `==` operator.


## CE::Audio
## Enums
### AudioType
C++ type: `CE::Core::Audio::AudioType`

Specifies the category of an audio asset.

- SFX: A sound effect.
- Music: A music track.
- Error: Represents an error value.

#### Values
- `SFX`: The SFX value.
- `Music`: The Music value.
- `Error`: The Error value.

### AudioEffectType
C++ type: `CE::Core::Audio::AudioEffect::Type`

Specifies the kind of audio effect.

- LowPass: Reduces frequencies above a cutoff.
- HighPass: Reduces frequencies below a cutoff.
- Reverb: Simulates the reflections of a space.
- Delay: Repeats the sound after a time delay.
- Chorus: Thickens the sound using modulated, delayed copies.

#### Values
- `LowPass`: The Low Pass value.
- `HighPass`: The High Pass value.
- `Reverb`: The Reverb value.
- `Delay`: The Delay value.
- `Chorus`: The Chorus value.
