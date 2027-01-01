## Building

- [X] CMake build system
- [X] vcpkg dependency management
- [ ] Document alternative build helpers and clean workflows

## Development

- [X] Make mouse lock & visbility avalaible in AngelScript
- [X] Make a small manager for GPUMesh
- [X] Create file for 3D primtives
- [X] Refactor to new texture manager
- [X] Add DrawMeshMat4 implimentation to SDL_GPU_Renderer, and a stub for software renderer
- [X] 3D model loading
- [X] 3D model drawing
- [X] Add support for metallic, roughness and normals as textures
- [X] Small alias thing for resource handles
- [X] Refactor AnimationManager to be AnimatedTextureManager
- [X] Refactor shader manager to live in engine/rendering/resources and have it handle based
- [X] Refactor everything else to use the new shader system
- [X] Add "ShaderRef" like TextureRef but for shaders (for the future material shaders)
- [X] Hook up the alias thing to instance
- [X] Hook up name registry stuff into AngelScript
- [X] Make CMake define CE_GIT_HASH,  CE_GIT_HASH_FULL, CE_GIT_BRANCH, CE_GIT_TAGS, CE_GIT_ISDIRTY
- [X] Make the logger use std::source_location in debug builds
- [X] Make the AST for angelscript
- [X] Semnatic parser (Not all of angelscript shall be parsed, just enough of the extensions)
- [X] Make new module system
- [X] Make the Runtime class actually use the new module system
- [X] AngelScript imports:
- [X] Fix skybox not rendering when no mesh's are drawn
- [X] Add XXHash to licence stuff
- [X] Actually make function overloading work (semantic parser just throws it away)
- [X] Make material, texture and mesh handles all structs
- [X] Make an IDL for angelscript using yaml so I don't have to spend an afternoon copying the same BORING STUFF
- [X] Refactor the angelscript bindings to have something like IScriptBinding
- [X] Move audio manager from engine/assets/audio.hpp to engine/audio/audio_resource_manager.hpp, also put its class into CE::Audio::Resources 
- [X] Migrate audio manager to use a struct and not just uint32_t
- [X] REMOVE ```list(FILTER SOURCES EXCLUDE REGEX "/bindings_old/")``` from line 162 in the CMakeLists.txt
- [X] Remove the skybox manager files and class from the engine. I'm using ASCubemap and making it just bind that
- [X] Make a python script to auto take idl and generate markdown docs
- [X] Connect input binder to instance
- [X] Bindings for the input binder in angelscript
- [X] Finish binding stuff to AS and hook up all bindings to Scripting::Runtime
- [X] Add support for setting shader/s on a material
- [X] In debug window have git commit info and in logs
List of bindings to do:
- [X] Instance stuff:
    - [X] delta time
    - [X] frame time
    - [X] quitting
- [X] 2D stuff
    - [X] font manager
    - [X] animated texture (I think that needs a refactor tho)
- [X] 3D stuff
    - [X] model's
    - [X] mesh primitive bindings
    - [X] Mesh drawing
- [X] Window control
- [X] Input
    - [X] Text
    - [X] Mouse
    - [X] Input binder
    - [X] Keyboard
- [X] State callbacks and state control
- [X] VFS
- [X] ImGui bindings (basic creation of a window and drawing to it)
- [X] Settings
- [X] TDF
- [X] Hasher (inside engine/common/utils/hasher.hpp)
- [X] Allow you to set the renderer resloution so you can have a resloution different from the window
- [X] Add the ability to select a different audio device in the settings and not just hardcoding to use system default
- [X] List audio devices in the settings tab in the debug menu and allow setting one
- [X] Improve errors from the angelscript stuff to not leak the internal names such as the __ce_f_ stuff
- [X] Move all the runtime code and shaders into a runtime/ folder
- [X] Make a common/ folder in the root that has shared code between the runtime and other stuff
- [X] Refactor the build system to have a lot more in cmake
- [X] Make like a ce-scriptc to make a cebyc
- [X] Gdb style thing inside the debug window for angelscript. also lets you modify variables
- [X] AngelScript #define, #ifdef and shish
- [X] Emission textures
- [X] HDR rendering
- [X] Tone mapping
- [X] Add an ECS
- [X] Add a Game_PackageName requirement to Gameinfo.txt, for use with paths as a stable identifier (like android package names, org.cattle_engine.example)
- [X] make a tdf to json and vice versa in C++
- [X] In MouseManager make a way to set the cursor type is, also make it so you can set a custom cursor
- [X] Create some basic attributes, deprecated and some entry point things
- [X] Define compile time attributes and runtime attributes.
- [X] Store attributes in the bytecode (runtime ones)
- [X] Attribute/s for the game state/event (specifically registering a function and stuff)
- [X] Look at AnimatedTexture manager and move it to the new tdf implimentation
- [X] In ce_griller make it output a "licences" folder with the build
- [X] Make ce_sdk use a SHA256 hash to verify a toolchain package
- [X] For the angelscript compiler and attributes
    - [X] Documentation
