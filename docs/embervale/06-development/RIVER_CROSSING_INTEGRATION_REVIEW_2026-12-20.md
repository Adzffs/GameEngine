# River Crossing integration decision record — 20 December 2026

Scope: [#52](https://github.com/Adzffs/GameEngine/issues/52), roadmap order 1–4, QA-002, GAME-004/005/007 and REL-002. This is an integration handoff, not a release approval, a new roadmap or a claim of independent execution.

## Verified baseline and fresh native evidence

- Default `master`: `756d207d2715360289841c0b59c1b92e35f62670`. Workshop [#50](https://github.com/Adzffs/GameEngine/pull/50): `aad4cfaa9417199308292e3c44545c8e47769544`.
- Runtime review pin: `d4072b822878dde4d821a2cd5544a793324289b9`; tree `232748e995dd7af16bc1e6cc04f4910adf54329b`. The recursive Git tree was returned complete; the core is twenty commits ahead of #50, zero behind.
- [Fresh serial native Linux receipt](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7894864150): 142/142 CTest, all 57 mandatory names, no skips or nonpassing cases; 92/92 Python, zero skips; 159 Markdown files and 2,323 links. Exact runtime pin above, runner `66b53c3b6a2cd594c5a636938c132e40f6e7dad0`, GCC 14.2, CMake 3.31.6/Ninja, SDL 3.4.20, dummy audio/video, build jobs 8 / test jobs 1. StarterJourneyReplayCliTests passed in 30.62 seconds at its existing 90-second timeout. This supersedes the incomplete parallel sweep for this exact runtime/runner combination, not the historical failure record or any newer tree.
- [Committed continuous replay native receipt](https://github.com/Adzffs/GameEngine/pull/72#issuecomment-7894364272): tooling `e7864b412615b92fd17f7cf5235f015232ab2e2b`, same runtime/tree, probe `548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce` (blob `ac4094d5c00decc5fcac0b96159f7bec7b576355`). Four successful independent processes (two per route); identical logs within each route, normal tutorial, Fangs claimed, Heart accepted at zero and all four endpoint reloads passed. Torren 2,594 ticks (25.94 nominal minutes); Nessa 3,166 (31.66). Not a Warden completion or human playtime measurement.

The two previously outstanding native checks have evidence. Preserve both receipts separately. Do not merge solely because all tests at a historical pin passed. No new production test run by this reviewer.

## Reconcile the combined candidate before merging

Compared each current runtime/acceptance PR's changed-path list with the complete Git tree at the runtime pin. A match means identical object SHA and file mode at that path (or absence on both sides); no semantic equivalence is inferred. A mismatch may be a deliberate multi-PR merge, a later edit, or a missing contribution. The count includes duplicate path occurrences across PRs. #50 is the ancestor baseline, not counted in this sibling delta inventory. #61, #70 and #72 are external review tooling, not runtime prerequisites; #51 is Burger's unapproved proposed lore and deliberately excluded.

| PR | Exact reviewed head | Matching paths | Nonmatching paths |
|---|---|---:|---|
| [#54](https://github.com/Adzffs/GameEngine/pull/54) | [`1f6e1b57`](https://github.com/Adzffs/GameEngine/commit/1f6e1b57f43fb0a48cb9fe2e52d6cf86261afb56) | 5/6 | `src/Graphics/Graphics.cpp` |
| [#55](https://github.com/Adzffs/GameEngine/pull/55) | [`0c2c0c2f`](https://github.com/Adzffs/GameEngine/commit/0c2c0c2fc54b76dc69acfe414c3c1c8401b672fd) | 2/3 | `src/Tutorial/StarterJourney.cpp` |
| [#56](https://github.com/Adzffs/GameEngine/pull/56) | [`fde87418`](https://github.com/Adzffs/GameEngine/commit/fde8741879932933284a9403d1c35cf40c836c40) | 26/34 | `src/Graphics/Graphics.cpp`; `src/Persistence/PlayerSaveTextCodec.cpp`; `src/Tools/StarterJourneyReplay.cpp`; `src/Tutorial/StarterJourney.cpp`; `src/World/World.cpp`; `tests/PlayerSaveFileStoreTests.cpp`; `tests/PlayerSaveTextCodecTests.cpp`; `tests/StarterJourneyReplayCliTests.py` |
| [#57](https://github.com/Adzffs/GameEngine/pull/57) | [`fb19d1c1`](https://github.com/Adzffs/GameEngine/commit/fb19d1c1ca68fc306ff929cdb4b914f42a22f63f) | 3/3 | None |
| [#58](https://github.com/Adzffs/GameEngine/pull/58) | [`fb6a6e04`](https://github.com/Adzffs/GameEngine/commit/fb6a6e04d6634719c954af90756c137438b482fd) | 2/2 | None |
| [#59](https://github.com/Adzffs/GameEngine/pull/59) | [`157aeb13`](https://github.com/Adzffs/GameEngine/commit/157aeb1337b43e67a187e5eef5475f1889041d7c) | 2/6 | `docs/embervale/06-development/QUEST_CONTINUITY_2026-11-19.md`; `src/Persistence/PlayerSaveTextCodec.cpp`; `tests/PlayerSaveTextCodecTests.cpp`; `tests/StoryOpeningReplayProbe.cpp` |
| [#60](https://github.com/Adzffs/GameEngine/pull/60) | [`389bed26`](https://github.com/Adzffs/GameEngine/commit/389bed26d08e7e94e50d13e783407bdf8a488217) | 19/21 | `src/World/World.cpp`; `tests/PlayerSaveTextCodecTests.cpp` |
| [#62](https://github.com/Adzffs/GameEngine/pull/62) | [`51f8df44`](https://github.com/Adzffs/GameEngine/commit/51f8df44050d099aa1b8158bccc3d1d7fa25d33d) | 18/19 | `CMakeLists.txt` |
| [#63](https://github.com/Adzffs/GameEngine/pull/63) | [`e79b8065`](https://github.com/Adzffs/GameEngine/commit/e79b8065438286c3ca76d96b2c5f5ebc241ac17c) | 5/5 | None |
| [#64](https://github.com/Adzffs/GameEngine/pull/64) | [`e1c05acd`](https://github.com/Adzffs/GameEngine/commit/e1c05acddd4694043018136521f080553e2b4aa8) | 7/8 | `docs/embervale/06-development/AUDIO_FEEDBACK_IDENTITY_2026-12-14.md` |
| [#65](https://github.com/Adzffs/GameEngine/pull/65) | [`33bc0f21`](https://github.com/Adzffs/GameEngine/commit/33bc0f2186734ca2b4d03d1aad0fa9f19717adea) | 3/3 | None |
| [#66](https://github.com/Adzffs/GameEngine/pull/66) | [`fc1b9f74`](https://github.com/Adzffs/GameEngine/commit/fc1b9f74e8fded4ab441778f7f58693f05b441df) | 3/3 | None |
| [#67](https://github.com/Adzffs/GameEngine/pull/67) | [`a95b1d22`](https://github.com/Adzffs/GameEngine/commit/a95b1d227cbc2ee6d6147bf7aa522235de8a92b8) | 4/4 | None |
| [#68](https://github.com/Adzffs/GameEngine/pull/68) | [`9a4f96a3`](https://github.com/Adzffs/GameEngine/commit/9a4f96a30ea3a6b6057cef4eb79b476b7818f914) | 2/3 | `CMakeLists.txt` |
| [#69](https://github.com/Adzffs/GameEngine/pull/69) | [`791702e2`](https://github.com/Adzffs/GameEngine/commit/791702e2e71b17a9a201ff93709fe589f7241ff7) | 1/1 | None |
| [#71](https://github.com/Adzffs/GameEngine/pull/71) | [`d4072b82`](https://github.com/Adzffs/GameEngine/commit/d4072b822878dde4d821a2cd5544a793324289b9) | 2/2 | None |

**104/123 path occurrences match exactly; 19 need reconciliation across 12 unique paths.** Eight of the 16 audited PR deltas match in full. This is not a mergeability, patch equivalence or release verdict. The candidate was constructed separately; at least #54–60 diverge by commit ancestry despite extensive identical content. Do not blindly merge their full histories again.

The nonmatching paths fall into three actionable groups:

1. Shared runtime and test files (graphics, tutorial, world, save codec, replay, CMake): inspect three-way differences against the exact PR base(s); preserve all intended behaviours, record the resolution and rerun the full serial SDL suite if runtime/test content changes. In particular #69's World.cpp and #71's CMakeLists.txt match the tested core, so do not overwrite those with older siblings.
2. #59's quest continuity document has 186 additional lines after the core's current prefix; the story probe is absent from the runtime tree by design of the external-probe workflow. Its latest head contains the exact same probe blob as #72's successful pinned external run. Retain the separate probe and its documentation or explicitly integrate and validate them; do not treat their absence as a lost runtime feature. #64's audio document also differs and needs preservation of the final #71 registration evidence.
3. Review-only tools: #61 `4cbf90e680efab305a735fbc94d38956f2756931`, #70 `0e386a9dcbd77d3e17cde838c2571e137b90cf46`, #72 `e7864b412615b92fd17f7cf5235f015232ab2e2b` all reported mergeable during this review. Keep them separate from the exact native runtime receipt. This record updates #61 only; it does not silently move the tested runtime or the child tool pins.

## Next executable work order

| Priority | Action | Acceptance evidence |
|---|---|---|
| P0 integration | Resolve the nonmatching shared paths one at a time; retain source-level rationale and choose one reviewed combined candidate against #50. | Complete exact-tree inventory, no unexplained delta, no overwritten contributors; new serial receipt for any changed runtime. |
| P0 progress | Preserve the now-reproduced full normal tutorial to Heart handoff as a separate acceptance fixture. | Four process exits/logs/reloads already reported for the pin; keep human onboarding/readability open. |
| P1 economy/combat | Execute the paired larger-batch Warden diagnostic with capacity checks; compare both routes and retain failures. | Same earned resources/seed/budget controls, actual coins, ticks, minimum HP, food use and reward/reload; do not splice disconnected durations into a continuous journey. |
| P1 release | Native Windows clean extraction, character selection, separate-slot recovery, unchanged developer save and physical-device sound. | Exact package hash, Windows build/environment, actual observed results. Dummy SDL does not satisfy these. |
| P1 world/UX | Observe the flat existing starter area and distributed services; retain Burger's #51 six-clue plan as proposed. | Uncoached navigation and readability, no map/canon edits until reviewed; no paid assets. |

Keep [#52](https://github.com/Adzffs/GameEngine/issues/52), [#53](https://github.com/Adzffs/GameEngine/issues/53), and existing roadmap/backlog statuses open; the clean pinned Linux results satisfy individual verification steps, not the whole milestone. GAME-006 remains planned; no networking, world expansion, new editor scope or release deployment takes precedence over these acceptance steps. CMake's [CTest reference](https://cmake.org/cmake/help/latest/manual/ctest.1.html) documents explicit parallelism, inventory and JUnit output; retain separate logs rather than aggregating retries into a clean run.

## Review method and limits

Inspected latest default branch, both roadmap versions, workshop backlog, 21 open PR titles and changed-path inventories, both open standalone issues, and latest #51/#59/#61/#70/#72 discussions. For each of the 16 rows, compared complete recursive Git trees for the exact recorded heads and core against the paginated PR filenames. Tree and path identity verified remotely; native checkout attempted again and failed DNS resolution of github.com. This record contains no new compile, test, package, gameplay, audio, balance, map, CI, master or release changes. No expenditure or canon decision.
