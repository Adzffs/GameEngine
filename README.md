# Embervale / GameEngine

Embervale is a local, tile-based RPG built in C++20 and SDL3. River Crossing is the first playable region. Gather materials, craft equipment, meet villagers, complete quests and return to the bank. Embervale Studio is the companion map editor. Multiplayer is a future milestone.

**Consolidated review · 23 December 2026** · [Handbook](docs/embervale/README.md) · [Current status](docs/embervale/01-current-state/CURRENT_STATUS.md) · [Changelog](CHANGELOG.md)

## Start here

**Close the game and back up the entire `saves` folder.** This branch is a review candidate, not a released build. The [historical Windows ZIP](docs/embervale/06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#packaged-replay) predates the unified launcher. Do not share a live slot between versions. Use a separate extraction and disposable character for acceptance.

| Goal | Start here |
|---|---|
| Play River Crossing | For candidate acceptance, build and package the reviewed source first; use `Play Embervale.cmd` and an unused test slot until clean-install and recovery checks pass. [First visit and controls](docs/embervale/05-game/CONTROLS_AND_RECOVERY.md) |
| Recover an interrupted save | In the new package, use `Recover Embervale.cmd`. [Recovery instructions](docs/embervale/05-game/CONTROLS_AND_RECOVERY.md#recover-a-character) |
| Build from this branch | [Setup and launch modes](docs/embervale/06-development/GETTING_STARTED.md). In a configured Windows checkout, `Play-RiverCrossing.cmd` opens character selection. |
| Edit your appearance | Press **F4** in character mode. [Appearance, equipment and saves](docs/embervale/06-development/CHARACTER_APPEARANCE_2026-12-10.md) |
| Understand the game | [Overview](docs/embervale/00-overview/PROJECT_OVERVIEW.md) · [River Crossing](docs/embervale/05-game/RIVER_CROSSING.md) · [Playable map](content/worlds/river-crossing.overview.svg) |
| Edit a world | [Studio walkthrough](docs/embervale/04-studio/VISUAL_WORLD_EDITOR.md) · [World files](content/worlds/README.md) |
| Find a decision or a test result | [Decisions](docs/embervale/07-decisions/DECISIONS.md) · [Reports by subject](docs/embervale/06-development/REPORTS.md) · [Documentation audit](docs/embervale/06-development/DOCUMENTATION_REVIEW_2026-12-10.md) |

## Project status

[PR #74](https://github.com/Adzffs/GameEngine/pull/74) is the primary consolidated review lane; [PR #50](https://github.com/Adzffs/GameEngine/pull/50) is the earlier character-workshop integration. Neither is a release. The intended package layout opens the same menu from `GameEngine.exe` and `Play Embervale.cmd`; an ordinary unpackaged build keeps its development default.

The last complete [Linux acceptance receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162) belongs to `64780c14a442e08aa33d1a8cc96eec7b65eb8da9` (142/142 CTest, 181/181 Python, documentation passed), not subsequent packaging or documentation changes. Take the live PR head and exact tree before following the [native acceptance handoff](docs/embervale/06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md). Windows extraction, both launchers, slot recovery and human/device acceptance remain open. See the [evidence ledger](docs/embervale/01-current-state/EVIDENCE_LEDGER.md) for precise source pins and separate experiments.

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
