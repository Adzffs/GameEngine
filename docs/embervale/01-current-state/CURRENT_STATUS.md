# Current project status

**10 December 2026** · [Handbook](../README.md) · [Work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) · [Issue reproductions](../06-development/playtest-research-2026-12-10/README.md)

Embervale is a playable local C++20 and SDL3 RPG with a map editor. River Crossing is the starter candidate. A complete uncoached visit, hardware review and wider release still need evidence.

| Snapshot reviewed | What it means |
|---|---|
| [Character branch · 8cae72d](https://github.com/Adzffs/GameEngine/commit/8cae72d38ad367ea88ae27d985b9cc79bd4b8859) | This page describes `feature/character-workshop`. It includes fitted actions, temporary equipment testing, saved appearance profiles, the F4 editor and playtest research. |
| [Default branch · 756d207](https://github.com/Adzffs/GameEngine/commit/756d207d2715360289841c0b59c1b92e35f62670) | `master` was 11 commits behind that snapshot. The [difference](https://github.com/Adzffs/GameEngine/compare/756d207d2715360289841c0b59c1b92e35f62670...8cae72d38ad367ea88ae27d985b9cc79bd4b8859) includes code, artwork and documentation. |
| [Playtest build source · e468b28](https://github.com/Adzffs/GameEngine/commit/e468b288e95141caab94473de2c78086591af01b) | [Package instructions and SHA-256](../06-development/CHARACTER_APPEARANCE_2026-12-10.md#verification-and-scope) identify the Windows candidate. The following research commit changed documentation and evidence only. |

**Before saved play** — Use a single session and back up the whole saves folder with the game closed. A stale window can roll back newer progress. A damaged backup can also displace a valid temporary file when the main file is absent. [First visit and recovery limits](../05-game/CONTROLS_AND_RECOVERY.md).

## What is implemented

| Area | Current bounded implementation | Remaining acceptance or scope |
|---|---|---|
| Simulation | Authoritative world updates, 600-ms ticks, catch-up limits, separate render timing and deterministic gameplay RNG streams | Multiplayer command/identity/transport work remains a later milestone |
| Movement | Eight-direction pathfinding, corner safety, queued destinations, walking/running and camera presentation | Uncoached route quality and map pacing |
| Gameplay | Gathering, processing/crafting, inventory/equipment, shops, banking, melee, monster AI/leash/respawn, loot, food and recovery | Visible/full story journey, combat/food feel and economy balance acceptance |
| Progression | Five persisted skills, six starter quests, tutorial guidance, dialogue choices and recipe discovery | Observe first-time players completing the whole chain without coaching |
| Persistence | Version 13 player files, historical migration, bounded reads, 60-second autosaves and controlled shutdown. Cosmetic profiles are independently versioned. | Concurrent writers and missing-primary recovery remain open. See [save tests](../06-development/playtest-research-2026-12-10/saves-and-launch.md). |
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

The documentation review reran the existing Windows Release builds for the character code. The separate SDL-free run repeats the headless checks in a different configuration. Do not add the totals together.

| Configuration | Outcome | Limits |
|---|---|---|
| Windows Release, SDL dummy video and audio | 128 of 128 passed | 100 headless, 10 client, 18 graphics. No native GPU or speaker assessment. |
| Windows Release, client and graphics disabled | 100 of 100 passed | Independent configuration of the same headless set |
| Separate Python discovery | 81 run, 79 passed, 2 skipped | Symbolic link creation unavailable |

See [commands](../06-development/TESTING.md), [previous build results](EVIDENCE_LEDGER.md#earlier-build-comparisons) and [review scope](../06-development/DOCUMENTATION_REVIEW_2026-12-10.md).

The [extended scripted route](../06-development/STARTER_COMBAT_RECOVERY_2026-11-20.md) equips the shield at tick 245, the sword at 376 and buys food by 454. First kill is tick 677, return to Mara is 741 and the separate death and recovery exercise ends at cumulative tick 2,370. The [600 first-fight trials](../06-development/playtest-research-2026-12-10/combat.md) use a shorter measurement interval. Human elapsed time is still unknown.

## Current work order

Use the [roadmap sequence](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) for priorities and the [backlog](../02-roadmap/BACKLOG.md) for individual status. The [risk register](../07-decisions/RISKS_AND_QUESTIONS.md) links the outstanding failures to retest criteria. Save integrity comes first.
