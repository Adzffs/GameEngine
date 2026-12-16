# Current project status

**16 December · Low-poly 3D chosen for the next client.** The [playable reference](https://github.com/Adzffs/GameEngine/commit/fe7fc6f764d4b94b66fbc9e1ef41e0adb8191ad4) remains 2D. [QA-006](EVIDENCE_LEDGER.md#low-poly-migration-baseline) has reference evidence. The [Windows 3D preview](../06-development/preview-3d-2026-12-16/README.md) renders the district with a movable camera, cutaways and a temporary traveller. Shared game commands, rigged models and the staffed bank journey remain open. See the [first playable brief](../02-roadmap/LOW_POLY_3D.md#first-implementation-brief) and [seven reference images](../05-game/low-poly-3d/README.md).

**16 December · District visual build** · [Review and follow-up plan](../06-development/visual-review-2026-12-16/README.md) · [Map](../../../content/worlds/river-crossing.districts.svg)

The Windows district package replaces the chest with a staffed indoor bank, relocates both forge stations and updates the ground, villagers and HUD. All 143 CTest entries passed on rerun. Three software captures of each of 21 scenes matched. Five story routes completed. New-player wayfinding, display scaling, native GPU and audio review are still open. Use an empty slot or temporary character in a separate folder. Earlier results below predate this change.

**16 December candidate** · [Current review, test evidence and priorities](../06-development/RIVER_CROSSING_REVIEW_2026-12-16.md). This branch integrates the launcher, starter fixes, Practice Mossling, slot arithmetic checks and historical migrations. The following 11 December assessment is historical.

**11 December 2026** · [Handbook](../README.md) · [Work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) · [Issue reproductions](../06-development/playtest-research-2026-12-10/README.md)

Embervale is a playable local C++20 and SDL3 RPG with a map editor. River Crossing is the starter candidate. A complete uncoached visit, hardware review and wider release still need evidence.

| Snapshot reviewed | What it means |
|---|---|
| [Character branch · 64e0319](https://github.com/Adzffs/GameEngine/commit/64e03194397671b1d7b6b78d057caa3042d9b631) | `feature/character-workshop` adds [character selection and starter fixes](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md) to the fitted character, F4 appearance profiles and [save protection](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md). Final build verification is pending. |
| [Default branch · 756d207](https://github.com/Adzffs/GameEngine/commit/756d207d2715360289841c0b59c1b92e35f62670) | The [source candidate](https://github.com/Adzffs/GameEngine/compare/756d207d2715360289841c0b59c1b92e35f62670...64e03194397671b1d7b6b78d057caa3042d9b631) is 15 commits ahead of this snapshot. [Pull request 50](https://github.com/Adzffs/GameEngine/pull/50) tracks integration. |
| Windows packages | The [save safety ZIP](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#packaged-replay) predates the unified menu. Its checksum applies only to that build. |

**Before saved play** — Close the game and back up the whole save folder. Never share a live slot with an old build. See [first visit and recovery](../05-game/CONTROLS_AND_RECOVERY.md).

## What is implemented

| Area | Current bounded implementation | Remaining acceptance or scope |
|---|---|---|
| Simulation | Authoritative world updates, 600-ms ticks, catch-up limits, separate render timing and deterministic gameplay RNG streams | Multiplayer command/identity/transport work remains a later milestone |
| Movement | Eight-direction pathfinding, corner safety, queued destinations, walking/running and camera presentation | Uncoached route quality and map pacing |
| Gameplay | Gathering, processing/crafting, inventory/equipment, shops, banking, melee, monster AI/leash/respawn, loot, food and recovery | Visible/full story journey, combat/food feel and economy balance acceptance |
| Progression | Five persisted skills, six starter quests, tutorial guidance, dialogue choices and recipe discovery | Observe first-time players completing the whole chain without coaching |
| Persistence | Player v13, migration, periodic saves, per-slot ownership, external change detection, verified backup selection and explicit recovery copies. Appearance v1 remains separate. | [Failure matrix and limits](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md). Native dialogs, POSIX verification, cloud sync and power-loss durability remain open. |
| Earlier corrections | Invalid existing primaries retain recovery files. Saves include crafting escrow. Overflowing additions are rejected. Failed shutdown offers a choice. | These checks do not cover every interrupted write. Native failure dialogue still needs hands-on review. |
| Authored world | Flat 100 × 100 candidate with a workshop and 31 placements including 18 resources, six villagers, four creatures and three stations | Human navigation, encounter readability and return paths |
| World format | Schemas 1-4, bounded runtime validation, stable placements/allocation IDs, staged spawns and fixed version manifests | General region/definition authoring, content/save migrations and asset packages |
| Studio | Shared edits/history, guarded drafts, private recovery, reopen, overlays, exact-byte validation, create-only version publishing and selected-version play/rollback | In-place replacement, richer diagnostics, brushes and broader accessibility/platform acceptance |
| Published art | Nine batches, 3,063 frames/32 textures, eight-way walking/chopping/mining/melee and visible equipment, editable masters, guarded cache/fallback, bounded PNG streams and explicit resource budgets | Remaining cast/resource tiers, general importer, UI/accessibility and visible quality acceptance |
| Custom characters | [F4 editor, two hairstyles plus shaved, dyes, both trouser lengths, persistent profiles and shared equipment poses](../06-development/CHARACTER_APPEARANCE_2026-12-10.md) | Visual review, more fit families and uncoached playthrough |
| Audio | First sound pass: 15 original effects, committed-result routing, bounded playback, effects volume/mute and keyboard controls | Physical-device audible quality/balance and full starter acceptance |

## Integrated player actions

[REL-004 integration](../06-development/PLAYER_ACTION_INTEGRATION_2026-11-20.md) combined Mining, melee, equipment and sound. The [eight-way walk](../06-development/CHARACTER_EIGHT_WAY_WALK_2026-11-26.md) was approved at 60% world scale with both trouser lengths. The [current character guide](../06-development/CHARACTER_APPEARANCE_2026-12-10.md) documents the F4 editor and pose changes. New hair, dyes, action arcs and equipment overlap still need visual review. ART-005 polish remains deferred.

Earlier evidence for [autosave](../06-development/PLAYER_AUTOSAVE_2026-11-20.md), [Studio recovery](../06-development/EDITOR_RECOVERY_2026-11-20.md), [fixed world versions](../06-development/WORLD_PUBLICATION_2026-11-20.md) and [art limits](../06-development/ASSET_RESOURCE_VALIDATION_2026-11-20.md) covers each recorded scope. Those results do not establish final release readiness.

## Usability verification

The [November Windows checks](../06-development/WINDOWS_USABILITY_2026-11-20.md) covered queued closing, bank interaction and focus. [December captures](../06-development/playtest-research-2026-12-10/interface-and-world.md) show a bank click intercepted by Gear, an overflowing HP label and loss of an unapplied draft when a conversation begins. Keyboard coverage, scaling, new poses and audible quality remain open.

## Executed checks

An interim Windows build passed all 104 headless checks, a focused launcher test and the save and lesson regressions. Python ran 81 checks with two skips. The [launcher report](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md#verification) distinguishes those observations from the final source, which still needs a complete Windows run.

The following table records the **previous** [save safety run](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#windows-verification). The SDL-free run repeats the headless set.

| Configuration | Outcome | Limits |
|---|---|---|
| Windows Release, SDL dummy video and audio | 132 of 132 passed | 103 headless, 11 client, 18 graphics. No native GPU or speaker assessment. |
| Windows Release, client and graphics disabled | 103 of 103 passed | Independent configuration of the same headless set |
| Separate Python discovery | 81 run, 79 passed, 2 skipped | Symbolic link creation unavailable |

See [commands](../06-development/TESTING.md), [previous build results](EVIDENCE_LEDGER.md#earlier-build-comparisons) and [review scope](../06-development/DOCUMENTATION_REVIEW_2026-12-10.md).

The [extended scripted route](../06-development/STARTER_COMBAT_RECOVERY_2026-11-20.md) equips the shield at tick 245, the sword at 376 and buys food by 454. First kill is tick 677, return to Mara is 741 and the separate death and recovery exercise ends at cumulative tick 2,370. The [600 first-fight trials](../06-development/playtest-research-2026-12-10/combat.md) use a shorter measurement interval. Human elapsed time is still unknown.

## Current work order

Begin the [3D work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) with reference checks and a separate rendering experiment. Keep the earlier slot, recovery and journey tests as release requirements. See the [backlog](../02-roadmap/BACKLOG.md) and [risks](../07-decisions/RISKS_AND_QUESTIONS.md#low-poly-migration-risks).
