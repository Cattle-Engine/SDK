# Event list
| **Event**                         | **Note**                                                                      |
| :-------------------------------- | :---------------------------------------------------------------------------- |
| StateEnter                       | Fires when you enter a new state                                              |
| StateExit                        | Fires when you exit the current state                                         |
| WindowFocusLostFullscreen   | Fires when the window focus is lost when in fullscreen window mode            |
| WindowFocusLostBorderless   | Fires when the window focus is lost when in borderless window mode            |
| WindowFocusLostWindowed     | Fires when the window focus is lost when in normal window mode                |
| WindowFocusGainedFullscreen | Fires when we get window focus in fullscreen                                  |
| WindowFocusGainedBorderless | Fires when we get window focus in borderless window                           |
| WindowFocusGainedWindowed   | Fires when we get window focus in normal window                               |
| Update                            | This fires before the renderer has begun a frame. Intended for updating logic |
| Draw3D                            | For drawing 3D stuff. You cannot draw 2D stuff!                               |
| Draw2D                            | For drawing 2D stuff. You cannot draw 3D stuff!                               |
| DrawImGui                         | Use ImGui functions                                                           |
| WindowSizeChangeFullscreen  | Fires when the window size for fullscreen is set                              |
| WindowSizeChangeWindowed    | Fires when the window size for windowed is set                                |
| WindowModeChangedFullscreen | Fires when the window mode is set to fullscreen                               |
| WindowModeChangedBorderless | Fires when the window mode is set to borderless                               |
| WindowModeChangedWindowed   | Fires when the window mode is set to windowed                                 |
| SettingsReload                | Fires before the Update event if a settings reload was asked                  |