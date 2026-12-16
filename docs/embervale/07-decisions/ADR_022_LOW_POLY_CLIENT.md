# ADR-022 · Low-poly 3D client for Embervale

**16 December 2026** · [Decision register](DECISIONS.md) · [Delivery plan](../02-roadmap/LOW_POLY_3D.md) · [Acceptance](../02-roadmap/RELEASE_GATES.md#low-poly-3d-client)

**Owner direction** · Move Embervale to low-poly 3D using the [seven visual references](../05-game/low-poly-3d/README.md).

**Proposed architecture** · Retain the simulation and implement a separate client target in small steps. [The first experiment](../06-development/preview-3d-2026-12-16/README.md) uses SDL GPU with Direct3D 12 on Windows. This is an implementation choice for the opt-in preview. Production backend selection, imported models, final controls and performance targets remain open.

## Why this boundary

At [fe7fc6f](https://github.com/Adzffs/GameEngine/commit/fe7fc6f764d4b94b66fbc9e1ef41e0adb8191ad4), [CMake](../../../CMakeLists.txt) already separates GameEngineCore and the SDL client. The core can run a story replay without a window. However, [Engine](../../../src/Core/Engine.cpp) calls a concrete Graphics object for input, session UI, rendering and save notices. [Click routing](../../../src/Core/EngineClickRouting.h) receives Graphics, while [world decisions](../../../src/Core/EngineWorldClickDecision.h) translate selected targets into game commands. [Graphics](../../../src/Graphics/Graphics.cpp) converts screen coordinates with zoom and a pixel offset, draws ordered sprites and also owns menu input. A perspective camera needs a different projection and visibility test.

## Options

| Approach | Benefit | Main cost and decision |
|---|---|---|
| Keep the current C++20 game and try a separate SDL GPU client | Keeps the existing tick loop, validators, authored content and command tests available. Can fall back to the old binary. | We own depth, shaders, loading, camera, picking and animation. First experiment. |
| Host the same C++ simulation in an established 3D engine | Potentially faster scene, rig and lighting iteration. | Requires a native bridge, packaging the core, input and editor integration. Compare on the same bank route if the first experiment misses device, tooling or iteration requirements. |
| Replace simulation and renderer together | Gives a new framework full ownership. | Recreates saves, economy and quest rules before proving the camera. Retain the working simulation unless a measured blocker warrants a new decision. |

## Proposed contracts

1. **One session, one world.** Launch one presentation backend per process. Extract the minimum session logic needed by both clients. Keep [World](../../../src/World/World.h), [clock](../../../src/Time/Clock.h), command queue, action validation and persistence in their current authority. No renderer, model loader, shader compiler or window dependency enters the headless target. Keep the 2D build and existing packaging switchable independently.
2. **Input.** UI consumes pointer and keyboard events first. Convert screen to framebuffer coordinates, unproject using the active camera and test the nearest visible interactable or ground. Use simple authored selection shapes keyed to IDs. Respect blockers, cutaways and camera-facing occlusion. Never select a hidden item through an opaque wall. Emit the existing intent with ID and tile. Resolve it again in the live world before queuing a command. Deleted, moved or out-of-reach targets fail under existing rules. Preserve menu precedence, minimap clicks and pending operations across rapid input.
3. **State out.** After each committed tick publish a read-only sample with tick, transform by entity ID, facing, movement, target, action phase, appearance, equipment, health, depletion, ground items and active UI state. Copy transient action, reward, dialogue and combat edges before another catch-up tick can replace them. Interpolate only visuals. Reset interpolation at teleport, respawn, reload and camera cuts. Consume the existing [audio identities](../../../src/Audio/AudioFeedbackState.cpp) once. No effect or contact frame awards XP, changes inventory or rolls damage.
4. **Space.** Start with one tile per world unit. Map tile (x,y) to centre (x+0.5, 0, y+0.5) in an XZ ground plane with +Y up. Clip out-of-bounds hits and use floor on X and Z for the inverse. Camera yaw rotates the view only. Test four cardinal headings, two zoom limits, recenter, edge cells, trees, interiors, resized windows and high DPI. Derive terrain from [ground type](../../../src/World/Map.h), occupancy and interaction from live state. Geometry must never add an invisible shortcut, block an open door or invent a new surface.
5. **Draw.** Prototype a depth-tested opaque pass, cutout vegetation, water and effects, then crisp screen-space UI. Cull by visibility before adding complexity. Share meshes across repeated trees and rocks. Hide a roof when inside, fade only genuinely obstructing scenery and keep rendered visibility and picking in agreement. Use a material fallback and bounds proxy on missing art. Never silently omit a blocker. If the device or mandatory shaders fail, explain how to start the 2D build before opening a save.
6. **Player data.** Keep [v14](../../../src/Persistence/PlayerSaveData.h), [appearance profiles](../../../src/Persistence/AppearanceProfile.cpp), [session ownership and autosave](../../../src/Persistence/WorldPlayerPersistenceLifecycle.cpp). Mesh names, camera orientation, interpolation, weather and render handles stay out of the save. Initial previews use temporary play. Later use a disposable copy in a different folder after the original writer exits. Preserve source bytes, slot identity, recovery notices and crafting/death restrictions. A new persisted surface requires a separate compatibility decision.

## Native renderer experiment

Start with the [SDL GPU API](https://wiki.libsdl.org/SDL3/CategoryGPU) for depth-tested 3D on an independent window. Test [device creation with the actual shader formats we ship](https://wiki.libsdl.org/SDL3/SDL_CreateGPUDevice). Record SDL version, selected backend, adapter, driver, shader compilation and packaging procedure, supported formats, device failure and recovery. Reject a branch that requires a local compiler or SDK on a clean player machine merely to launch.

Use a small authored scene with a walkable plane, an opaque wall, an overhanging roof, a tree and one skinned actor. Test high-DPI pointer alignment and draw an overlay from the same viewport before expanding content. Run a repeatable camera path. Capture timings on hardware. Software SDL tests cannot measure these GPU costs.

Evaluate editable model sources exported to constrained [glTF 2.0 binary files](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html). Start with a known triangle mesh, opaque colours and one skeleton. Add cutouts, textures and animation only after a round trip works. Run the [Khronos validator](https://github.com/KhronosGroup/glTF-Validator) during authoring and add project checks for unique IDs, finite transforms, bounds, material and texture limits, animation tracks and socket names. Require self-contained buffers and textures. Set explicit decoded-size and count limits before allocation. Reject unsupported extensions or invalid indices with asset-specific diagnostics. Record importer licence, dependency footprint and repeatability.

## Reconsideration and fallback

If the bank demo cannot meet input precision, deployment or art iteration needs, compare the same map and sequence through an alternate backend. Keep the temporary client isolated. Disable its target or return to the known 2D package without changing saves or rolling back content. Promoting 3D, changing saved coordinates and retiring the 2D build are separate decisions. Record the tested commit and amend this status when evidence is available.
