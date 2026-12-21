# River Crossing source reconciliation — 20 December 2026

Scope: [#52](https://github.com/Adzffs/GameEngine/issues/52), roadmap order 1–4, QA-002, GAME-004/005/007, ART-004, REL-002. Follow-up to the [integration audit on #61](https://github.com/Adzffs/GameEngine/blob/35575129a14881e94181eeb865ab88aa4edff53f/docs/embervale/06-development/RIVER_CROSSING_INTEGRATION_REVIEW_2026-12-20.md). This successor preserves evidence without altering the tested runtime.

## Inputs

- Default master `756d207d2715360289841c0b59c1b92e35f62670`; workshop #50 `aad4cfaa9417199308292e3c44545c8e47769544`.
- Tested runtime #71 `d4072b822878dde4d821a2cd5544a793324289b9`, tree `232748e995dd7af16bc1e6cc04f4910adf54329b`. Prior [142/142 SDL and 92/92 Python receipt](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7894864150) and [four continuous replay receipts](https://github.com/Adzffs/GameEngine/pull/72#issuecomment-7894364272) apply to that exact historical pin.
- Reviewed default branch tree, both canonical roadmaps, workshop backlog, all 21 open PR titles and head/base metadata, both open issues, changed-file inventories for the affected PRs and #51, recent #59/#61/#72 evidence. No new #51 canon approval; its five documentation paths remain excluded.
- Native git ls-remote failed DNS again. Source review via GitHub file and patch readback, not a native merge or test run.

## Source-level reconciliation

The previous inventory identified 19 nonmatching path occurrences across 12 paths. Sixteen occurrences are runtime/test files. For each, compared each PR patch hunk's complete new-side lines (context plus additions, excluding deleted lines) against the exact pinned runtime file as a contiguous substring. This deliberately checks more than whether a new symbol is present. A match does not independently prove that obsolete code is absent elsewhere, that every hunk is unique or that behavior is equivalent. A mismatch requires contextual review, not replacement by an older blob. See [Git merge documentation](https://git-scm.com/docs/git-merge.html) for the distinction between ancestor and branch changes.

| PR | Path | Complete new-side hunks present | Disposition |
|---|---|---:|---|
| #54 | src/Graphics/Graphics.cpp | 10/10 | retain core |
| #56 | src/Graphics/Graphics.cpp | 7/7 | retain core |
| #55 | src/Tutorial/StarterJourney.cpp | 10/10 | retain core |
| #56 | src/Tutorial/StarterJourney.cpp | 1/1 | retain core |
| #62 | CMakeLists.txt | 1/1 | retain core |
| #68 | CMakeLists.txt | 1/1 | retain core |
| #56 | src/Tools/StarterJourneyReplay.cpp | 1/5 | later #67 context; see below |
| #56 | tests/StarterJourneyReplayCliTests.py | 1/1 | retain core |
| #56 | src/Persistence/PlayerSaveTextCodec.cpp | 15/15 | retain core |
| #59 | src/Persistence/PlayerSaveTextCodec.cpp | 2/2 | retain core |
| #56 | src/World/World.cpp | 10/10 | retain core |
| #60 | src/World/World.cpp | 10/10 | retain core |
| #56 | tests/PlayerSaveFileStoreTests.cpp | 2/3 | later #65 context; see below |
| #56 | tests/PlayerSaveTextCodecTests.cpp | 9/9 | retain core |
| #59 | tests/PlayerSaveTextCodecTests.cpp | 1/1 | retain core |
| #60 | tests/PlayerSaveTextCodecTests.cpp | 2/2 | retain core |

83/88 complete hunk new sides present. The five noncontiguous hunks were inspected separately:

- #56 StarterJourneyReplay: all addition runs except one appear contiguously. The exception is split by later #67 attack/defence XP snapshots between the SAFE_COMBAT requirement and PracticeMossling selection. Both original statements remain; the private-target ownership and ten-HP invariants, target-only damage, LOOT_AND_BANK checkpoint, retired target check and owner-scoped report marker are preserved. The #67 file is itself byte-identical to the runtime pin according to the earlier audit. Retain the combined source, not #56's older replay.
- #56 PlayerSaveFileStoreTests: the new recovery/one-HP test block remains contiguous; its closing context differs because #65 adds seven staged-save conflict scenarios before the final return. #65's exact file matches the runtime pin. Keep both sets of safety tests.
- CMake: the five integer-limit regression registrations and all three partitioned character captures coexist; #71's PCM registration remains in the tested file. Do not replace CMakeLists with a sibling version.
- #59 external story probe: verified blob `ac4094d5c00decc5fcac0b96159f7bec7b576355` at [548ba4cf](https://github.com/Adzffs/GameEngine/blob/548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce/tests/StoryOpeningReplayProbe.cpp), which was used by the successful #72 external fixture. Keep external rather than silently register or copy it into production.
- #64 audio decision record: the core version starts with the entire #64 file (blob `de7641a07eed061233ec769bebe45ba259315b06`), followed by the #71 PCM registration record. Keep the combined version.
- #59 quest continuity record: the core's 166-line document was an exact prefix of #59's 352-line version. Restored the remaining 186 lines from head `157aeb1337b43e67a187e5eef5475f1889041d7c`, replacing the relative external-probe link with the verified pinned URL. No other text changed; the old prefix is untouched. Readback verified. Historical claims and limitations remain historical.

All 19 previously identified occurrences now have a source-level disposition. This does not resolve Git ancestry, independently certify semantic equivalence or approve merging 16 sibling histories. No C++/Python/CMake, gameplay, balance, save schema, map, assets, CI or release-gate modifications. This branch is a documentation-only successor of the tested runtime, not a new production acceptance result.

## Next actions

1. Compare the successor with the runtime pin: expect only the quest continuity document and this record. Keep the old runtime/runner receipt pins intact. Do not claim a new green run from identical source alone; rerun documentation link checks and perform full acceptance when native checkout is possible.
2. Review a single consolidated candidate against workshop #50 and master, preserving the exact runtime. Do not merge the older sibling branches independently or close them merely on patch matching; reconcile ancestry and any review-only tooling separately. #70/#72 still need their latest tooling base synchronization checked.
3. Prioritize continuous Cinder Warden progression and capacity-bounded paired funding experiments, with actual ticks, health, food and recovery. Preserve both routes and failure logs. No price or combat changes justified by the current disconnected experiments.
4. Windows fresh extraction, separate-slot recovery, physical audio, uncoached onboarding and environmental presentation remain open. GAME-006 remains planned; #52/#53 and their release gates are not closed. No lore approval, paid assets, deployment or master changes.

