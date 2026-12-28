# Attribute List

## Utility

`Deprecated(string why)`  
Allowed on: Globals, Functions and Types  
Description: Marks a symbol as deprecated and displays a warning when it is referenced.

# Events

`StateEvent(string state, string event)`  
Allowed on: Functions  
Description: Syntax sugar for [CE::GameState::Subscribe](game_state.md#subscribe).  
The **REQUIRED** function signature for a state event function is: `const string& in state, const string& in event_name`

The following built-in events can be registered as function attributes. Each event can be used with either no arguments or a single string argument specifying the game state in which the event should be invoked.

When no argument is provided it will use `"*"`, the event will be invoked in **all game states**.

For example:

```angelscript
[Update]
void GlobalUpdate() {
}

[Update("Gameplay")]
void OnGameplayUpdate() {
}
```

## Built-in Events

### Game State
- `StateEnter`
- `StateExit`

### Window Focus
- `WindowFocusLostFullscreen`
- `WindowFocusLostBorderless`
- `WindowFocusLostWindowed`
- `WindowFocusGainedFullscreen`
- `WindowFocusGainedBorderless`
- `WindowFocusGainedWindowed`

### Frame Events
- `Update`
- `Draw3D`
- `Draw2D`
- `DrawImGui`

### Window Size
- `WindowSizeChangeFullscreen`
- `WindowSizeChangeWindowed`

### Window Mode
- `WindowModeChangedFullscreen`
- `WindowModeChangedBorderless`
- `WindowModeChangedWindowed`

### Settings
- `SettingsReload`