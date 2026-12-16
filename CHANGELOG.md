# Changelog

This log records changes on the branch where they appear. See [development history](docs/embervale/01-current-state/DEVELOPMENT_HISTORY.md) for earlier revisions and [current status](docs/embervale/01-current-state/CURRENT_STATUS.md) for build evidence.

## Unreleased

### 16 December 2026 · Low-poly 3D direction

- Record the [owner-selected visual direction](docs/embervale/05-game/low-poly-3d/README.md) with seven concept views, prompts and earlier studies.
- Plan the [3D client migration](docs/embervale/02-roadmap/LOW_POLY_3D.md) across 17 new backlog entries. Add a read-only district and story reference check. The playable client, content, save format and distribution defaults remain unchanged.

### 16 December 2026 · Path corner fix

- Join both edges of dirt and stone bends on the path itself. Remove the detached triangular marks on grass. Add pixel checks for all four turn directions and [refresh the reference views](docs/embervale/06-development/visual-review-2026-12-16/README.md#path-corner-fix).

### 16 December 2026 · District visuals and banking

- Move the district bank indoors. Replace the chest with a teller and counter, keep storage rules intact and align the furnace and workbench with the forge.
- Soften path and paving joins, redraw the quarry, add entrance signs and use the layered idle for five residents and the attendant.
- Bring the map, vitals, objective, tabs, actions and bank into one UI style. Keep longer instructions under H.
- Add [matched screenshots, design research, open issues and verification](docs/embervale/06-development/visual-review-2026-12-16/README.md), a comparison viewer generator and tests for the indoor bank and panel rendering.

### 16 December 2026 · Phase 2

- Fix missing kill credit for Fangs at the Gate and Heart of the Ash. New qualifying kills advance active quests on existing profiles.
- Add Warden preparation guidance, a completion message in the guide and [five story replays](docs/embervale/06-development/RIVER_CROSSING_STORY_2026-12-16.md) with independent reward and reload checks.

### 16 December 2026 · Phase 1

- Show a V over the player's Practice Mossling. Suggest a regular passive Mossling when no practice target is available.
- Verify three independent save slots, blocked practice spawns and partial encounter progress after death. Add [matched combat measurements](docs/embervale/06-development/RIVER_CROSSING_REVIEW_2026-12-16.md) across both routes and all three styles.

### 16 December 2026 · River Crossing integrated playtest

- Combine the character launcher and appearance profiles, starter recovery, HUD, quest, packaging, progression, inventory and audio fixes.
- Add the tutorial-only Practice Mossling and compare both opening routes across all three styles. Keep original saves backed up before using version 14.
- Reconcile the older local save migration checks and slot overflow protection. See the [review and game plan](docs/embervale/06-development/RIVER_CROSSING_REVIEW_2026-12-16.md) for results and outstanding acceptance work.

### 11 December 2026 · River Crossing launcher candidate

- Add three local slots, character previews, a temporary session and recovery in one menu. Slot 01 retains the original filename.
- Show Mara’s quest credit alongside crafting progress, protect the last usable gathering tools during training and check room for introductory loot.
- Keep save formats, shop prices and combat tuning unchanged. [Implementation and outstanding Windows checks](docs/embervale/06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md).

### 11 December 2026 · Save safety and recovery

- Reserve one saved session per slot and compare the loaded bytes before replacing progress. Offer a new copy on conflict.
- Validate recovery before retiring candidates. Keep unresolved files and protect separate appearance data.
- Add `--recover-copy` and the packaged `Recover Embervale.cmd` launcher. Player version 13 and appearance version 1 remain unchanged.
- Record [process tests, the Windows replay and the archive review](docs/embervale/06-development/PLAYER_SAVE_SAFETY_2026-12-11.md).

### 10 December 2026 · Character playtest and documentation

- The [character branch](docs/embervale/06-development/CHARACTER_APPEARANCE_2026-12-10.md) adds saved looks, F4 editing and shared action poses. The eight-way walk and modular items build on the [November fitted character work](docs/embervale/06-development/CHARACTER_HELD_ITEMS_2026-11-26.md).
- The [playtest investigation](docs/embervale/06-development/playtest-research-2026-12-10/README.md) records two save failures, starter progression and loot issues, UI captures and 600 combat trials. Gameplay fixes and experimental tuning are still open.
- The [documentation review](docs/embervale/06-development/DOCUMENTATION_REVIEW_2026-12-10.md) separates active guides from earlier reports, restores missing navigation, reconciles world versions and exposes backlog status.

### 20 November 2026 · Follow-up work

- [Integrated player actions](docs/embervale/06-development/PLAYER_ACTION_INTEGRATION_2026-11-20.md) brought Mining, melee, equipment and sound together.
- [Player checkpoints](docs/embervale/06-development/PLAYER_AUTOSAVE_2026-11-20.md), [editor recovery](docs/embervale/06-development/EDITOR_RECOVERY_2026-11-20.md) and [world publication](docs/embervale/06-development/WORLD_PUBLICATION_2026-11-20.md) have distinct recovery boundaries.

### 20 November 2026 - Project review and player-data safety

- Preserve recovery files when primary save validation fails.
- Include crafting cursor/grid ownership in persisted snapshots; reject unsafe saves before writing and offer a retry/explicit unsaved exit.
- Reject overflowing or unknown direct inventory additions, protecting bank withdrawals.
- Reconcile current tests, current-state guides and roadmap records; publish the [full review](docs/embervale/06-development/PROJECT_REVIEW_2026-11-20.md).
- Verify 102/102 Windows SDL CTest entries, 87/87 standalone headless entries and 42/42 Python editor tests. Animation integration/quality and human starter acceptance remain open.

### Mining animation and ore feedback

- Add eight-way pickaxe swings, bronze/iron/steel visuals and rock-chip contact effects.
- Face the active rock and show committed ore/Mining XP rewards, including depletion.
- Share gathering presentation and interruption handling with woodcutting.
- Add editable mining art, exports, preview replay and focused state/render checks.

See the [mining record](docs/embervale/06-development/MINING_ANIMATION_2026-11-20.md).

### Woodcutting animation and reward feedback

- Add eight-way chopping poses, bronze/iron/steel axe visuals and contact chips.
- Face the active tree and stop the swing on movement, cancellation, depletion or death.
- Show floating log/XP feedback from committed gathering results, including the final tree use.
- Add editable action art, reproducible exports and focused state/renderer coverage.

See the [woodcutting record](docs/embervale/06-development/WOODCUTTING_ANIMATION_2026-11-20.md).

### Eight-way default character animation

- Add southwest, southeast, northwest and northeast player sprites and walk cycles.
- Keep diagonal facing when stopping, with distance-based steps and stable cardinal turns.
- Extend the editable atlas and export workflow, with renderer and asset checks.

See the [animation record](docs/embervale/06-development/PLAYER_EIGHT_WAY_2026-11-20.md).

### Read-only starter-world foundation

- Add an optional SDL-free `EmbervaleWorldExport` executable and typed snapshot library.
- Export all 100×100 underlying ground cells, seven resources, three stations, ten spawn definitions and explicit initialization stages/order as deterministic JSON.
- Add a reviewed complete snapshot fixture, real-world terrain/lifecycle/path/interaction checks, and independent CLI JSON verification.
- Record a fresh local Linux baseline pass (81 tests) and changed-build passes (72 headless; 83 with client/graphics), with exact environments and source hashes.

- Document placement/save ownership, the export architecture decision, actual command usage and task progress. Runtime construction, player saves and existing gameplay are unchanged.

See [export usage](docs/embervale/04-studio/STARTER_WORLD_EXPORT.md) and the [verification record](docs/embervale/06-development/BASELINE_VERIFICATION_2026-11-18.md). This is a foundation change; runtime import and editing remain planned.

### Documentation and repository organisation

- Add a root project entry point and categorised Embervale documentation index.
- Document source-verified implementation, development history, proposed game/tool design and known verification limits.
- Establish the R0–R10 roadmap, an original inventory of 87 tasks, release gates, decisions, risk register and contributor templates.
- Add a precise proposed River Crossing tile diagram with a reproducible source script.
- Reconcile the economy ledger while preserving its balance targets and useful item inventory.
- Replace stale tracked local editor settings with portable onboarding and narrow ignore-rule corrections.

### Known baseline findings

- The original documentation review did not run a local build; the later foundation verification above supplies local build and test results.
- [The timber replay](docs/embervale/06-development/STARTER_ECONOMY_2026-11-19.md) reproduced and corrected the historical multi-step profit loop.
- Use the [fresh profile](docs/embervale/05-game/FRESH_PLAYER_PROFILE.md) to avoid development boosts when measuring starter pacing.

The documentation and organisation portion was delivered through [PR #3](https://github.com/Adzffs/GameEngine/pull/3). It does not claim a Studio release, geographic implementation or engine fix.
