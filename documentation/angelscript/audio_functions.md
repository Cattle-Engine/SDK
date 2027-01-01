---
title: Audio
category: Audio
subcategory: Audio
tags:
- audio
- sound
- music
- playback
- volume
- sound-bus
- audio-effects
- audio-device
order: 30
since: 0.1.0
stability: Stable
---

# Description
Provides functionality for loading and playing audio.
This includes playback control, audio effects, sound buses, volume,
muting, gain, sound labels, and audio output devices.

An AudioAsset represents loaded audio. A PlayingAudio is created from
an AudioAsset and is used to control playback.


# CE::Audio

Registration priority: `90`

## Functions
### LoadSound
Return type: `AudioAsset`

Signature:
```angelscript
const string& in filepath, const AudioType& in type
```

Loads an audio file from the VFS.

**Parameters:**

- `filepath`: The VFS path of the audio file to load.

- `type`: The type of audio being loaded.


**Returns:**

A handle to the loaded audio. A default handle is returned if the
audio manager is unavailable.


### UnloadSound
Return type: `void`

Signature:
```angelscript
const AudioAsset& in handle
```

Unloads a loaded audio asset.

**Parameters:**

- `handle`: The audio asset to unload.


### CreatePlayingAudio
Return type: `PlayingAudio`

Signature:
```angelscript
const AudioAsset& in asset
```

Creates a PlayingAudio instance from a loaded audio asset.

Use PlaySound to start playback.

**Parameters:**

- `asset`: The loaded audio asset to create an instance of.


**Returns:**

A handle to the new instance. A default handle is returned if the
audio manager is unavailable.


### IsPlaying
Return type: `bool`

Signature:
```angelscript
const PlayingAudio& in audio
```

Returns whether a PlayingAudio instance is currently playing.

**Parameters:**

- `audio`: The audio instance to check.


**Returns:**

true if the instance is playing; otherwise false.


### DestroyPlayingAudio
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio
```

Destroys a PlayingAudio instance. If it is playing, it is stopped.

**Parameters:**

- `audio`: The audio instance to destroy.


### PlaySound
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio
```

Plays an audio instance from the start.

Use ResumeSound to continue a paused instance instead.

**Parameters:**

- `audio`: The audio instance to play.


### PauseSound
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio
```

Pauses a playing sound and saves its playback position.

**Parameters:**

- `audio`: The audio instance to pause.


### ResumeSound
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio
```

Resumes a paused sound from its saved playback position.

**Parameters:**

- `audio`: The audio instance to resume.


### SeekSound
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, float seconds
```

Moves the playback position of an audio instance.

**Parameters:**

- `audio`: The audio instance to seek.

- `seconds`: The playback position to seek to, in seconds.


### StopSound
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio
```

Stops a playing sound without saving its playback position.

**Parameters:**

- `audio`: The audio instance to stop.


### StopAllSounds
Return type: `void`

Stops all playing sounds without saving their playback positions.

### PauseAllSounds
Return type: `void`

Pauses all playing sounds and saves their playback positions.

### ResumeAllSounds
Return type: `void`

Resumes all paused sounds from their saved playback positions.

### AddEffect
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, const string& in name, const AudioEffect& in effect
```

Adds a named effect to an audio instance.

**Parameters:**

- `audio`: The audio instance to apply the effect to.

- `name`: The name identifying the effect, used to remove it later.

- `effect`: The effect to add.


### RemoveEffect
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, const string& in name
```

Removes a named effect from an audio instance.

**Parameters:**

- `audio`: The audio instance to remove the effect from.

- `name`: The name of the effect to remove.


### ClearEffects
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio
```

Removes all effects from an audio instance.

**Parameters:**

- `audio`: The audio instance whose effects should be cleared.


### SetSoundBus
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, const string& in bus_name
```

Assigns an audio instance to a sound bus.

**Parameters:**

- `audio`: The audio instance to assign.

- `bus_name`: The name of the sound bus.


### GetSoundBus
Return type: `string`

Signature:
```angelscript
const PlayingAudio& in audio
```

Returns the name of the sound bus used by an audio instance.

**Parameters:**

- `audio`: The audio instance to query.


**Returns:**

The sound bus name, or an empty string if the audio manager is unavailable.


### SetBusVolume
Return type: `void`

Signature:
```angelscript
const string& in bus_name, float volume
```

Sets the volume of a sound bus.

**Parameters:**

- `bus_name`: The name of the sound bus.

- `volume`: The volume to apply to the bus.


### SetBusVoiceLimit
Return type: `void`

Signature:
```angelscript
const string& in bus_name, uint limit
```

Sets how many audio instances can play on a sound bus.

**Parameters:**

- `bus_name`: The name of the sound bus.

- `limit`: The maximum number of audio instances that can play on the bus.


### SetSoundVolume
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, int volume
```

Sets the volume of an audio instance.

**Parameters:**

- `audio`: The audio instance to change.

- `volume`: The volume to apply.


### SetMasterVolume
Return type: `void`

Signature:
```angelscript
float volume
```

Sets the global volume.

**Parameters:**

- `volume`: The master volume to apply.


### SetMusicVolume
Return type: `void`

Signature:
```angelscript
float volume
```

Sets the music volume.

**Parameters:**

- `volume`: The music volume to apply.


### SetSFXVolume
Return type: `void`

Signature:
```angelscript
float volume
```

Sets the sound effects (SFX) volume.

**Parameters:**

- `volume`: The sound effects volume to apply.


### SetSoundMuted
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, bool muted
```

Mutes or unmutes an audio instance.

**Parameters:**

- `audio`: The audio instance to change.

- `muted`: Set to true to mute the sound or false to unmute it.


### SetSoundGain
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, float gain
```

Sets the gain of an audio instance.

**Parameters:**

- `audio`: The audio instance to change.

- `gain`: The gain to apply.


### SetSoundLabel
Return type: `void`

Signature:
```angelscript
const PlayingAudio& in audio, const string& in label
```

Sets the label of an audio instance.

**Parameters:**

- `audio`: The audio instance to label.

- `label`: The label to assign.


### GetSoundLabel
Return type: `string`

Signature:
```angelscript
const PlayingAudio& in audio
```

Returns the label of an audio instance.

**Parameters:**

- `audio`: The audio instance to query.


**Returns:**

The sound label, or an empty string if the audio manager is unavailable.


### ListAudioDevices
Return type: `CE::Containers::AudioDeviceInfoVector`

Lists all audio devices.

**Returns:**

Information about each audio device. The list is empty if the audio
system is unavailable.


### IsAudioDeviceStereo
Return type: `bool`

Signature:
```angelscript
uint32 id
```

Returns whether an audio device supports stereo playback.

**Parameters:**

- `id`: The ID of the audio device to check.


**Returns:**

true if the device supports stereo playback; otherwise false.


### GetAudioDeviceID
Return type: `uint32`

Signature:
```angelscript
const string& in audio_device_name
```

Gets an audio device ID by name.

If the device cannot be found, or the name is 'DefaultAudioDevice',
the system's default audio device ID is returned.

**Parameters:**

- `audio_device_name`: The name of the audio device.


**Returns:**

The device ID. 0xFFFFFFFF is returned if the audio system is unavailable.


### SetAudioDevice
Return type: `bool`

Signature:
```angelscript
uint32 id, bool stereo
```

Sets the current audio playback device.

**Parameters:**

- `id`: The ID of the audio device to use.

- `stereo`: Whether to use stereo playback.


**Returns:**

true if the device was successfully set; otherwise false.
