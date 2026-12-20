# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Claude's goal

The goal for Claude is to help develop PicaSim Falconry, an unofficial fork of PicaSim, for Windows (PC). The fork is
built, tested and distributed for Windows only; the original code for the other platforms stays in the source but is
not maintained here.

The original project has been ported from Marmalade SDK to SDL2 + OpenGL. In the original project the Windows, Linux,
Android, macOS and iOS ports are functional; this fork removed the Android and iOS projects (`android/`, `ios/`) and the
macOS packaging scripts.

This repository is an unofficial fork of PicaSim. The original project is owned by its author, Danny Chapman,
who wrote this guidance for his own repository; the fork's
changes are published under the same PolyForm Noncommercial licence (see README.md and LICENSE.txt).

The intention is to not change any existing behaviour significantly.

## Building

Always use CMake presets:

**Windows:**
- Debug: `cmake --build --preset windows-x64-debug`
- Release: `cmake --build --preset windows-x64-release`

The other platforms below are the original project's; this fork doesn't maintain them.

**macOS (arm64):**
- Configure: `VCPKG_ROOT=<path to vcpkg> cmake --preset macos-arm64`
- Debug: `VCPKG_ROOT=<path to vcpkg> cmake --build --preset macos-arm64-debug`
- Release: `VCPKG_ROOT=<path to vcpkg> cmake --build --preset macos-arm64-release`
- Run: `cd data && ../build/macos-arm64/Debug/PicaSim` (must run from `data/` directory)

**iOS:**
- Configure: `cmake --preset ios-device`
- Debug: `cmake --build --preset ios-device-debug`
- Deploy via Xcode: `open build/ios-device/PicaSim.xcodeproj` (needs the `ios/` folder, which this fork removed)

**Linux (x64):**
- Configure: `cmake --preset linux-x64`
- Debug: `cmake --build --preset linux-x64-debug`
- Release: `cmake --build --preset linux-x64-release`
- Run: `cd data && ../build/linux-x64/Debug/PicaSim` (must run from `data/` directory)
- AppImage: `./linux_create_appimage.sh build/linux-x64 dist`

**Linux (arm64):**
- Configure: `cmake --preset linux-arm64`
- Debug: `cmake --build --preset linux-arm64-debug`
- Release: `cmake --build --preset linux-arm64-release`
- Run: `cd data && ../build/linux-arm64/Debug/PicaSim` (must run from `data/` directory)
- AppImage: `./linux_create_appimage.sh build/linux-arm64 dist`

**Android:** removed in this fork (the original builds it with `cd android && gradlew.bat assembleDebug`).

Always build in debug when building automatically, if just asked to "build". Requests to build in release will always be explicit.

## Git Commits (instruction for Claude/AI)

Never volunteer to commit changes. Only create commits when explicitly requested by the user.

## Project Overview

PicaSim is a cross-platform R/C flight simulator built with C++. It simulates radio-controlled aircraft with realistic physics, multiple aircraft types (40+), and various environments. The project targets Windows, Linux, macOS, Android, and iOS.

**Current stack**: SDL2 (window/input), OpenGL/GLES2 (rendering), OpenAL-Soft (audio), GLM (math), Bullet Physics (physics), Dear ImGui (UI).

**Note**: The project was migrated from Marmalade SDK (no longer commercially available) to SDL2 + OpenGL. Most dependencies are built from git submodules in `third_party/`; vcpkg provides only glad and OpenXR on Windows desktop. Linux builds do not use vcpkg.

## Architecture

### Core Classes

**PicaSim** (`source/PicaSim/PicaSim.h`) - Singleton orchestrator managing the game loop, camera, aeroplanes, and UI overlays. Handles mode transitions (ground/aeroplane/chase/walk) and game status (flying/paused).

