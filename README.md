# Embervale / GameEngine

**Next milestone · Low-poly 3D River Crossing** · [Migration plan](docs/embervale/02-roadmap/LOW_POLY_3D.md) · [Seven concept views](docs/embervale/05-game/low-poly-3d/README.md) · [Work order](docs/embervale/02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) · [Backlog](docs/embervale/02-roadmap/BACKLOG.md#low-poly-3d-client)

**[Run the Windows 3D camera preview](docs/embervale/06-development/preview-3d-2026-12-16/README.md)** · Orbit, zoom, walk the district and inspect nine locations. The preview runs without a save. Dialogue, banking, combat and quests still use the 2D game. The [architecture proposal](docs/embervale/07-decisions/ADR_022_LOW_POLY_CLIENT.md) keeps the 2D client available during migration.

<details>
<summary>Preview the low-poly art direction · concept only</summary>

![River Crossing village reference](docs/embervale/05-game/low-poly-3d/01-River-Crossing.png)

</details>

**District visual build · 16 December** · [Compare the art, bank and HUD](docs/embervale/06-development/visual-review-2026-12-16/README.md) · [District map](content/worlds/river-crossing.districts.svg) · [Next work](docs/embervale/02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order)

Use the `--districts` package in its own folder and start with **Try without saving** or an empty slot. The blue-bannered bank has a teller inside. The forge tools flank its entrance. Press H for the full plan. Earlier packages and the historical blockout keep their own layouts.

**Phase 4 · [District life and the player animation fix](docs/embervale/06-development/DISTRICT_LIFE_2026-12-16.md)** — The layered character now appears by default. Explore furnished rooms, watch wildlife and see combat results in motion.

**Phase 3 · [Explore the River Crossing districts](docs/embervale/06-development/RIVER_DISTRICTS_2026-12-16.md)** — Follow the coloured banners, cross the timber bridges and find the quarry. The Windows packager accepts `--districts` for the new map.

**Phase 2 · [Play the six-quest story](docs/embervale/06-development/RIVER_CROSSING_STORY_2026-12-16.md)** — Ashfang and Cinder Warden kills now advance their quests. See the route, both reward choices and five replay results.

Embervale is a local, tile-based RPG built in C++20 and SDL3. River Crossing is the first playable region. Gather materials, craft equipment, meet villagers, complete quests and return to the bank. Embervale Studio is the companion map editor. Multiplayer is a future milestone.

**River Crossing playtest · 16 December 2026** · [Review, verification and game plan](docs/embervale/06-development/RIVER_CROSSING_REVIEW_2026-12-16.md) · [Handbook](docs/embervale/README.md) · [Current status](docs/embervale/01-current-state/CURRENT_STATUS.md) · [Changelog](CHANGELOG.md)

## Start here

**Close the game and back up the entire `saves` folder.** Extract the 16 December candidate separately and open `GameEngine.exe` to choose a slot or temporary play. This branch writes version 14 saves. Keep an untouched copy for older builds. The 11 December ZIP and its results refer to earlier source.

| Goal | Start here |
|---|---|
| Play River Crossing | Run `Play Embervale.cmd` or open `GameEngine.exe`. Use temporary play or a new slot for the district build. Resume a character in its original package folder. [First visit and controls](docs/embervale/05-game/CONTROLS_AND_RECOVERY.md) |
| Recover an interrupted save | In the new package, use `Recover Embervale.cmd`. [Recovery instructions](docs/embervale/05-game/CONTROLS_AND_RECOVERY.md#recover-a-character) |
| Build from this branch | [Setup and launch modes](docs/embervale/06-development/GETTING_STARTED.md). In a configured Windows checkout, `Play-RiverCrossing.cmd` opens character selection. |
| Edit your appearance | Press **F4** in character mode. [Appearance, equipment and saves](docs/embervale/06-development/CHARACTER_APPEARANCE_2026-12-10.md) |
| Understand the game | [Overview](docs/embervale/00-overview/PROJECT_OVERVIEW.md) · [District map](content/worlds/river-crossing.districts.svg) · [Earlier blockout](docs/embervale/05-game/RIVER_CROSSING.md) |
| Edit a world | [Studio walkthrough](docs/embervale/04-studio/VISUAL_WORLD_EDITOR.md) · [World files](content/worlds/README.md) |
| Find a decision or a test result | [Decisions](docs/embervale/07-decisions/DECISIONS.md) · [Reports by subject](docs/embervale/06-development/REPORTS.md) · [Documentation audit](docs/embervale/06-development/DOCUMENTATION_REVIEW_2026-12-10.md) |

## Project status

The saved character and F4 editor described here are on `feature/character-workshop`. The [branch comparison](https://github.com/Adzffs/GameEngine/compare/756d207d2715360289841c0b59c1b92e35f62670...8cae72d38ad367ea88ae27d985b9cc79bd4b8859) records the difference from `master` at the start of the documentation review. The new package layout opens the same menu from `GameEngine.exe` and `Play Embervale.cmd`. An ordinary unpackaged build keeps its development default.

## Development direction

The [roadmap](docs/embervale/02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) prioritises verification of the new launcher and starter route before work on input and encounter pacing. [Playtest research](docs/embervale/06-development/playtest-research-2026-12-10/README.md) explains the original issues. See the [backlog](docs/embervale/02-roadmap/BACKLOG.md) for task status and acceptance criteria.

## Quick headless build

From the repository root, with a C++20 compiler, CMake 3.20 or newer, Ninja and the zlib development files installed, run the following in Bash.

```bash
cmake -S . -B build-headless -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DGAMEENGINE_BUILD_CLIENT=OFF -DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure -L headless
```

Export the compiled starter area and validate the selected document:

```bash
./build-headless/EmbervaleWorldExport > development-starter.playtest.json
./build-headless/EmbervaleWorldValidate development-starter.playtest.json
```

With an SDL3 client build, launch it using `./build-client/GameEngine --world development-starter.playtest.json` (`GameEngine.exe` on Windows). Imported-world playtests use temporary player progress unless an explicit `--save` path is supplied. See [runtime import](docs/embervale/04-studio/STARTER_WORLD_IMPORT.md) for supported edits, limits and all launch options.

## Contributing

Read [Contributing](CONTRIBUTING.md), the [testing guide](docs/embervale/06-development/TESTING.md) and [save compatibility](docs/embervale/03-engine/SAVE_COMPATIBILITY.md). See the [project work reference](AGENTS.md) for constraints on earlier fixes. Update the relevant specification, implementation status and evidence with a change.

No project licence is asserted by this README. Confirm ownership and choose an appropriate repository licence before distributing third-party contributions or assets; record asset provenance as described in [Art and audio](docs/embervale/05-game/ART_AND_AUDIO.md).
