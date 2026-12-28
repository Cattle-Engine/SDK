# Cattle Engine - NO BULLSHIT

Cattle engine (abbreviated to CE), is a general-purpose 2D game engine primarly built on SDL3 and Angelscript.\
It has semi-decent 3D support not the best but it works!

It's in a somewhat usable state. Don't expect perfection, but you can make games with it.

It uses AngelScript for game-logic, with a few custom extensions:
- A custom import & export system
- C-Style preprocessor
- C++ Style attribute system
- C++ Style static_cast

Documentation can be found [here](documentation/README.md)
Licences for third party stuff can be found in [/thirdparty_licences/README.md](thirdparty_licences/README.md)

There's an offical discord for Cattle Engine too!
[Join the Discord server](https://discord.gg/A3WBrByzvm)

## Features
### Angelscript
- First class angelscript support
- A heap of extensions for it

### 2D Rendering
- Sprites/textures
- Animated textures
- Fonts
- Texture Filtering and alternate render resolution

### 3D Rendering
- Model loading
- Mesh creation
- Mesh drawing and primitive models
- Materials (textures, shaders, normals, roughness and metallic maps)
- HDR Rendering
- Skyboxes
- Emission textures

### Audio
- Sound loading & playback
- Pause, resume, seeking, stop
- Audio effects
- Audio device selection and audio buses

### ACCS
- Similar to an ECS but less orianted to the traditional ECS structure.

## Getting started
As of now there is only a linux build of CE.\
To install it use the below command to get CE griller.\
```curl -fsSL https://github.com/Cattle-Engine/Runtime/releases/download/toolchain-0.1.0/installer.sh | bash```\
After installation do ```ce_griller -h``` to see the help command

Toolchains are managed separately by `ce_sdk`; install a toolchain before
building a project:

```bash
ce_sdk install latest
ce_griller templates
ce_griller new MyGame --template basic_2d
ce_griller build MyGame
```

## Building
CE uses CMake and vcpkg for dependency management.

### Set up vcpkg

Clone vcpkg if you do not already have a copy:

```bash
git clone https://github.com/microsoft/vcpkg.git
```

Bootstrap vcpkg:

**Linux/macOS**
```bash
./vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT="$PWD/vcpkg"
```

**Windows**
```powershell
.\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = (Resolve-Path .\vcpkg).Path
```

If vcpkg is installed elsewhere, set `VCPKG_ROOT` to that directory instead.

### Configure and build

**Linux/macOS**
```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --parallel
```

**Windows**
```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --parallel
```

The first configure/build will install the dependencies listed in `vcpkg.json` (best time to make a cuppa tea and wait for it to build).

## Developer material
For those of you who'd like to help with development or just mess around with the engine, you're in luck I have provided some stuff to make development a bit more sane.

For the idl you can find a schema you can use with your IDE. In the root you can find:
```settings_for_vscode.json```
put this into .vscode/ and rename it to: "settings.json" to use the schema for the IDL.

## ROADMAP!

> [!NOTE]
> For more information about what's happening, check [TODO.md](TODO.md).

- [x] Core stuff
- [x] Angelscript API
- [x] Audio support
- [ ] Plugins
- [ ] Data & texture/audio compression
- [ ] Stabilise everything