**Aeroplane** (`source/PicaSim/Aeroplane.h`) - Container class that intentionally separates graphics and physics:
- `AeroplaneGraphics` - 3D rendering (can exist without physics for networked/animated planes)
- `AeroplanePhysics` - Flight dynamics simulation (can exist without graphics for AI/headless)
- This separation enables AI pilots, network multiplayer, and non-graphical simulations

**Controller hierarchy**:
- `Controller` - Abstract base for all input
- `HumanController` - Player input from touch/joystick
- `AIController*` variants - AI pilots (Glider, Powered, Tug)

**Environment** - Wind simulation, thermals, and terrain interaction

**Challenge** - Race/duration/limbo game modes with gates and scoring

### Framework Layer

`source/Framework/` contains reusable game engine components:
- `Graphics`, `RenderManager` - Rendering pipeline
- `Camera` - Multiple camera modes
- `AudioManager` - 3D positional audio via OpenAL-Soft
- `EntityManager` - Entity lifecycle management
- `ParticleEngine` - Particle effects
- `ShaderManager` - GPU shader handling

`source/Platform/` contains platform abstraction:
- `S3ECompat.h` - Marmalade API compatibility shims (SDL2 implementations)
- `Input.cpp/h` - Unified input handling (keyboard, mouse, touch, gamepad)
- `imgui_impl_sdl2.cpp/h` - ImGui SDL2 backend
- `GLCompat.h` - Apple platform OpenGL header shim (pre-included via CMake `-include` on our targets only)
- `AndroidAssets.cpp/h` - APK asset extraction to internal storage
- `VRManager.cpp/h`, `OpenXRRuntime.cpp/h` - VR support via OpenXR (desktop only)
- `FontRenderer.cpp/h` - Bitmap font rendering for in-game overlay text. The text is laid out at a 20 px base size scaled by
  display height / 720, but the glyph texture is generated from the TTF at the size the display needs (and remade when
  the display changes size), so the text is crisp at any resolution; glyphs are placed on whole pixels

### Physics

Uses Bullet Physics (`source/bullet-2.81/`) for rigid body dynamics. Custom aerodynamics code in `AeroplanePhysics.cpp` calculates lift, drag, and control surface effects using aerofoil definitions.

### Data Organization

All data lives in `data/` directory. The application runs with `data/` as the working directory.

