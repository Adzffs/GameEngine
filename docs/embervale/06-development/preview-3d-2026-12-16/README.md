# River Crossing in 3D · Renderer and camera preview

**16 December 2026** · [Source d71c4f1](https://github.com/Adzffs/GameEngine/commit/d71c4f142665de88bd8701c50477c4b17d593c3e) · [Roadmap](../../02-roadmap/LOW_POLY_3D.md) · [Backlog](../../02-roadmap/BACKLOG.md#low-poly-3d-client) · [Client proposal](../../07-decisions/ADR_022_LOW_POLY_CLIENT.md) · [Development reports](../REPORTS.md)

![Actual GPU rendering of the bank and traveller](bank.png)

**Try this first.** Click the compass to face north. Click the ground beneath the gold sign. The traveller walks to the door and the roof lifts out of view. Click the desk to inspect it. Press **2** to move to the bridge. Turn around, zoom out and look back towards the bank. Press **N** for night.

The preview reads the [district](../../../../content/worlds/river-crossing.districts.json) through the runtime validator. It builds one temporary World for its collision map. A local traveller uses the core Pathfinder. It never starts the game clock or opens a player file. Characters, placements and buildings are procedural models for testing camera scale. NPCs and creatures stay at spawn. Interaction displays a label. Use the existing 2D client for dialogue, banking, combat and quests.

## Controls and captures

| Input | Result |
|---|---|
| Right drag or Q / E | Orbit. Drag vertically to tilt between 16° and 77°. |
| Wheel | Zoom from 3.4 to 30 world units. |
| W A S D, then Space | Pan independently, then follow again. |
| Left click | Walk on open ground or inspect a visible model. The compass points the camera north. |
| H, Esc | Show controls, dismiss them or exit. |
| N | Switch lighting. [Night capture](night.png) |

Number keys reset both the preview position and the camera. Each link opens a 1280 × 720 GPU capture from this build.

| 1–3 | 4–6 | 7–9 |
|---|---|---|
| [1 · Bank](bank.png) | [4 · Workshop](workshop.png) | [7 · Woods](woods.png) |
| [2 · Bridge](bridge.png) | [5 · Quarry](quarry.png) | [8 · Ashfang](ashfang.png) |
| [3 · Village hall](hall.png) | [6 · Starting road](spawn.png) | [9 · Bank interior](interior.png) |

## Reproduce on Windows

Use a native C++20 toolchain, CMake, Ninja, zlib, SDL3 and the Windows D3D compiler import library. The test machine used MSYS2 UCRT64. Keep DLLs on the development PATH. The [optional target](../../../../src/Preview3D/CMakeLists.txt) defaults off. This example uses a separate build directory with the 2D targets disabled.

```powershell
cmake -S . -B build-preview -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAMEENGINE_BUILD_CLIENT=OFF -DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF -DGAMEENGINE_BUILD_3D=ON -DBUILD_TESTING=ON
cmake --build build-preview --target Embervale3DPreview EmbervaleCameraTests
ctest --test-dir build-preview -R EmbervaleCameraTests --output-on-failure
$preview = "./build-preview/src/Preview3D/Embervale3DPreview.exe"
& $preview --smoke-test
& $preview --capture bank.png
& $preview --view 2 --night --capture bridge-night.png
& $preview
```

For a local MSYS2 playtest, keep the executable, copied district JSON, SDL3.dll, zlib1.dll, libgcc_s_seh-1.dll, libstdc++-6.dll, libwinpthread-1.dll and licence notices together. [ShaderBake](../../../../src/Preview3D/ShaderBake.cpp) compiles [HLSL](../../../../src/Preview3D/Scene.hlsl) to embedded shader model 5.1 DXBC during the build. The player package needs neither source shaders nor an external compiler. A missing map, incompatible backend or shader failure stops the preview. The 2D executable is separate.

## Evidence and limits

| Check | Observed on 16 December |
|---|---|
| GPU | SDL 3.4.12, Direct3D 12, GeForce RTX 3080 Ti, Windows driver 32.0.16.2147. 394,059 static triangles before visibility filtering. Depth and directional shadow passes, 4× MSAA when supported, screen-space controls. |
| Native window | 96 submitted frames. Drawable changed from 1280 × 720 to 960 × 640 and 1152 × 648. The packaged run reached its first submission in 815 ms after starting the map load. The smoke test injected orbit, wheel, compass, help dismissal, doorway and focus-loss events. It verified movement to the door. This measures startup on one system. It does not establish frame pacing. |
| [Camera tests](../../../../src/Preview3D/CameraTests.cpp) | Passed 96 picks across four headings, both zoom limits, three aspect ratios and four targets. Also checked sky, bounds, clamps, following, projection, closed-wall obstruction, the open runner, water and walking through the bank door. |
| Isolated package | Limited PATH to Windows system folders. Captured nine locations and night. Extracted the ZIP and reproduced the same bank PNG byte for byte. Forced an incompatible backend with `SDL_GPU_DRIVER=vulkan` for this process only. The executable identified the Direct3D requirement and the 2D fallback, then exited 1. No physical unsupported GPU tested. |
| Compatibility | Separate 2D Windows Debug suite passed 143/143. SDL-free build passed MovementPathSafetyTests. The [baseline check](../../../../tools/check_3d_baseline.py) matched 21 reference images, 238 placements, 11 buildings, five story routes and seven save round trips in the existing game. |

The local Windows preview ZIP has SHA-256 `0f2f45fdb8c3752f8a1d18965ea40b1873bb05213ded38081bfe692e974d3e4c`. Screenshots here are from the renderer. The [concepts](../../05-game/low-poly-3d/README.md) remain art references.

**Next work.** ENG-009 and ENG-011 have a working experiment. Verify pointer alignment on a second display at non-default scaling and repeat on a lower-spec device. Replace the bounding-box cutaway with a tighter visibility test where trees disappear early. Tune stone and shoreline transitions. Record paired input traces for QA-006. Connect preview intent and interpolation to real ticks under ENG-008, then test moving and stale targets. ART-008 still needs imported meshes and a rig. Complete the [staffed bank route](../../02-roadmap/LOW_POLY_3D.md#first-implementation-brief) with those pieces before wider rollout.
