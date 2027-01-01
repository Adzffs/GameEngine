# Current project status

**1 January 2027 — consolidated review navigation (20:00 UTC)** · [Handbook](../README.md) · [Work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) · [Issue reproductions](../06-development/playtest-research-2026-12-10/README.md)

Embervale is a playable local C++20 and SDL3 RPG with a map editor. River Crossing is the starter candidate. A complete uncoached visit, hardware review and wider release still need evidence.

| Snapshot reviewed | What it means |
|---|---|
| [Default branch · 756d207](https://github.com/Adzffs/GameEngine/commit/756d207d2715360289841c0b59c1b92e35f62670) | Unchanged master, separate from the consolidated review. |
| [Earlier character candidate · aad4cfa](https://github.com/Adzffs/GameEngine/commit/aad4cfaa9417199308292e3c44545c8e47769544) | [PR #50](https://github.com/Adzffs/GameEngine/pull/50) remains open; unified launcher and save protections originated here. |
| [Last full passing Linux pin · 64780c1](https://github.com/Adzffs/GameEngine/commit/64780c14a442e08aa33d1a8cc96eec7b65eb8da9) | [21 December receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162): 142/142 CTest, 181/181 Python, documentation passed (163 pages, 2,502 links, 102 backlog tasks). Dummy SDL; not Windows or human acceptance. |
| [Earlier consolidated source · 0fdd9ed](https://github.com/Adzffs/GameEngine/commit/0fdd9ed1bf73c2479ea2621643157d98cd336eb1) | [PR #74](https://github.com/Adzffs/GameEngine/pull/74) is an earlier integration layer; do not use its tip as the latest review candidate. |
| [Latest inspected runtime candidate · 3d8d83e](https://github.com/Adzffs/GameEngine/commit/3d8d83ea82996876487ca7399693f06903b66ed4) | [Draft PR #88](https://github.com/Adzffs/GameEngine/pull/88), branch `fix/map-tile-coordinate-bounds`, contains later integrated safety, audio, Studio and launch changes. Full native acceptance is not established. Tree `37efb7d310478f102579a0c6a19878c307344c6b`. This is the inspected input, before this documentation update. |
| Windows packages | The [historical save safety ZIP](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#packaged-replay) predates the unified menu. No consolidated Windows archive verified. |

### Which source should I use now?

| Purpose | Source / action |
|---|---|
| Try the latest inspected runtime candidate on Windows without saving | Use the separate checkout and `Play-RiverCrossing.cmd --fresh-playtest` instructions in [Getting started](../06-development/GETTING_STARTED.md#consolidated-river-crossing-review-pr-88). Record the actual revision. This builds source locally; no current executable is supplied. |
| Reproduce the first outstanding native acceptance run | Use the unchanged frozen commit/tree below. Do not chase an advancing branch or reuse a live developer tree. |
| Verify the newer integration after the frozen attempt | Select and record an exact #88 commit/tree, compare against the frozen input, and run both client and SDL-free configurations in separate clean evidence directories. At this inspection the candidate was 50 commits ahead of the freeze with 63 changed paths. [Compare inspected sources](https://github.com/Adzffs/GameEngine/compare/9177987f3c1e1be57c919de4561ef8d38aa1c5c8...3d8d83ea82996876487ca7399693f06903b66ed4). |
| Obtain a release or installer | Not available for this candidate: the repository's Releases and Actions artifact listings were empty at inspection. Follow [release verification](../06-development/RELEASE_PROCESS.md) only after native acceptance. |

The 1 January additions include the bank restore identity check, shipped WAV parser coverage, canonical generator validation, Studio snapshot descriptor safety, appearance hit-region correction and normal fresh no-save source launcher. See the dated entries in the [acceptance handoff](../06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md) for exact scoped evidence. None of the isolated checks establishes a complete integrated pass or Windows launch. The previous Linux receipt is historical; do not aggregate focused test counts into a new full-suite total.

### Selected native acceptance input — 27 December, 20:00 UTC

**Freeze the following source for the next complete acceptance attempt.** This is an operational review selection, not a release or a passing build. It avoids restarting verification whenever a new documentation or focused-test commit appears.

| Identity | Value |
|---|---|
| Reviewed commit | [`9177987f3c1e1be57c919de4561ef8d38aa1c5c8`](https://github.com/Adzffs/GameEngine/commit/9177987f3c1e1be57c919de4561ef8d38aa1c5c8) |
| Git tree | `73551994909e442d1f81ab9ae9bec0bab2d4f509` |
| Historical full passing Linux source | `64780c14a442e08aa33d1a8cc96eec7b65eb8da9` |
| Delta from historical pass | [39 commits, 39 changed paths](https://github.com/Adzffs/GameEngine/compare/64780c14a442e08aa33d1a8cc96eec7b65eb8da9...9177987f3c1e1be57c919de4561ef8d38aa1c5c8) |

The historical 142 CTest / 181 Python pass does not cover the later production pathfinding, persistence token decoding, recipe pacing or crafting-margin changes, nor the expanded regression, packaging, art/audio, editor and acceptance tooling. Focused evidence remains in the [ledger](EVIDENCE_LEDGER.md). The current documentation commit is deliberately outside the selected acceptance pin: any later candidate must retain its own evidence and be independently checked before release.

After fetching the selected commit into a **separate clean detached checkout**, set `SDL_DIR` to the installed SDL3 (3.4+) CMake configuration directory and `CLIENT_EVIDENCE` / `HEADLESS_EVIDENCE` to distinct nonexistent directories outside that checkout. In Bash, from that checkout, use:

```sh
PIN=9177987f3c1e1be57c919de4561ef8d38aa1c5c8
TREE=73551994909e442d1f81ab9ae9bec0bab2d4f509
test "$(git rev-parse HEAD)" = "$PIN" && test "$(git rev-parse 'HEAD^{tree}')" = "$TREE" || exit 1
required=(--require-test DialogueDefinitionTests --require-test QuestWorldIntegrationTests --require-test QuestDialogueIntegrationTests)
python -B tools/run_headless_review.py . "$CLIENT_EVIDENCE" "$PIN" "$TREE" --jobs 8 --test-jobs 1 --sdl-dir "$SDL_DIR" "${required[@]}"
python -B tools/run_headless_review.py . "$HEADLESS_EVIDENCE" "$PIN" "$TREE" --jobs 8 --test-jobs 1 "${required[@]}"
python -B tools/check_review_pair.py "$CLIENT_EVIDENCE/receipt.json" "$HEADLESS_EVIDENCE/receipt.json" "$PIN" "$TREE" --verify-artifacts
```

Keep both original output directories even on failure; use new directories for any retries. Verify the individual exits, original command logs and paired artifact results using the [handoff checklist](../06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md#evidence-checklist). The pair checker checks consistency, not authenticity or release approval. A successful Linux pair still leaves Windows packaging/recovery, both earned Warden journeys, hardware and uncoached play open. If the selected pin fails, preserve the evidence and review only a targeted fix before choosing another pin. Do not substitute a newer branch tip without recording the delta.

Review evidence: master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap/backlog versions, 29 open PRs, two open issues (#52/#53), all 28 other PR changed-path inventories and Burger's #51 proposal inspected. #50 already contains the earlier status document; no other sibling changes this path. #74 reported draft and mergeable at inspection (not a test result). Git commit and tree identities came from the GitHub Git data API; native `git ls-remote` failed DNS. Runner/checker argument names checked against the selected source. Commands above are not executed acceptance evidence; no runtime, CI, canonical lore, deployment or gate changes. QA-002 remains in progress; REL-002 and GAME-006 remain planned.

### Readiness and coordination

| Gate | Disposition |
|---|---|
| QA-002 / REL-002, order 1 | Open. [Exact-pin native acceptance](../06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md), then clean Windows extraction, both launchers, slot ownership and recovery using isolated saves. |
| GAME-004/005/007, order 2 | Open. [Content validation #81](https://github.com/Adzffs/GameEngine/pull/81) needs native checks; [shield funding #80](https://github.com/Adzffs/GameEngine/pull/80) is an experiment stacked on #79, not production balancing. |
| GAME-002 / ART-002/004 / QA-005, orders 3–4 | Open. [Landmark draft #82](https://github.com/Adzffs/GameEngine/pull/82) needs runtime import, matched screenshots and human/device acceptance. Canonical map remains selected. |
| Expansion, website and public release | [Burger's proposal #51](https://github.com/Adzffs/GameEngine/pull/51) is not approved canon. Defer expansion, multiplayer, public announcements and hosting until starter foundations are accepted and any required authorisation is obtained. |

The 1 January 20:00 documentation review inspected the unchanged master, eight recent commits, both roadmap/backlog versions, 35 open PRs, issues #52/#53, the most recent eight candidate commits, and 12 targeted PR file inventories. #51 remains unapproved and untouched; direct Burger conversation was not accessed. The #74/#88 status navigation was stale. Both recorded commit/tree identities and the comparison were confirmed through GitHub, and the newer runner/checker CLI was inspected. A native Git retry failed DNS; SDL3 was not discoverable locally. No new native suite or playtest was executed. ENG-002, QA-002 and DOC-003 remain in progress; GAME-006 and REL-002 remain planned. No changes to the frozen pin, runtime, CI or master.

Use the [evidence ledger](EVIDENCE_LEDGER.md) for precise review dispositions and the [release gates](../02-roadmap/RELEASE_GATES.md) for criteria. The implementation and test descriptions below retain their earlier scope. No gate is closed by this update.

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

## Historical executed checks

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

The [roadmap](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) starts with a clean build and relaunch of the selected character, then checks the short and prepared starter routes. See the [backlog](../02-roadmap/BACKLOG.md) for task status and the [risk register](../07-decisions/RISKS_AND_QUESTIONS.md) for outstanding verification.

23 December 22:00 source review: 29 open PR summaries, both open issues, both roadmap/backlog versions, release gates and relevant #50/#51/#74/#78/#80/#81/#82 metadata inspected. The entry pages previously foregrounded the 11 December character snapshot and historical package. This change distinguishes them from the consolidated candidate and its prior Linux receipt. Native Git access failed DNS; no new native suite, Windows archive or human acceptance. No CI, master, production gameplay, canon, spending or deployment changes.