**data/SystemData/** - Low-level data representations (read-only, committed):
- `Aeroplanes/` - Aircraft XML definitions + AC3D models (.ac)
- `Aerofoils/` - Airfoil profiles (Symmetric, SemiSymmetric, Reflex)
- `Panoramas/` - Skybox environments with heightmaps
- `Audio/` - Sound effects (22050/44100Hz raw files)

**data/SystemSettings/** - User-facing configuration (read-only, committed):
- `Aeroplane/` - Aircraft selection presets
- `Challenge/` - Race/challenge definitions
- `Falconry/` - The falconry modes (FalconryRC and the lure plane), listed from the start menu's Falconry button
- `Controller/` - Input configurations
- `Environment/` - Weather and terrain settings
- `Options/` - Quality presets (Low/Standard/High)

**data/UserData/** - User-created content (gitignored, created at runtime):
- Custom aircraft, scenarios, etc.

**data/UserSettings/** - User preferences (gitignored, created at runtime):
- `settings.xml` - User's saved settings

**art/** - Source/reference assets the game never loads (layered `.psd`/`.cdr`/`.pdn` originals, `*2048` texture masters, plans, reference photos, unreferenced model variants). Mirrors the `data/SystemData/` layout and is never installed or packaged. Keep `data/` limited to files the game actually loads.

All configuration uses XML parsed via tinyxml (`source/tinyxml/`).

Asset helper scripts live in `tools/` (Python; dependencies in `tools/requirements.txt`).

### The fork's falconry modes (FalconryRC)

The start menu's **Falconry** button (`STARTMENU_FALCONRY`) lists the two modes in `data/SystemSettings/Falconry/`:
**FalconryRC** (a falcon hunts the player's crow-shaped flying wing) and the **lure plane** (a Cessna towing a lure
that the falcon goes for). Both are `ChallengeSettings::CHALLENGE_ROCROW` challenges with a fixed aeroplane; their
names and descriptions in the menu come from the language strings by challenge ID (`FALCONRY_RC_ID`,
`FALCONRY_LURE_PLANE_ID`, see `FileMenu.cpp`).

**Naming:** the mode used to be called ROCROW. Everything the player or a reader of the repository sees says
**FalconryRC**; internal identifiers and file names keep `Rocrow` (`CHALLENGE_ROCROW`, `PS_ROCROW*`, `RocrowCrow.xml`,
`generate_rocrow_*.py`...). Don't reintroduce "ROCROW" in visible text.

Main pieces:
- `ChallengeFreeFly` - the mission: climb (the *falcon* has to be brought up to 120 m - the aeroplane goes up first and the
  falcon follows its line), dive (the aeroplane down to 30 m), evade, capture over the runway's airfence (a 100 x 100 m square centred on the pilot, i.e. on the observer, whose place the panorama fixes: `RocrowRunway.xml`'s runway, `Rocrow_Fence.xml`'s four fence boxes and the `sRocrowFence*` constants in `ChallengeFreeFly.cpp` all follow it) - where a catch
  in the air, or, after a blow in Capture, letting the aeroplane drop to the ground inside the airfence, wins; the fall when caught, the
  blows, the voice call-outs, the result and the ranking (`RocrowRanking`, one per mode: FalconryRC in
  `UserSettings/RocrowRanking.xml`, the lure plane in `RocrowLurePlaneRanking.xml`). The lure plane mode
  (`mRocrowLurePlane`) is only the climb (the falcon to 120 m) and then the capture straight away; the caught lure comes off its
  rope and falls with the falcon on it trailing smoke, while the aeroplane flies on, and it wins wherever it lands; the camera's framing (the falcon closing
  in - the same in every phase, Capture included: a wide shot of the runway, no zoom, and a view that opened out over
  the countdown were all tried and dropped)
- `AIControllerFalcon` - the falcon's controller and the intro's perched falcon. Not artificial intelligence of any kind (no
  models, nothing learned or downloaded): a short script of game logic that runs every frame (`UpdateChase`), with
  its strength set per phase (`ChaseStrength`): Climb the prey's own speed, under a ceiling that rises at 2.6 m/s (so it
  can't reach 120 m in under ~45 s) - well below the prey it climbs behind it (`mRingingUp`: on its path ~25 m back, weaving
  12 m to either side every 7 s, never right underneath, never far off), and with 15 m or more of height on it it stoops on it, gaining speed from gravity, and
  zooms back up to the ceiling at 1.3 times its speed (`mClimbStoop`); Dive: holding its height while the prey is above
  it, then down the prey's own line (`mDiveOnLine` - a point on its recent trail, `mPreyTrail`, a gap behind it that
  keeps shrinking), at the prey's speed and a little more, braking hard rather than pass it; Evade and Capture 1.3
  times, catching up and climbing 30% harder. Its wings (`AeroplaneGraphics::SetFlapCommand`) beat climbing and in
  level flight and are still in a dive, but for a few beats as the dive starts and a short burst in an attack when
  gravity isn't bringing it up to speed; it flies a smooth line (the climb limit eased, Fly damps the nose's pitching). It aims at where the prey will be in a moment, flies a little faster still if it has dropped well
  back, and climbs at no more than 0.8 times the prey's recent rate of climb (1.04 in Evade/Capture), so it never loses
  the chase but climbs more slowly than the aeroplane. Overtaking the
  prey in an attack (`mRecovering`) it breaks off at once - slows down, banks hard round, holds its height - and flies
  straight back after it (not in Capture, where it comes straight round and attacks again every time it can). It slows down and banks harder to turn tight, and spreads its wings and tail (`ApplyAirBrake`)
  not to go too fast. Reaching the prey too fast (over the species' `hitSpeed`) is a blow; slower, it takes hold - in
  Capture the win, before it the end. Everything is tuned by the constants at the top of `AIControllerFalcon.cpp`
- Two falcons, chosen after the mode in `FalconMenu` and kept in `Options::mFalconSpecies`: the **peregrine**
  (`Falcon.xml` - faster, but follows a turn later) and the **gyrfalcon** (`Gyrfalcon.xml`, white plumage - bigger and
  slower, but more precise: it follows the line sooner, turns harder, reaches further and holds on more). Their
  differences are `FalconSpeciesProfile` in `AIControllerFalcon.cpp`, plus the gyrfalcon's own way through the phases:
  in the Dive it holds its height (about 120 m), sizing the aeroplane up, until the aeroplane is below it at an angle
  of attack chosen at random each game (25-60 degrees; 8 s at most), then stoops harder and steeper; in Evade it chases exactly as the peregrine does (the peregrine's profile), only keeping its own reach and
  way of taking hold; in Capture it behaves just as the peregrine
- `RocrowResultScreen` (in `Menus/`) - the end of a mission: the result and the best times, animated (confetti for a
  new record, feathers when the falcon wins), all drawn with ImGui draw lists
- `TreeField` - trees about the field and a small forest (`mTrees`, `mForestTrees`, `mForestAngle/Distance/Radius` in the
  environment): pictures of trees from the atlas `Trees.png` turned to face the camera, swaying, with a ground shadow
  (`TreeShadow.png`), placed from a fixed seed - never within 100 m of the pilot, so none in the fenced airstrip - and each
  with a static trunk + crown collision shape. FalconryRC's environment also uses its own panorama, `Panoramas/RocrowMeadow`
  (the Meadow photo with the hills along the horizon taken out and a heightmap level beyond ~150 m - in a panorama the
  heightfield is drawn into the depth buffer only, so any hill left in it would be an invisible one hiding aeroplanes and
  lifting the trees off the ground), so there are no mountains, and the sky is the photo's own (a procedural sky and fly-through low clouds were tried
  and removed: they looked unnatural). The horizon where the hills were is filled in from the sky round it (a
  normalised blur, following the photo's own pale-towards-the-horizon gradient)
- `RocrowScore` - the mission's points (the ranking is still ordered by time; points are a column beside it, shown
  under the phase sign during the mission and on the result screen): +1/s with the falcon within 30 m for over 2 s
  running, +2/s while diving fast (> 10 m/s down) with it that close and +5 when such a dive ends, +3 for a miss
  under 6 m, +5 for a blow survived; in the lure plane mode, the distances and the dive are the lure's
- `HitBurst` - the feathers that fly off the crow when the falcon strikes it (with a voice and a red flash)
- `RocrowTestAutopilot` - a test pilot that flies the whole mission by itself, only when the environment variable
  `PICASIM_TEST_AUTOPILOT` is set (for trying changes out; logs a `TESTPILOT` line a second; its wins never go into
  the best times)
- `FalconRadar` - the falconry HUD, in dark glass: a small slanted tab down the left (under the zoom view when that
  shows) with the mission's numbers - phase, time, points and, in Evade, the countdown to Capture - and along the bottom
  of the display a row of instruments on a binnacle of the same dark glass shaped round the dials like a sports car's
  (it stays grey; only the numbers change colour, e.g. the falcon's distance goes red as it closes in), from the left:
  a pair of height columns - the aeroplane's (cyan, with a small aeroplane at its foot) and the falcon's (orange, with a falcon's head in profile) side by side, the climb and dive heights of the mission marked across them, the runway gauge (an arrow to
  the runway and its distance in every phase but the lure plane's; in Capture the landing lamp takes the dial's place),
  the radar with the falcon's distance under it, the wind gauge and an analog speedometer (airspeed). Also the on-screen
  marker over the capture zone and, in Capture (watched from the ground), the combat line from the falcon to the aeroplane, drawn in
  the scene's 3D (a ribbon in perspective - nearer parts wider, brighter, with bigger marks -, chevrons evenly spaced in
  the world streaming at the closing rate, a pulse of light, range ticks, dotted drop lines to the ground; thickens and
  goes green to red with the distance). Every number has its name
  beside or above it, in the language chosen in the settings (`PS_ROCROW*` strings, all five languages). The
  free-flight readout options (height at top/bottom) don't apply to it: `ChallengeFreeFly::GxRender` hands the height,
  airspeed and countdown to the radar each frame
- `RocrowIntro`, `Muneco`, `HandLaunchedAeroplane`, `CameraFraming` - the in-engine intro with the pilot and falconer
  (FalconryRC: the crow is thrown by hand, across the view, the dolls turned side-on or three-quarters to the camera,
  which can't move; the lure plane mode has its own scene, the Cessna taking off across the view towing the lure - and
  that mode then starts in flight, 30 m up, the falcon 50 m behind the lure). The dolls are articulated (a `Muneco`
  part can hang from another): they throw and toss with the whole arm, follow what they watch with the head and
  shoulders, breathe, and cast shadows; `tools/generate_munecos*.py` model and paint them
- Generated assets: `tools/generate_falcon_*.py` (the gyrfalcon with the argument `gyrfalcon`), 
  `generate_rocrow_trees.py` (the tree atlas and shadow), `generate_rocrow_panorama.py` (the flat-horizon panorama made from Meadow),
  `generate_rocrow_fence.py` (the field's netting fence, drawn by `BoxObject` for boxes with `mNetFence`), `generate_rocrow_feathers.py` (the hit's feathers), `generate_rocrow_*.py` (crow, Cessna, lure, scenery, landing zone - the 100 x 100 m clay square, 2048 px, with baked relief),
  `generate_munecos*.py` (the dolls), `generate_rocrow_voice.ps1` (SAPI voices), `make_start_background.py`
  (the start menu's background, from the Gemini artwork in `art/Menu/`), `generate_falconry_thumbnails.py`,
  `generate_falconry_icon.py`; all described in `tools/README.md`

### Platform Abstractions

- `source/Platform/S3ECompat.h` - Compatibility layer replacing Marmalade s3e* APIs with SDL2
- `source/Platform/Input.cpp` - SDL2-based input (keyboard, mouse, touch, gamepad)

## Platform-Specific Notes

### macOS

- **OpenGL 2.1** with GLSL 1.20 (via Apple's Metal translation layer)
- GLSL 1.20 does **not** support `precision` qualifiers — they are stripped at runtime by `stripPrecisionQualifiers()` in `Shaders.cpp`
- The `GLSL()` macro stringifies shader bodies onto one line; the stripping function does find-and-replace on the whole string, not line-by-line
- Window context: compatibility profile (not core), OpenGL 2.1 requested explicitly
- `GLCompat.h` is pre-included via CMake `-include` flag on Framework/Platform/Heightfield/PicaSim targets (NOT on third-party targets like ImGui/SDL2)
- VR (OpenXR) is disabled on Apple platforms; `VRManager.cpp` and `OpenXRRuntime.cpp` are excluded from build
- `GL_MAX_VERTEX_UNIFORM_VECTORS` and similar GLES2 constants are defined in `GLCompat.h` for macOS

### iOS

- **OpenGL ES 2.0** with GLSL 1.00
- At startup, `Main.cpp` does `chdir(GetBasePath() + "data")` so all relative paths work without per-file resolution
- `std::filesystem` is **not available** on iOS 12 (requires iOS 13+) — use `<dirent.h>` + `<sys/stat.h>` instead
- GLES2 requires `GL_CLAMP_TO_EDGE` for non-power-of-two (NPOT) textures (otherwise they render black)
- UI scaling uses pixel-based formula (`height / 720.0f`), not the Android DPI-aware formula
- SDL2 on iOS uses a non-zero default framebuffer — `FrameBufferObject` saves/restores `GL_FRAMEBUFFER_BINDING`
- CMake uses Xcode generator (`cmake --preset ios-device`); deploy via Xcode project
- Install rules are excluded (`if(NOT ANDROID AND NOT IOS)`)
- iOS bundle resources (data/, icons, LaunchScreen, PrivacyInfo) are configured in CMakeLists.txt
- **TestFlight/Archive**: CMake's Xcode generator hardcodes `CONFIGURATION_BUILD_DIR` to an absolute path per-target, which prevents Xcode from copying dSYMs into the archive. The original project's `ios_archive.sh` (removed in this fork) worked round it in two steps: (1) `xcodebuild build` with CMake's original paths to compile all static libraries where the linker expects them, (2) `xcodebuild archive` with `CONFIGURATION_BUILD_DIR` overridden to `$(BUILD_DIR)/$(CONFIGURATION)$(EFFECTIVE_PLATFORM_NAME)` so dSYMs land in the archive. Both steps are needed — skipping step 1 on a clean build causes linker failures because the override moves libraries away from CMake's hardcoded search paths
- Info.plist includes `NSBluetoothAlwaysUsageDescription` and `NSBluetoothPeripheralUsageDescription` for game controller support via Bluetooth

### Linux

- **OpenGL 2.1** with compatibility profile, using system Mesa (`<GL/gl.h>` + `<GL/glext.h>`)
- `GL_GLEXT_PROTOTYPES` is defined before GL headers to expose OpenGL 2.0+ function declarations (GLAD is not used on Linux)
- VR/OpenXR is disabled on Linux builds (presets set `PICASIM_ENABLE_VR=OFF`)
- Linux presets do not use vcpkg (`VCPKG_MANIFEST_MODE=OFF`) — all dependencies come from submodules and system packages
- Required system packages: `libgl-dev`, `libx11-dev`, `libxext-dev`, `libpulse-dev`, `libasound2-dev`
- Supported architectures: x86_64 and aarch64 (ARM64)

### Bullet Physics (source/bullet-2.81/)

- `btScalar.h` had a `#end` typo (should be `#endif`) and malformed `#else` nesting in the DEBUG assert block — fixed for ARM64/clang
- `ac3d.cpp` guards `<malloc.h>` with `#ifdef _WIN32` (not available on macOS/iOS)
- `btVector3.h:316` and `btMatrix3x3.h:874` had `bt_splat_ps(..., 0x80)` — `BT_SHUFFLE(0x80,0x80,0x80,0x80)` expands to 10880, outside the valid range [0, 255] for `_mm_shuffle_ps`. Clang/Xcode 21 on macOS x86_64 treats this as a compile error. The scalar result of `_mm_load_ss`/`_mm_mul_ss` is always in component 0, so the correct index is `0`.

## CI/CD

GitHub Actions workflows in `.github/workflows/`:
- `windows-build.yml` - Windows x64 build + install
- `linux-build.yml` - Linux x64 + arm64 builds, AppImage packaging (the original project's; not maintained here)

Both run by hand only (`workflow_dispatch`). Concurrency is set per workflow+branch to cancel in-progress runs. The
original project's macOS, Android and iOS workflows were removed in this fork.

## Distribution Scripts

**Windows distribution (PicaSim Falconry):**
1. `cmake --install build/windows-x64 --config Release` — installs to `dist/PicaSimFalconry-<version>/` (the program, its
   data, the Visual C++ runtime DLLs, LICENSE.txt, VERSIONS.txt and THIRD_PARTY_NOTICES.md)
2. `cmake --build --preset windows-x64-release --target installer` — runs Inno Setup 6 on `installer/PicaSim.iss` and
   writes `dist/PicaSimFalconry-<version>-Setup.exe` (per-user install, no administrator rights)

The executable's icon and version information come from `resources/PicaSim.rc.in` (configured by CMake from
VERSIONS.txt) and `resources/PicaSimFalconry.ico` (`tools/generate_falconry_icon.py`).

The original project's macOS (`macos_*.sh`) and iOS (`ios_archive.sh`) distribution scripts were removed in this fork.

**Icon generation (original PicaSim icons):**
- `resources/generate_icons.py` - Generates the original Windows `.ico`, macOS `.icns`, Android and iOS icons from source PNGs in `resources/AndroidIcon/`

**Linux distribution:**
- `./linux_create_appimage.sh <build_dir> [output_dir]` — Creates AppImage from release build. Downloads `appimagetool` automatically if not found. Supports x86_64 and aarch64.

## Migration Status

In the original project all five platform ports (Windows, Linux, Android, macOS, iOS) are **functional**. This fork
ships Windows only and removed `android/` and `ios/`; the notes below describe the original code.

### Completed

**Windows Desktop**
- CMake with git submodules + vcpkg (glad, OpenXR)
- SDL2 window creation and OpenGL context via glad
- Full rendering pipeline: ShaderManager, FrameBufferObject, skybox, particles
- Math types (GLM replacing CIwFVec3/CIwFMat/etc.)
- VR support via OpenXR

**macOS Desktop**
- CMake preset `macos-arm64` (Ninja Multi-Config, vcpkg for glad)
- OpenGL 2.1 with GLSL 1.20 (precision qualifiers stripped at runtime)
- `GLCompat.h` for OES→core mapping and missing GLES2 constants
- App bundle creation, DMG packaging, notarization scripts

**Android**
- Gradle 8.5 + CMake build, APK packaging with bundled assets
- GLES2 rendering (shader-based, no fixed-function pipeline)
- Asset extraction from APK to internal storage on first launch
- DPI-aware UI scaling, drag-to-scroll, safe area insets
- Supported ABIs: arm64-v8a, x86_64

**iOS**
- CMake preset `ios-device` (Xcode generator, arm64, deployment target 12.0)
- GLES2 rendering with NPOT texture handling
- `chdir` to bundle `data/` directory at startup for path resolution
- `dirent`-based directory scanning (no std::filesystem on iOS 12)
- Pixel-based UI scaling
- App icons, LaunchScreen, PrivacyInfo.xcprivacy in `ios/`

**Linux Desktop**
- CMake presets `linux-x64` and `linux-arm64` (Ninja Multi-Config, no vcpkg)
- OpenGL 2.1 compatibility profile via system Mesa
- `GL_GLEXT_PROTOTYPES` for OpenGL 2.0+ function declarations (no GLAD loader)
- VR disabled (no OpenXR dependency on Linux)
- AppImage packaging via `linux_create_appimage.sh`
- Tested on Ubuntu 24.04 and Kali (Debian) ARM

**Audio (OpenAL-Soft)**
- Complete 3D positional audio with distance attenuation
- 32 sound channels with proper source management
- Doppler effect, volume ramping, frequency scaling

**UI (Dear ImGui)**
- All menus migrated from IwUI to ImGui
- SDL2 platform backend (`source/Platform/imgui_impl_sdl2.cpp`)
- Unified style system with font scaling
- Bitmap font renderer for in-game overlay text
- Scrollable tab strips for mobile

**Input (SDL2)**
- Keyboard, mouse/touch, gamepad (SDL2 game controller API)

**Networking (SDL2_net)**
- TCP server on port 7777 for remote aircraft control

## Licensing

PicaSim source is licensed under the **PolyForm Noncommercial License 1.0.0**. Third-party components have separate licenses:
- Bullet Physics: zlib license
- tinyxml: zlib license
- SDL2, SDL2_net: zlib license
- OpenAL-Soft: LGPL
- GLM, imgui: MIT license
- stb: MIT/public domain
- 3D models and images: authorized for PicaSim derivatives only; other uses require permission

## Read
 - README.md
 - CODE_STYLE.md
 - ParallaxPanorama.md
