# Play River Crossing in 3D

**16 December 2026** · [Game source f50389e](https://github.com/Adzffs/GameEngine/commit/f50389e3d3c3c33bee943ac106c8bffb739917ee) · [Roadmap](../../02-roadmap/LOW_POLY_3D.md) · [Reports](../REPORTS.md) · [Earlier camera preview](../preview-3d-2026-12-16/README.md)

![Live 3D game with Mara at the village hall](spawn.png)

**Open Embervale3D.exe for gameplay.** A new character starts on West Road. Click Mara Vale in blue, accept Gathering Basics and open Bag to equip the bronze axe. Press 7 to look at the woods. Click a normal tree. Click the clerk or counter in view 9 to visit the bank. The character walks there under the same rules as the 2D client.

**Temporary only.** Closing this build discards progress. The 2D game retains saves and custom appearance. Embervale3DPreview remains a separate camera study.

| Input | Result |
|---|---|
| Left click, right click | Walk or perform the primary action, open the context menu |
| Right drag, wheel | Orbit and tilt, zoom |
| W A S D, Q / E | Pan, turn |
| Space, Home | Follow the character, face north |
| R, N, H | Toggle running, change lighting, open the adventure plan |
| Esc, Ctrl+Q | Close a panel, exit the session |
| 1–3, 4–6, 7–9 | Bank, bridge, hall · workshop, quarry, spawn · woods, Ashfang, bank interior. These move the camera only. |

## Build and run

Use native Windows, SDL 3.4 or newer, a C++20 toolchain, zlib, CMake, Ninja and the Direct3D compiler import library. The [GPU build notes](../preview-3d-2026-12-16/README.md#reproduce-on-windows) cover prerequisites and runtime libraries. Keep the district JSON and assets/embervale/audio-pilot beside the game, preserving their directory layout.

```powershell
cmake -S . -B build-preview -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAMEENGINE_BUILD_CLIENT=OFF -DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF -DGAMEENGINE_BUILD_3D=ON -DBUILD_TESTING=ON
cmake --build build-preview --target Embervale3D Embervale3DRouteTests EmbervaleCameraTests
ctest --test-dir build-preview -R EmbervaleCameraTests --output-on-failure
./build-preview/src/Preview3D/Embervale3DRouteTests.exe content/worlds/river-crossing.districts.json build-preview/route
./build-preview/src/Preview3D/Embervale3D.exe
```

## What runs

[GameMain](../../../../src/Preview3D/GameMain.cpp) loads the validated district with a fresh player and no save path. Both clients run [Engine](../../../../src/Core/Engine.cpp). The [world view](../../../../src/Preview3D/GameView.cpp) reads the current player, equipment, actors, resources, loot and combat feedback. The game draws its existing HUD, map, bank, quest, dialogue, crafting and shop panels over a shared GPU texture. The existing 600 ms simulation controls progression. The [click router](../../../../src/Core/EngineClickRouting.h) checks the picked identity and position before it submits commands.

**Motion and visibility.** The player uses the existing movement interpolation and gathering and melee presentation states. Poses drive the hand and held item. Contact, audio and rewards keep their existing timing. Active trees that obscure the player retain a leafy lower section. Depleted trees retain a stump. The teller and desk resolve to one station. They do not create an additional NPC or service position.

## Verification

The [native route test](../../../../src/Preview3D/RouteTests.cpp) injects SDL events, advances the real world without waiting between ticks and captures the scene with the game panels. It neither teleports the character nor edits inventories. Timings and random gathering attempts can differ between runs.

| Area | Result on the Windows RTX 3080 Ti with SDL 3.4.12 and Direct3D 12 |
|---|---|
| [Mara](mara.png) | From (5,28), a context action reached Mara and accepted Gathering Basics. Elia's separate terminal greeting displayed and dismissed locally. |
| [Door and clerk](inside.png) · [filtered deposit](deposit.png) | Entered at (33,25), reached (33,22), deposited a bronze axe, preserved the request across rapid Escape, filtered the vault, withdrew it and exited at (33,29). Returning via the clerk confirmed one axe in the bag and none in the vault. |
| [Woodcutting](wood.png) · [mining](mine.png) | Equipped each starter tool through the bag. Earned one log, 25 Woodcutting XP and quest progress, then copper ore and 18 Mining XP. |
| [Workshop](workshop.png) · [Ashfang](combat.png) | Opened and closed the furnace panel. Selected Ashfang and reached a committed combat event. |
| Compatibility | All 143 existing 2D and shared tests passed. Camera checks passed. The SDL-free movement check passed and the reference check matched 21 images, five story routes and seven save round trips. |
| Package | Compared all 32 extracted files with the original package. Launched the game with PATH limited to Windows system folders and confirmed fresh-player startup, server startup and a responsive native window. |

Local playtest ZIP SHA-256 `79a7b3f2050dce0e9a87b2cb036199479066f3a5191c9cbf95524bc2d136c6a0`.

**Still open.** Capture paired per-tick client traces and test stale inputs, display scaling and more GPUs. The models are procedural stand-ins. Imported rigs, custom outfits, persistent 3D sessions, an entire story playthrough in 3D and owner review remain ahead. Keep [release checks](../../02-roadmap/RELEASE_GATES.md#low-poly-3d-client) open.
