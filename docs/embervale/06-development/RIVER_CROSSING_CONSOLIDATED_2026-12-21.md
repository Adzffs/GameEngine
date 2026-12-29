# River Crossing consolidated review candidate — 21 December 2026

Scope: [#52](https://github.com/Adzffs/GameEngine/issues/52), QA-002 / REL-002 / GAME-004/005/007, roadmap order 1–4. **Review only, not a release or a direct master merge.**

## Decision and exact inputs

Default branch remains `756d207d2715360289841c0b59c1b92e35f62670`; workshop #50 remains `aad4cfaa9417199308292e3c44545c8e47769544`. Reviewed both roadmaps, workshop backlog, all 22 open PR titles and changed-file inventories, two open issues, recent #59/#61/#72 native receipts and Burger's #51 proposal. #51 remains proposed, not canon; excluded from the runtime candidate. No balance, spending, CI, release or master changes.

| Input | Exact head |
|---|---|
| [#73](https://github.com/Adzffs/GameEngine/pull/73), reconciled runtime and historical evidence | `5b7580b225fdbcd38319c11fad6b9d4863004f4c` |
| [#61](https://github.com/Adzffs/GameEngine/pull/61), latest integration tooling | `35575129a14881e94181eeb865ab88aa4edff53f` |
| [#70](https://github.com/Adzffs/GameEngine/pull/70), story receipt checks | `0e386a9dcbd77d3e17cde838c2571e137b90cf46` |
| [#72](https://github.com/Adzffs/GameEngine/pull/72), continuous replay | `e7864b412615b92fd17f7cf5235f015232ab2e2b` |

Combined these four heads with an explicit four-parent Git commit, [6d5519d](https://github.com/Adzffs/GameEngine/commit/6d5519d7040e19bbc026ae885897648318a622f4), tree `3357f83fd9e59db8c798bf807c4117cc437321df`. The shared tooling ancestor for #70/#72 is `4cbf90e680efab305a735fbc94d38956f2756931`. Both child deltas were disjoint; the latest #61 added only its audit document relative to that ancestor. Compared exact non-tree entries (path, mode, object type, blob SHA) with the #50 and tooling ancestor trees before applying any changes. No conflicting path changes required manual resolution. No force pushes or old sibling overwrites.

## Evidence

- The combined tree contains 1,240 non-tree entries, each checked by exact readback against the constructed union. Relative to #73: 21 changed paths (20 added, one modified). All four parent SHAs and resulting tree verified by GitHub commit readback.
- Relative to the historically tested runtime `d4072b822878dde4d821a2cd5544a793324289b9` / tree `232748e995dd7af16bc1e6cc04f4910adf54329b`, exactly 23 paths differ before this additional documentation: documentation, review scripts and their tests only. No production C++ source, CMake registration, content, asset, map or workflow changes. The subsequent record adds this Markdown file.
- [Full Linux SDL 142/142 and Python 92/92 receipt](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7894864150) and [four repeated continuous journey receipts](https://github.com/Adzffs/GameEngine/pull/72#issuecomment-7894364272) remain evidence for their exact original runtime and tooling pins, **not** new test results on this combined branch. Python discovery and documentation counts may increase.
- Fresh native `git ls-remote` failed DNS. No native checkout, production compilation, gameplay run, documentation link sweep or Windows/device acceptance was performed in this run. Remote tree verification is not a behavioral test.

## Reproduce and advance

Use a separate clean checkout of the consolidated branch for review tooling. Keep the exact historical runtime in a separate detached checkout for the existing strict-pin acceptance commands in [TESTING.md](TESTING.md) and [continuous story README](../../../tools/continuous_story/README.md). Do not loosen the replay's runtime/probe identity checks or claim results for a different tree. The external story probe remains explicitly pinned by the README, not copied into normal production or registered as CTest. The combined branch's added review tests should be exercised separately as well as a fresh complete native suite on the new candidate; preserve both sets of receipts with their own commit and tree IDs.

| Priority | Remaining work |
|---|---|
| P0 | Fresh native build, serial full SDL and Python discovery on combined candidate; run new review tooling tests and link checks |
| P0 | Verify clean Windows package, launcher, owned saves and recovery (REL-002 / QA-002) |
| P1 | Capacity-bounded earned supply batches, then continuous Warden completion for both routes (GAME-004/005/007) |
| P1 | Human usability, sound device, presentation and environmental polish evidence |

The combined review snapshot is not an integration approval for older runtime PRs, not a replacement for the separate #51 worldbuilding review and not a release candidate approval. No roadmap status or release gate is closed.

## 22 December follow-up: quest dialogue reference integrity

Scope: #52 / GAME-007, QA-002 and the future STUDIO-071 authoring contract. Child of the integrated package candidate `a5f297d0751d503e7dda5f58c3bab3384737661a`; no game catalogue, narrative, rewards, balance, map, saves, CI or Burger #51 lore changes.

Source review found a cross-reference gap in `ContentValidator::AppendQuestDefinitionValidation`: the primary recipient could reference a different NPC's valid dialogue; alternate reward recipients did not receive equivalent dialogue-node/ownership validation; TALK_TO_CHARACTER could target a monster. Such authored definitions can pass field validation but cannot be completed through the expected NPC interaction. Validate both recipient contexts against the registered friendly TALK interaction and dialogue, and require a talkable friendly objective target. Preserve the existing field-validation layer and combat objective behavior.

The six registered quests are unchanged. Extend the existing QuestDefinitionTests executable with eight positive/negative cases. An isolated GCC C++20 probe using the exact replacement method with mocked catalogues and field validation passed 10 scenarios with strict warnings and fatal UBSan (including non-talkable friendly NPCs). This does not execute the production catalogue, game, new integrated test cases or the full repository. Fresh native Git checkout failed DNS. Run QuestDefinitionTests, QuestDialogueIntegrationTests, QuestWorldIntegrationTests and the full pinned acceptance before integrating the child; retain older Linux receipts on their original commits. No roadmap status or gate is closed.

## 23 December follow-up: allocation-free spawn point validation

#52 / QA-002 / STUDIO-071: `AppendNpcSpawnValidation` previously constructed a complete blank Map for every point, even when passed huge dimensions; this can throw on allocation or make a batch unnecessarily expensive. The initial map has grass except the single seeded water tile at (10,10). Share its coordinate with the constructor, and check initial walkability in constant time and space before existing authored-object and NPC checks. This is a point query, not approval of huge maps: actual map size limits and published terrain validation remain independent. No map layout, spawn positions, collision rules, quests, rewards or save format change.

Six added expectations in ContentValidationTests exercise actual small-map parity, extreme dimensions, the seeded pond and invalid bounds. A separately reconstructed Map/Tile translation-unit probe compiled with GCC C++20, strict warnings and fatal UBSan passed 140,625 small-map comparisons and five extreme dimension/coordinate checks. This probe is limited to initial walkability, not the entire content validator. Native git ls-remote still failed DNS; run ContentValidationTests and the full pinned candidate suite before integration. No release gate or roadmap item closed. Extend existing draft #81 rather than creating a competing content-validation branch; #51 remains separate and unapproved.

## 25 December follow-up: synchronize the content-safety review lane

Scope: #52 / GAME-007 / QA-002 / STUDIO-071. This is a review-only integration candidate on #81, not incorporation into #74 or master. The default branch is still `756d207d2715360289841c0b59c1b92e35f62670`; inspected both roadmap/backlog versions, 29 open PRs, two open issues, recent acceptance receipts and Burger's separate proposed #51.

- Shared ancestor: `a5f297d0751d503e7dda5f58c3bab3384737661a`, tree `b290fab444e59ccf6ca582afc1f65b8156fe3b18`.
- Consolidated #74 input: `a2d60128774880b88661ae1237e8d89ff5604ee7`, tree `9783b18a79c825d1f5aae0b941b83f13c332b558`.
- Content-safety #81 input: `8c6219235f8c1bc67f12ab491edab4880f157b59`, tree `466c309b9464ccae1c4774248da603fe578925ad`.
- Complete recursive tree comparison by path, mode, object type and SHA found 15 #74 paths (review scripts, tests and documentation) and six #81 paths (five C++/header/test paths and this report), with zero overlapping changed paths. No deletions. Use a two-parent review commit on #81 with the exact union, plus this record; preserve the existing #81 source/test blobs and all #74 tooling. #74 remains a stable, independently testable baseline.

Native `git ls-remote` failed DNS in this environment again. No production compilation, CTest, Python discovery, Windows package, or gameplay replay was executed. The earlier 142/142 Linux SDL and 181/181 Python [receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162) remains attached only to `64780c1`. The earlier isolated #81 probes remain historical, not new native integration evidence.

**Next:** test the clean #74 pin first, then this #81 successor in a separate detached checkout and external evidence directory, following the [acceptance handoff](RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md). In addition to the stock required names, explicitly require `QuestDialogueIntegrationTests` and `QuestWorldIntegrationTests` in the appropriate native configuration after checking their registered names. Inspect `ContentValidationTests` and `QuestDefinitionTests` results, retain all failure/skip details, and compare to the #74 baseline before considering inclusion. Do not merge #81 into #74 or promote any roadmap/release gate without fresh evidence. No catalogue, rewards, map, saves, approved lore, paid assets, deployment or CI changes in this synchronization.

## 25 December 02:00 follow-up: validate registered dialogue catalogues

Scope: #52 / GAME-007 / QA-002 / STUDIO-071. Reviewed the unchanged master `756d207d2715360289841c0b59c1b92e35f62670`, 29 open PRs, two open issues, the master and consolidated roadmap/backlog, and #51's separate lore proposal. #74 at `a2d6012` and #81 at `cb1225e` both reported mergeable but draft at inspection; this is not test or release evidence. Ten relevant changed-file inventories checked: the content validator is already owned by #81, and no other inspected lane changes DialogueDefinitionTests. Keep #74 stable.

The full validator previously called per-dialogue validation independently, bypassing the existing cross-dialogue choice-ID uniqueness rule in ValidateDialogueDefinitions. It also did not check that a resolved definition's ID matched the registry key. Add a shared registration validator and call it from ValidateAll, preserving duplicate-key/missing-definition errors and forwarding catalogue diagnostics. No dialogue text, choice IDs, canonical content or save format changed. The registration pointers are borrowed only for the call; definitions are copied into the existing catalogue validator. This does not prove runtime dialogue dispatch safety or approve new lore.

Six new expectations in DialogueDefinitionTests cover the authored catalogue, a distinct individually valid dialogue with reused choice IDs (two expectations), repeated registry keys, missing registrations and mismatched keys. A native GCC C++20 isolated probe of the new registration method with a stub catalogue validator passed six cases (valid, duplicate, missing, mismatch, forwarded collision, missing plus collision), strict warnings and fatal UBSan. This exercises the new method's control flow, not the real catalogue or complete translation unit. Native Git checkout failed DNS; actual DialogueDefinitionTests, ContentValidationTests and full integration remain unexecuted. Next: run those two targets, QuestDefinitionTests and the pinned client/headless acceptance, with DialogueDefinitionTests explicitly required. QA-002, GAME-007 and STUDIO-071 are not promoted; no gate closed. No CI, deployment, paid credits or #51 changes.

## 25 December 04:00 follow-up: bounded recipe grid validation

Scope: #52 / GAME-004 / QA-002 and future item/recipe authoring. Review-only #81, based on `b2ff4b34c761bb21e960d0980898123a36919251`; #74 stays pinned at `a2d60128774880b88661ae1237e8d89ff5604ee7`. Reviewed master, both roadmap/backlog versions, 29 open PR titles, two open issues and Burger's #51 proposal; checked 13 relevant sibling/base changed-path inventories, none touching the recipe validator or its tests.

Grid recipe validation previously summed duplicate ingredient amounts in signed integers even after detecting invalid duplicates, and tagged recipes expanded every declared unit even after exhausting the nine slots. A malformed quantity could therefore cause undefined overflow or billions of loop iterations. Enforce the existing grid capacity before summing and before entering the tag expansion, retaining the existing field diagnostics and matching for in-range quantities. Non-grid recipes, canonical definitions, costs/rewards, runtime matcher, saves, art and lore remain unchanged. Reference: [SEI CERT INT32-C](https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/integers-int/int32-c/).

An isolated GCC 14.2 C++20 probe of the exact new capacity guard passed 10/10 cases (including exact capacity, split quantities, zero, INT_MIN, INT_MAX and duplicate extremes) with strict warnings and fatal UBSan. The old aggregation expression independently reproduced signed overflow for INT_MAX + 1 under UBSan. The probe uses mock ingredient/pattern types, not the production validator or matcher. Added eleven expectations in existing ContentValidationTests covering item/tag paths and a full tagged grid; these are not executed here. Native git ls-remote failed DNS. Run ContentValidationTests and full native acceptance before integrating #81, including production recipes and crafting gameplay. No roadmap task or release gate closed; #51 remains proposed.

## 25 December 06:00 follow-up: require quest and dialogue acceptance gates

Scope: #52 / QA-002 / GAME-007 / STUDIO-071. Reviewed unchanged master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap/backlog versions, 29 open PRs, two open issues, and Burger's separate #51 lore proposal. The baseline #74 is still `a2d60128774880b88661ae1237e8d89ff5604ee7`; the #81 input is `9d11ed3c4ad8208adc3a2cbebb6cf2330c4ff485`. Checked relevant competing path inventories, including the already-consolidated #61 runner. Keep #74 stable; extend the existing #81 lane only.

The pinned CMake registers DialogueDefinitionTests, QuestWorldIntegrationTests and QuestDialogueIntegrationTests unconditionally as headless tests. The stock runner's required-name inventory did not include them, although the preceding #81 report asked reviewers to require them explicitly. A missing registration could therefore produce a passing receipt for incomplete coverage. Add all three to the base mandatory set (30 base, 62 with client; #74's historical 27/59 handoff remains correct for that pin). Existing optional --require-test, all-inventory execution, JUnit nonpassing checks and source identity rules are unchanged. Add six repository regression methods, one per missing name in each mode.

Native checkout still fails DNS. Reconstructed the exact prior runner (Git blob `379cc17c9df3f8b3939b4b79f8daf139a4277ff7`) and applied the two-line addition (tested blob `8fb509308195ed681d3786a7dbe46c1b352761cb`). Disposable real Git/CMake 3.31.6/CTest/Ninja 1.12.1/Python 3.13.5 fixtures passed 14/14 scenarios: six omissions passed on the old runner (29 headless or 61 client fixture tests); all six omissions on the new runner rejected before CTest with the exact missing name; both complete controls passed (30/30 headless, 62/62 client fixture tests and one Python method each). The client fixtures use a stub SDL config and trivial CMake commands, not a compiled game or renderer. Six new repository test methods were added but not executed as part of the full repository module. No claim of production catalogue, C++ regression, Windows, gameplay, save recovery or release acceptance.

Next: run the original #74 pin with the three explicit --require-test arguments for a comparable baseline, and the latest #81 pin with its expanded defaults, each in a separate clean checkout/external receipt directory. Compare exact CTest names and nonpassing entries, full Python discovery and the continuous earned Warden journey, then Windows fresh extraction and recovery. QA-002/GAME-007 remain open; STUDIO-071 remains planned. No production code, canonical content, CI, master, #51 lore, spending or release changes.


## 26 December 00:00 follow-up: native map walkability parity

Scope: #52 / QA-002 / STUDIO-050, on #81 input `ceecfb169aae9550d74b1b6c64c141d2db1da2b7`. Master remains `756d207d2715360289841c0b59c1b92e35f62670`; #74 is now `c3fc94bc66716e3d722246f71d85f0854f73b677` and remains unchanged by this work. Reviewed 30 open PRs, two issues, both roadmap/backlog versions, #51 Burger proposal and 14 relevant parallel PR file inventories. No competing map/test paths in those inventories; the shared consolidation document must be reconciled when integrating. Keep #51 proposed.

Native Git checkout again failed DNS. Unlike the earlier isolated stub probes, compiled the **actual** Map.cpp and Tile.cpp with their four real headers, reconstructed from this PR and verified by git hash-object before compiling:

| Source | Exact Git blob |
|---|---|
| src/World/Map.cpp | `0995d1222da2bb5307cf965191e0a02416ba9235` |
| src/World/Map.h | `0df8fe80daa5f567e0b25f80f78a8441122331c0` |
| src/World/Building.h | `e2590a969ce1b6a0181629a46a8cc8cc6892f8db` |
| src/World/Tile/Tile.cpp | `656571a827bcfbfe4efc277c36ac23882794c667` |
| src/World/Tile/Tile.h | `8ec0f47ce0a6aa50a53abf617ff1bfc4ec4883b8` |
| src/World/Tile/TileType.h | `27327b0d1b55cfe9f067837701c35e07b3c78dc3` |

A scratch C++20 harness compared actual constructed maps with the allocation-free initial predicate for every width and height 0 through 32 and every coordinate from -1 through the upper bound inclusive (352,836 comparisons per run). Twelve additional checks covered INT_MIN/INT_MAX, pond neighbours and authored tile mutations. Passed 352,848/352,848 in each of four native executions: GCC 14.2 and Clang 17, each with -O2 -DNDEBUG and with -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer; all built with -Wall -Wextra -Werror. No sanitizer diagnostics. The harness used explicit failure checks, not assert. No mock Map, Tile or Building. This proves only the isolated initial-map predicate parity over those cases, not the whole content validator or real authored maps.

Expanded the existing ContentValidationTests parity loop to match the native probe; added three explicit expectations for the extreme inputs, pond neighbours and difference between initial and live collision. The complete repository test translation unit remains uncompiled and unexecuted. Do not use the initial predicate to validate live authored collision. No production changes. Next: native ContentValidationTests, DialogueDefinitionTests, QuestDefinitionTests and both quest integration suites on #81; then fresh paired client/headless acceptance and Windows package/recovery on a deliberately assembled candidate. QA-002 remains in progress; STUDIO-050 remains in progress; no release gate closed. No master, CI, deployment, paid credits, canonical lore or content changes.


## 29 December 12:00 — synchronize content and gameplay acceptance candidate

Scope: #52, ENG-002, QA-002, GAME-005/007. Review-only synchronization on #81, not a merge into #74 or master. Master is `756d207d2715360289841c0b59c1b92e35f62670`; both roadmap/backlog versions, 29 open PR summaries, issues #52/#53, recent #74/#79/#80/#81 evidence and eight relevant changed-file inventories inspected. Burger's #51 remains a separate proposed-lore lane.

- Common ancestor: `99fd60135dc8d07e7d1bbf0e737e197abc3f4ccb`, tree `1e04be7ba5b76821a413b1664ebb7641fd051db4`.
- Core #74: `0fdd9ed1bf73c2479ea2621643157d98cd336eb1`, tree `06e8294a02489e3dc299d79b855d2985ef2f27e0`.
- Content #81: `771e7c32a5a47369da72608f4dc3c269aa8ec511`, tree `85d65c4f68ddce2e17bfe403fa78cdf84fc4affe`.
- Full non-tree path/mode/type/SHA comparison: 16 core-only changes (including introductory Mossling regression coverage and paired receipt validation), 11 child-only changes (content validation, dialogue guidance, map initial walkability, native review runner and tests/documentation), zero intersecting changed paths, no child deletions. Preserve the exact union, with only this appended report differing from the child input's selected blobs. The intended combined tree has 1,255 non-tree entries. Preserve both parents and the previous frozen acceptance pin; no new gameplay balance changes.
- Interface review: the current paired receipt checker imports REQUIRED_TESTS, CLIENT_REQUIRED_TESTS and ctest_evidence from the child runner; its additional three story gates are already in the child's required set. No competing changes to these two source paths since the common ancestor. This is source inspection, not execution.

Native `git ls-remote` again failed DNS. The combined source is not verified by a native checkout, compiler, actual CTest/Python run, or Windows save recovery. Do not reinterpret older Linux receipts as belonging to this merged tree.

**Execution order:** keep the frozen #74 acceptance baseline independently testable. Then build this synchronized #81 candidate in a separate clean checkout and external receipt directory with the exact commit/tree, run the full headless and SDL pair, including ContentValidationTests, DialogueDefinitionTests, QuestDefinitionTests, QuestWorldIntegrationTests, QuestDialogueIntegrationTests and StarterTutorialCheckpointTests; run both Python review-tool modules together to exercise the paired checker/runner interface. Compare test inventories and receipt results, then perform clean Windows extraction/relaunch/recovery and both earned starter-to-Warden routes. Preserve #79/#80 as separate funding experiments and #82 as a separate map trial until independently verified. Do not lower tonic targets or change rewards based on this synchronization. ENG-002/QA-002/GAME-005/007 remain in progress; GAME-006 and REL-002 acceptance remain open. No release, CI, spending, deployment, master or canon change.