- [X] Multiple light support
- [X] Review and add more documentation to the following IDL files
    - [X] `runtime/source/scripting/bindings/performance_bindings.idl.yaml`
    - [X] `runtime/source/scripting/bindings/window.idl.yaml`
    - [X] `runtime/source/scripting/bindings/audio/audio_types.idl.yaml`
    - [X] `runtime/source/scripting/bindings/audio/audio_functions.idl.yaml`
    - [X] `runtime/source/scripting/bindings/hasher.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_general.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_2d_types.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_3d.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_2d_animated_textures.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_types.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_3d_types.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_resources.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_2d_fonts.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_3d_primitive_models.idl.yaml`
    - [X] `runtime/source/scripting/bindings/rendering/rendering_2d.idl.yaml`
    - [X] `runtime/source/scripting/bindings/settings_bindings.idl.yaml`
    - [X] `runtime/source/scripting/bindings/math.idl.yaml`
    - [X] `runtime/source/scripting/bindings/input/input_keyboard.idl.yaml`
    - [X] `runtime/source/scripting/bindings/input/input_binder.idl.yaml`
    - [X] `runtime/source/scripting/bindings/input/input_mouse.idl.yaml`
    - [X] `runtime/source/scripting/bindings/input/input_text_input.idl.yaml`
    - [X] `runtime/source/scripting/bindings/imgui.idl.yaml`
    - [X] `runtime/source/scripting/bindings/game_state.idl.yaml`
    - [X] `runtime/source/scripting/bindings/vfs.idl.yaml`
    - [X] `runtime/source/scripting/bindings/script_logging.idl.yaml`
    - [X] `runtime/source/scripting/bindings/accs.idl.yaml`
    - [X] `runtime/source/scripting/bindings/instance_bindings.idl.yaml`
    - [X] `runtime/source/scripting/bindings/tdf.idl.yaml`

Going to do symbol mangling so this.
(With the namespace hash it is generated from the full symbol)

This for a generated function
```__ce_mod_f_<moduleHash>_<namespaceHash>_<symbolHash>_<signatureHash>_<returnType>```
UPDATE FOR GENERATED FUNCTION HASHES:
```ce_mod_f_<moduleHash>_<namespaceHash>_<symbolHash>_<signatureHash>```

This for generated globals (vars)
```__ce_mod_g_<moduleHash>_<namespaceHash>_<symbolHash>_<typeHash>```

This for generated types
```__ce_mod_t_<moduleHash>_<namespaceHash>_<symbolHash>```

Internal stuff
```__ce_mod_i_<moduleHash>_<namespaceHash>_<symbolHash>_<signatureHash>```


For the entry point of an CE game will be:
```void init()```
which shall be transformed into:
```void __ce_user_init()```

Main script
```angelscript
// This stuff is global like C++
import test; // Imports a file called test, adds whatever has "export" inside the file
import test::foo_func; // Import just 1 function

void main() {
    test::foo_func();
}
```

Script export
```angelscript
export int FooInt = 100;

export int foo_func() {

}
```

- [ ] LSP for the angelscript bits
- [ ] New lighting stuff bindings for angelscript
- [ ] Bind CursorManager to angelscript
- [ ] When stopping all audio, add the ability to specify what catergories you want to stop. Also allow registeration of custom catergories as strings
- [ ] Make an ACCS system/component that lowers the volume, the further the camera is away from it, seperate component for 3D/2D
- [ ] Billboarding ACCS system/component for 3D space
- [ ] Move shit out of scripts/ and into tools/
- [ ] Make an editor
    - [ ] Make a basic ACCS viewer
    - [ ] Bottom bar thing like in VSCode that you can pull up from the bottom for logs and crap
    - [ ] LSP Intergration
    - [ ] Intergration with ce_griller and ce_sdk >:)

- [ ] Make the runtime load a compiled BSP
- [ ] Angelscript bindings for the render texture stuff
- [ ] Angelscript binding for CE::Result
- [ ] Angelscript binding for MaterialManager::LoadMaterial

- [ ] Make the animated textures thing be able to be used with materials
- [ ] Bloom
- [ ] Make glass materials actually work
- [ ] Basic 3D model bone support
- [ ] 3D model animation support
- [ ] AngelScript bindings for bones
- [ ] Add an arguemnt "--mess-with-ce" to unlock the ability to eg, change pi at runtime, or modify the contents of memory 
- [ ] Make a Retained UI system
- [ ] Make it so you can load a UI from a file (probs gonna use tdf with a .ceui extension)
- [ ] Physics via Jolt
- [ ] Save system
- [ ] plugins
- [ ] In the angelscript bindings for plugins have it so you use the import keyword so like
```angelscript
import CE::Plugins::{plugin name here};
```

- [ ] POLISH
- [ ] 1.0 ?
