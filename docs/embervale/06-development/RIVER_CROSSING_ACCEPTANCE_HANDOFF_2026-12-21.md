# River Crossing acceptance handoff — 21 December 2026

Scope: #52, QA-002, GAME-005/007, REL-002; roadmap order 1–4. Review branch only, not a release or master merge.

## Integrated review inputs

- #74 base `a0fff34dda86994787077607931e5c961310d98e`
- #75 archive verification `8fe0219b3b972eb0f9cf0449c8036a1d2e8e6293`
- #76 continuous-story Python discovery `b2ba542a95c6124e224509912474f209dcd86711`

All three heads were re-read before assembly. Relative to #74, #75 changes four files and #76 changes two; no overlap, no deletions. Preserve both exact source and test blobs with a three-parent commit, rather than opening another sibling PR. No C++/CMake/gameplay/map/assets/save schema/CI changes. Both prior PRs' focused synthetic receipts remain evidence for their own revisions; no new native execution is claimed.

Default branch inspected at `756d207d2715360289841c0b59c1b92e35f62670`; reviewed both roadmaps, consolidated backlog, 25 open PR titles and changed-file inventories, two open issues, #59/#61/#72 receipts and #51 proposal. #51 is not approved canon and remains excluded.

## Fresh consolidated acceptance (not yet run)

Use a clean detached checkout of the exact reviewed #74 successor, separate from the developer's active tree. Choose an empty/nonexistent external evidence directory. Record the expected commit and tree from GitHub before checkout, and substitute those full values below (do not accept whichever revision happens to be checked out). Use Ninja and SDL 3.4 or newer, as required by the existing registered tests. Example from the clean checkout, with `PIN`, `TREE`, `SDL_DIR` and `EVIDENCE` set explicitly:

```sh
python -B tools/run_headless_review.py . "$EVIDENCE" "$PIN" "$TREE" \
  --jobs 8 --test-jobs 1 --sdl-dir "$SDL_DIR"
```

As of 24 December, the runner requires `AudioPcmPeakTests` in both modes and selects Ninja explicitly in client mode, where `WorldArtPackagingIntegration` is mandatory. Historical runner versions still need the explicit `--require-test` options and a Ninja configuration. Ninja must be available in the acceptance environment; ordinary headless generator selection is unchanged. Review the receipt, complete JUnit inventory, Python discovery (including both newly integrated modules), documentation log and every failure/skip. Do not combine isolated retries with a failed full sweep. Keep the exact historical runtime/probe pins in the [continuous-story reproduction](../../../tools/continuous_story/README.md) distinct from this successor; that harness stops at Heart acceptance, not Warden completion. The [release process](RELEASE_PROCESS.md) remains the Windows clean-extraction and save recovery procedure. Do not publish a release from this review.

## Evidence and remaining gates

- Previous full Linux SDL 142/142 and Python 92/92: [original native receipt](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7894864150), not this successor.
- Previous four continuous replay attempts: [original native receipt](https://github.com/Adzffs/GameEngine/pull/72#issuecomment-7894364272), not this successor.
- #75 and #76 retain their individual fixture evidence. Current native `git ls-remote` failed to resolve github.com; no production build, full Python suite, Windows package execution, human playtest or physical audio acceptance in this run.
- Next: run the fresh exact-pin consolidated native acceptance above, then Windows clean extraction/owned-save recovery. After that, capacity-bounded earned supply experiments and continuous Warden completion for both routes. No roadmap or release status is promoted by this integration.

## 24 December 2026 — exact-pin acceptance queue and receipt review

The inspected #74 source at 20:00 was [`eaf8278`](https://github.com/Adzffs/GameEngine/commit/eaf8278fe87859b3dde052d4e603b97b72465d3c), tree `f29daf2c68b389046b7b541eeb336af128e1a545`. This is an inspected source identity, not an executed acceptance result. The documentation-only successor also needs its own receipt. Before running, capture the full **live** [#74](https://github.com/Adzffs/GameEngine/pull/74) head SHA and its commit tree from GitHub, then use those exact values as PIN and TREE; do not substitute a local HEAD just to satisfy the preflight. If the branch advances, retain the original receipt at its original pin and review the new changes before choosing a new candidate.

### Evidence checklist

1. In an ordinary shell without repository-local Git overrides, clone into a new directory, fetch the #74 branch, and detach at the selected PIN. Keep the evidence directory outside this checkout and nonexistent before running. Do not reuse a working developer tree or live player slot. Verify SDL3 >= 3.4, Ninja, compiler, Python and CMake/CTest availability; record actual versions.
2. Run the serial client command above. Inspect `receipt.json`: exact commit/tree, client scope, `test_jobs: 1`, every step exit code, `missing_required: []`, and `ctest_nonpassing: []`. At the inspected source there are 27 base required names plus 32 client names (59 total), **not** 59 expected total tests. Retain the complete `inventory.log`, `ctest.junit.xml`, and step logs. Require the inventory and JUnit counts to agree. In particular, the packaging test must be present and passing.
3. Inspect `python-tests.json` and the receipt's embedded Python results, including `nonpassing_details` (IDs and skip reasons). `commands_passed` alone is insufficient for a claim that every discovered Python test passed: require `all_discovered_passed: true` for that claim. Record each remaining skip/expected failure as a limitation; never silently promote it. Retain `documentation.log`. New audio, Studio and story checkout checks have isolated evidence only, not an integrated pass on this pin.
4. Repeat the runner without `--sdl-dir` into a different nonexistent output directory to exercise a genuinely SDL-free build; the client receipt does not prove that configuration. Preserve failures and rerun into a new directory, not over the first evidence.
5. For Windows, follow the [release process](RELEASE_PROCESS.md) and [save-safety record](PLAYER_SAVE_SAFETY_2026-12-11.md). Keep the archive hash, toolchain, clean-extraction path, launcher outcomes, isolated slot save/relaunch/recovery evidence and before/after developer-save hashes. Dummy-driver Linux results do not establish these results or device audio, GPU rendering or human usability.

### Parallel work disposition at the inspected source

Comparison uses GitHub changed-file lists and exact blob IDs in the non-truncated #74 tree. Different blobs are not necessarily merge conflicts; absent paths are not necessarily missing requirements. These are review decisions, not merged features.

| PR | Identical / different / absent paths | Next action |
|---|---:|---|
| [#78](https://github.com/Adzffs/GameEngine/pull/78) packaging | 3 / 0 / 0 | Already byte-identical; do not cherry-pick again. Execute clean Windows verification. |
| [#79](https://github.com/Adzffs/GameEngine/pull/79) Warden | 0 / 1 / 9 | Separate historical-runtime experiment; preserve its handoff delta when reconciling documentation. |
| [#80](https://github.com/Adzffs/GameEngine/pull/80) matched funding | 0 / 0 / 10 | Stacked on #79; run matched native arms, retain failures and actual measured supply/pacing. No production balance change. |
| [#81](https://github.com/Adzffs/GameEngine/pull/81) content safety | 0 / 6 / 0 | Review the five C++/test changes and one documentation delta against the consolidated source; run focused native content/quest tests before inclusion and then repeat integrated acceptance. |
| [#82](https://github.com/Adzffs/GameEngine/pull/82) geography | 0 / 3 / 6 | Separate candidate; native route tie-break, dynamic hostile behaviour, import and matched captures are unverified. Keep canonical map unchanged. |
| [#51](https://github.com/Adzffs/GameEngine/pull/51) Burger lore | 0 / 2 / 3 | Proposed only; no adoption or runtime dependency without approval. |

Order remains progress protection (QA-002 / REL-002 / GAME-011), recoverable starter routes (GAME-004/005/007), then pacing and presentation. [Issue #52](https://github.com/Adzffs/GameEngine/issues/52) and [#53](https://github.com/Adzffs/GameEngine/issues/53) remain open. No gate is promoted by this source review.

## 25 December 2026 — integration disposition refresh (20:00 UTC)

The previous table is historical. Default branch remains `756d207d2715360289841c0b59c1b92e35f62670`. The inspected [#74 head](https://github.com/Adzffs/GameEngine/commit/9978c9973ef9ff528ac817df14f02d4c5c741820) has tree `f4f41b65fd284bc8ed806508896ab0e8dd0f33a9` and 1,248 non-tree entries. Review of 30 open PR titles, two open issues (#52/#53), master and candidate roadmap/backlog, and the latest eight relevant PR path inventories found the following disposition. This records source identity and prior scoped evidence, not new gameplay results.

| PR / inspected head | Identical / different / absent / deleted | Disposition and next evidence |
|---|---:|---|
| [#78](https://github.com/Adzffs/GameEngine/pull/78) `40ec5dc` | 2 / 1 / 0 / 0 | Package source and transaction tests identical; RELEASE_PROCESS.md retains #78 text plus the later Windows namespace preflight. Do not replay the older package PR. Run the actual Windows package, extraction, launcher and isolated save/recovery checks. |
| [#77](https://github.com/Adzffs/GameEngine/pull/77) `88d7f4b` | 0 / 2 / 0 / 0 | Capacity experiment; keep separate from the default story harness. |
| [#79](https://github.com/Adzffs/GameEngine/pull/79) `081dc99` | 0 / 1 / 9 / 0 | Historical runtime experiment and Warden endpoint; reconcile only the necessary handoff delta when integration is warranted. |
| [#80](https://github.com/Adzffs/GameEngine/pull/80) `c1ae43e` | 0 / 0 / 11 / 0 | Child of #79, now with independent coin reward checks and 26 comparison metrics. Run equal-policy matched arms twice each, preserve raw logs and failures; actual pacing and steel-bar delivery are not established by synthetic logs. |
| [#81](https://github.com/Adzffs/GameEngine/pull/81) `ceecfb1` | 0 / 10 / 0 / 0 | Seven C++/test paths, two acceptance-runner paths and one evidence document differ. Focused native quest, dialogue, content and spawn checks first. Preserve #74's later recovery changes when assembling a new candidate; never replace the whole tree. |
| [#82](https://github.com/Adzffs/GameEngine/pull/82) `4debfee` | 0 / 3 / 6 / 0 | Optional viewing and mining/workshop routes now audited; native Node, importer, actual movement and paired renderer captures pending. Keep landmark draft separate from canonical world. |
| [#83](https://github.com/Adzffs/GameEngine/pull/83) `00a372d` | 0 / 1 / 1 / 0 | Descriptor-based art resource reads; isolated Linux checks only. Run new regular-read tests, existing asset tests and Windows checks before inclusion. |
| [#51](https://github.com/Adzffs/GameEngine/pull/51) `a0972bf` | 0 / 2 / 3 / 0 | Burger's optional clue brief remains proposed; no runtime dependency or canon adoption. |

Totals: 52 changed-file entries (counted per PR; overlapping paths are counted again), 2 identical, 20 different, 30 absent, 0 deleted. Identity comparison uses path, object type, mode and SHA; a different blob does not itself prove a merge conflict. The #78 documentation comparison additionally confirms no old lines are missing; it is a line-content comparison, not semantic validation.

### Prevent acceptance scope drift

- On the inspected #74 runner: 27 base + 32 client mandatory names (59). On #81: 30 base + 32 client (62), adding `DialogueDefinitionTests`, `QuestWorldIntegrationTests`, `QuestDialogueIntegrationTests`. These are minimum registration gates, not expected complete suite totals. Require those three suites explicitly using repeated `--require-test` options for the #74 review as well, if the registered names exist on that pin; if missing, retain the failure and investigate rather than silently dropping the requirement.
- The 25 December Studio recovery duplicate-key safeguard on #74 changes its source identity. Retain its separate focused evidence, and run the actual recovery test module on the exact accepted pin. Do not reuse the earlier 142 SDL / 181 Python receipt as a pass for this revision.
- Freeze one exact source commit/tree for the complete serial client and independent SDL-free runs. Keep new proposals on review branches while verifying; a documentation-only successor also has a different commit/tree. Compare receipt identity against the selected GitHub pin, not an assumed moving branch tip.
- Once the baseline is verified, review #81 and #83 as separate deltas with their native focused tests, then construct a fresh candidate only after checking overlap. Rerun full acceptance on that candidate. Do not interpret GitHub mergeability as test or design acceptance.

Roadmap: QA-002 / REL-002 / GAME-011 progress protection remains P0, GAME-004/005/007 recovery and progression next, then ART-002/004/007, QA-005 and Studio presentation. No backlog completion, milestone or release gate changes; multiplayer, expansion and public release remain deferred.

Fresh `git ls-remote https://github.com/Adzffs/GameEngine.git refs/heads/master` failed with DNS resolution in this environment. The new review is based on GitHub API source reads and inventory comparisons, not native compilation, complete documentation validation, Windows execution, physical audio, renderer or human acceptance. No changes to runtime, art, map, saves, CI, master or canon.

## 25 December 2026 — paired acceptance summary preflight (22:00 UTC)

QA-002 / REL-001 / REL-002; inspected #74 parent `746249abfbe0ddb6ef51ac015989e63e544b18af`. The earlier handoff requires independent client and SDL-free receipts, but manual comparison can accidentally combine historical pins or overlook a successful runner exit with skipped Python tests. Add the read-only [receipt pair checker](../../../tools/check_review_pair.py) and [synthetic regression suite](../../../tests/test_review_pair.py). It uses the runner's mandatory names plus the three story suites already identified above. No change to the runner, package, runtime or release gates.

Select one independently reviewed candidate commit/tree. For **both** runner invocations add `--require-test DialogueDefinitionTests --require-test QuestWorldIntegrationTests --require-test QuestDialogueIntegrationTests` unless a newer runner already requires them. After running both in distinct evidence directories, from that candidate checkout run:

```sh
python -B tools/check_review_pair.py "$CLIENT_EVIDENCE/receipt.json" "$HEADLESS_EVIDENCE/receipt.json" "$PIN" "$TREE"
```

The checker requires the same externally supplied full pins, distinct client/headless scopes, serial execution, mandatory registration names (at least 62 client and 30 headless on the inspected runner), consistent passing CTest counts, all mandatory command steps with zero exits, and complete Python discovery with no skips or other nonpassing entries. Duplicate JSON fields are rejected. A successful summary check still prints `release_approved: false`. It does not authenticate receipts, inspect raw JUnit/inventory/step logs or prove the underlying execution; inspect those independently. A skipped test requires explicit review, not relabelling the receipt as a complete pass. Windows package/extraction, developer-save preservation, story completion, physical-device and human acceptance remain separate.

Evidence: five actual new test methods executed on a disposable local reconstruction in normal and optimized Python (10/10 executions), including CLI exit behavior, wrong pins/scopes, missing story registrations, nonpassing or incomplete command/test counts, Python skips/details, malformed inputs and duplicate keys. The local runner substitute contains only its two mandatory-name sets transcribed from the inspected runner, not the actual build workflow; no production receipt or full test suite executed. New source/test Git blob hashes match the executed files. Reproduce with `python -B -m unittest discover -s tests -p test_review_pair.py -v` and repeat with `-O`.

Coordination: master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmaps/backlogs, 30 open PRs, two issues, #51 proposal and the other 29 PR file inventories reviewed. No other PR has either new tool/test path; #79 has an earlier handoff delta, so preserve its separate experiment instructions at reconciliation. Keep one consolidated lane rather than opening another PR. Native GitHub checkout still fails DNS. No merge to master, public announcement, spending, CI change, deployment or gate promotion. REL-001/002 remain planned, QA-002 in progress. Next obtain the exact-pin full client/headless receipts and verify Windows recovery before integration of #81/#83 or public-facing work.

## 26 December 2026 — paired raw artifact preflight (02:00 UTC)

QA-002 / REL-002 / GAME-011 progress protection. The summary-only checker deliberately did not inspect the underlying CTest inventory or JUnit/Python reports. Add an opt-in read-only artifact check using the pinned runner's existing JUnit parser, without changing the runner (which has a separate #81 delta). For acceptance use the same previous invocation with `--verify-artifacts` appended. Keep each receipt in its own original evidence directory with `inventory.log`, `ctest.junit.xml` and `python-tests.json`. Require both summary_checks_passed and artifact_checks_passed; a summary-only pass is not a substitute.

The artifact check rejects missing/malformed files, duplicate or substituted inventory names, missing mandatory registrations, JUnit names/outcomes inconsistent with the receipt, differing Python reports (including boolean/integer substitutions) and two receipts in the same directory. It is not authentication, a command-log audit, a full production execution or release approval. Retain original evidence separately; inspect command logs, the Windows package and actual save/recovery and playthrough evidence. Historical summary-only mode is unchanged.

Verification: seven actual test methods run in normal and optimized Python (14/14 executions), including two new methods with disposable synthetic client/headless receipt, inventory, XML and Python report files. Original checker and test blobs were reconstructed exactly (020eb189a00a4cc658a2e566288747479a349d13 and eacffde1e2ca53a2cba16f76a4f02a5d1706cc1d); local dependency contains the pinned runner's mandatory sets and exact JUnit parser, not its full workflow. Tested new tool/test blobs 34b971cefa286abb0297088351b84dcce068f1ce and 8bc0c1eac4a1000c554b37b973344f0e84a3eddd. Reproduce with `python -B -m unittest discover -s tests -p test_review_pair.py -v` and repeat with `-O`.

Coordination: default master 756d207d2715360289841c0b59c1b92e35f62670, consolidated parent c3fc94bc66716e3d722246f71d85f0854f73b677, both roadmaps/backlogs, 30 open PRs and two issues inspected. Other 29 open PR file inventories checked; no overlap on the checker/test files, #81 modifies the runner and #79 has an earlier handoff delta. #51 remains proposed lore, #74 remains primary review candidate. Native Git checkout still fails DNS; full native acceptance, Windows recovery and production gameplay remain unverified. No runtime, save format, CI, spending, deployment or release gate changes. Next: obtain full serial receipts for the refreshed pin and verify clean Windows recovery before expanding scope.

## 26 December 2026 — content safety integration readiness (20:00 UTC)

Scope: #52, QA-002 / GAME-007 / STUDIO-050; evidence-only update of the existing review lane. Master remains `756d207d2715360289841c0b59c1b92e35f62670`. Review #74's inspected source and #81's independent child before combining either. The following pins are historical inspection inputs, not claims that these builds have passed:

| Input | Exact commit | Exact Git tree |
|---|---|---|
| #74 inspected baseline | `f6b9405733389e5de538c701178268d40133d603` | `a9ccb63b22f70934a1c5c5b5438597f6c939b278` |
| #81 fork point | `a2d60128774880b88661ae1237e8d89ff5604ee7` | `9783b18a79c825d1f5aae0b941b83f13c332b558` |
| #81 content safety candidate | `a33b6b2a6a78e6bd065d057f33dca2e4ac96a436` | `090c2f7d2de8879d7fff4d0ed75cd30b5e3d4b60` |

### Three-way source disposition

The complete recursive GitHub trees have 1,251, 1,248 and 1,248 non-tree entries respectively (none truncated). Compare path, object type, mode and SHA, treating a missing entry as distinct. All ten #81 changed paths are identical at the fork point and the inspected #74 baseline; no additions/deletions on #81. The 13-path #74 delta since the fork point is disjoint from those ten paths, including three new files. **No overlapping changed path at these pins; not a proof of semantic compatibility or permission to integrate before testing.** The table shows #81 target blob IDs (abbreviated to 12 hex digits for readability; use full IDs from the pinned tree for any actual assembly).

| Path | #81 target blob prefix |
|---|---|
| `docs/embervale/06-development/RIVER_CROSSING_CONSOLIDATED_2026-12-21.md` | `b785255f5d0a` |
| `src/Content/ContentValidator.cpp` | `b7bcc5c32a86` |
| `src/Content/ContentValidator.h` | `4e9fc48065be` |
| `src/World/Map.cpp` | `0995d1222da2` |
| `src/World/Map.h` | `0df8fe80daa5` |
| `tests/ContentValidationTests.cpp` | `ada62ab1706c` |
| `tests/DialogueDefinitionTests.cpp` | `4595d2a6d266` |
| `tests/QuestDefinitionTests.cpp` | `e6017d7b0cbe` |
| `tests/test_run_headless_review.py` | `80b37c0386ae` |
| `tools/run_headless_review.py` | `8fb509308195` |

The seven C++/test files cover quest ownership/recipient references, dialogue catalogue registrations, grid recipe quantity bounds and initial-map spawn walkability. The runner adds three mandatory quest/dialogue registrations; direct text comparison found only the comment and required-name line added. Preserve the later #74 persistence codec, crash/save tests, Studio recovery code/tests/guide, descriptor-safe art reader/tests, paired receipt checker/tests, story timing checker and evidence/handoff changes. Do not replace #74 with the older child tree. #60 and #61 touch some of the same historical content/runner paths, but their later consolidated base versions are the ones compared above; do not replay those PRs independently.

### Acceptance sequence and stop rules

1. Freeze the inspected #74 source or a deliberately reviewed successor (record its actual commit and tree, including any documentation-only changes). Use the serial client and independent SDL-free runner commands above, with all three explicit story `--require-test` options. Retain the original inventories, JUnit, Python reports and command logs. Verify both using the paired checker with `--verify-artifacts`. A clean Linux result is not a clean Windows result.
2. In a separate clean detached checkout of #81, exercise `ContentValidationTests`, `DialogueDefinitionTests`, `QuestDefinitionTests`, `QuestWorldIntegrationTests`, and `QuestDialogueIntegrationTests`, and the runner regression module. Run the full native client/headless sweeps there too (30 base/62 client required registrations, not total tests). Use different external evidence directories. Its branch lacks the later #74 recovery/art/pair-checker changes: do not interpret fewer discovered tests as a regression or as a pass for the newer candidate. Inspect the raw receipts against their own pin. The expanded #81 native map parity probe is isolated evidence, not a successful full production compile.
3. Only after those focused native and full baseline checks pass, re-fetch both live heads and recompute the three-way inventory. If unchanged, assemble a new review-only candidate with the ten exact #81 blobs on the verified #74 tree; retain both parent identities. Compare the full resulting tree and verify every other entry remains unchanged (at these inspected pins, 1,241 untouched non-tree entries). If either head moves or a path overlaps, review the delta first. Do not merge to master, close sibling PRs, or assume source-level disjointness is sufficient.
4. Run full serial client and independent headless acceptance again on the newly assembled exact pin, with paired raw artifact checks. Preserve failures and separate retries. Follow with clean Windows packaging/launcher/update/rollback and isolated save/relaunch/recovery, continuous earned Warden journeys for both routes, then renderer/device/human acceptance. The historical #72 timing endpoint is Heart acceptance, not Warden completion; #77/#79/#80 remain separate matched funding experiments. No economy or combat change based solely on those timings.

### Coordination and status

29 open PRs (all 28 other changed-path lists), both open issues #52/#53, default and candidate roadmap/backlog, recent default/candidate commits and Burger's [#51 lore proposal](https://github.com/Adzffs/GameEngine/pull/51) reviewed. #83 is now closed; its two exact art reader/test blobs are present in #74 (4d62f68172d1bbc37ce68e0b17432757e95b9826 and d18528946f9df2db9d7d54f1495f93161573f27f). Do not replay it. #82 remains a landmark/route experiment, #51 proposed canon only. #74 and #81 were draft and reported mergeable at inspection; that is not acceptance.

QA-002, GAME-005/007/011 and STUDIO-050 remain in progress; GAME-006, REL-002 and STUDIO-071 remain planned. Preserve existing backlog priorities and distinguish the studio's operational P0 verification queue from formal backlog priority labels. Native `git ls-remote https://github.com/Adzffs/GameEngine.git HEAD` failed DNS again. The evidence in this section is remote tree/path identity and source review, not native testing or full documentation validation. No implementation transplant, gameplay/map/art/save/CI changes, spending, deployment, release gate promotion or master merge. Next action is the exact-pin native acceptance, not another speculative gameplay adjustment.

## 26 December 2026 — paired registration scope preflight (22:00 UTC)

QA-002 / REL-002 / GAME-011. On parent `3d436411dfacbe4da35ee799f3545e622b44cfb9`, each artifact inventory could agree with its own receipt and JUnit while the two inventories disagreed on nonmandatory headless registrations. The existing `--verify-artifacts` check now additionally compares the exact set of tests labelled `headless` in the client inventory to all tests in the independent headless inventory; it rejects unlabelled/non-headless entries in the latter and malformed or duplicate LABELS properties. A mismatch is a review stop, not proof of a production bug; inspect generator/platform differences and retain both original inventories rather than editing evidence. Summary-only mode and the runner remain unchanged. This is still a consistency check, not authentication or release approval.

Evidence: a disposable native CMake/Ninja project confirmed CTest JSON-v1 emits LABELS as a list and `-L headless` selected the expected test. Eight isolated helper scenarios passed in each of normal and optimized Python (16 scenario executions), covering the valid pair, both directions of divergence, non-headless and unlabelled entries, malformed labels/properties and duplicate LABELS. Helper blob `91e627b64b0df571c5f9f0f79256dadc054d8f77` was tested with a local JSON reader substitute; the expanded repository CLI regression method was not executed here. Reproduce on a real checkout with `python -B -m unittest discover -s tests -p test_review_pair.py -v` and repeat with `-O`.

Coordination: default and candidate roadmaps/backlogs, 29 open PRs and all 28 other changed-path inventories, two open issues and Burger's #51 proposal inspected. Neither checker nor test overlaps; #79 has an older handoff delta, so preserve its experiment instructions. #81 retains its independent runner/content changes. Native git ls-remote failed DNS; no integrated client/headless build, Windows install, story, renderer or human acceptance. QA-002 remains in progress, REL-002/GAME-006 planned; no runtime, map, save, CI, spending, deployment, master or release gate change. Next: freeze one reviewed pin and collect actual paired receipts before integrating further changes or public-facing work.

## 27 December 2026 — paired command log retention preflight (00:00 UTC)

QA-002 / REL-002. Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, consolidated parent `7cc573fc4ba021c4d2039dc6a47b9701c11a14a2` (tree `4e7fa4dfc748eff3a383cdac7d3fde56d8feb24f`), default/candidate roadmaps and backlogs, 29 open PRs and all 28 other changed-path inventories, both open issues, and #51 proposed lore. No other open PR modifies the paired checker or its tests; #81 has an independent runner change and #79 an older handoff delta. #74 remains the primary review-only lane.

The previous artifact checker could pass even when the build, configure, CTest and other command logs were missing. In `--verify-artifacts` mode require each pinned runner step's exact adjacent `<name>.log` reference and a regular non-symlink file; reject unexpected step names and redirected paths. Empty files are not rejected merely for their size, and presence does not validate contents, commands, provenance or actual execution. Retain and independently inspect original logs. Summary-only behavior is unchanged. Existing inventory/JUnit/Python and paired registration checks remain in force. The runner, runtime, map, CI and save format are unchanged.

Verification: the exact new helper was exercised with an isolated Python harness on the local filesystem, once normally and once with optimization (2/2 test methods passed, including valid logs, missing files, directory, four invalid references, unknown step and symlink). The permanent test and expanded CLI fixture are included but not executed in this run. Native Git checkout again failed DNS. Full production acceptance, Windows installation/recovery and continuous story evidence remain pending. No release gates closed; QA-002 remains in progress, REL-002/GAME-006 planned. Freeze a reviewed source pin for actual native acceptance; no speculative content expansion or master merge.

## 27 December 2026 — paired Python discovery consistency (02:00 UTC)

QA-002 / REL-002; master `756d207d2715360289841c0b59c1b92e35f62670`, consolidated parent `d9c65d33dbb4b03fe71b896e8d60164470dd60fd`, tree `b81e8225c09016fe24a10d0c4b9d990f4bf1f1eb`. Reviewed both roadmap/backlog versions, 29 open PRs and the 28 other changed-path inventories, open issues #52/#53 and Burger's #51 proposed lore. Neither checker nor test overlaps another PR; #79 has an earlier handoff delta, and #81/#61 touch the runner, which is intentionally unchanged.

The runner discovers the same source-tree Python suite independently for both modes. Previously, two individually complete but differently sized Python runs could satisfy the paired summary check. Compare the discovered counts only after both individual summaries validate, rejecting differences in both directions before any raw artifact checks. The [Python unittest discovery contract](https://docs.python.org/3/library/unittest.html#test-discovery) permits discovery differences by environment/custom loading; treat a mismatch as an investigation stop rather than a production defect. Equal counts do not prove equal test identities or authenticity. Preserve both logs and investigate environment differences; do not edit receipts to make them match.

Verification: three isolated unittest methods passed in normal and optimized Python (6 method executions, including equal/unequal counts, invalid individual summaries and invalid source pin). The local reconstruction exercised the new check_pair body with a substituted per-receipt validator, not the full production checker. Added a permanent regression method that validates both real individual summaries before comparing them; that repository method is not executed here. Native Git checkout still fails DNS. Full production builds, Windows installation/recovery and story/device acceptance remain pending. No runtime, CI, spending, deployment, public announcement, master merge or release gate change. QA-002 remains in progress; REL-002/GAME-006 planned. Next: freeze and execute native acceptance rather than treating preflight coverage as game readiness.


## 28 December 2026 — frozen baseline and synchronized content candidate disposition (20:00 UTC)

Scope: ENG-002 / QA-002 / GAME-005/007/011 / REL-002, #52/#53. The 26 December ten-path comparison above is superseded for integration planning by the following **inspected** source identities. Keep the already selected baseline from [Current status](../01-current-state/CURRENT_STATUS.md) frozen; a moving draft branch is not an acceptance pin.

| Role | Full commit | Full Git tree |
|---|---|---|
| Frozen baseline (run first) | `9177987f3c1e1be57c919de4561ef8d38aa1c5c8` | `73551994909e442d1f81ab9ae9bec0bab2d4f509` |
| Current #81 base / shared ancestor | `99fd60135dc8d07e7d1bbf0e737e197abc3f4ccb` | `1e04be7ba5b76821a413b1664ebb7641fd051db4` |
| Inspected #74 | `a9190ef1b3873ac5538fc45f1828a4a191b2bf4d` | `6dcce7ece6d62083aeecf533a04734e711208ecc` |
| Inspected #81 | `771e7c32a5a47369da72608f4dc3c269aa8ec511` | `85d65c4f68ddce2e17bfe403fa78cdf84fc4affe` |

### Exact delta and ownership

All three recursive trees for the shared ancestor, inspected #74 and inspected #81 contain 1,252 non-tree entries and report no truncation. Comparing path, mode, type and full object SHA gives **5 #74-only changed paths, 11 #81-only changed paths, zero overlap, 1,236 unchanged paths**; no additions or deletions. The eleven candidate paths match the current #81 PR file list. This is a source-identity comparison, not semantic compatibility or a successful merge/build. [GitHub compare guidance](https://docs.github.com/en/pull-requests/how-tos/commit-changes/comparing-commits) explains commit comparisons.

| #81 changed path (relative to shared ancestor) | Target blob SHA |
|---|---|
| `docs/embervale/06-development/RIVER_CROSSING_CONSOLIDATED_2026-12-21.md` | `b785255f5d0aac3b7ca4132d4bcca768837f68f7` |
| `src/Content/ContentValidator.cpp` | `b7bcc5c32a86d907f73239d5ef6e53c12103535d` |
| `src/Content/ContentValidator.h` | `4e9fc48065be5166b2b06d8a42a4474f1951a247` |
| `src/Dialogue/DialogueDefinitionDatabase.cpp` | `81e2a7f02b93bdd2ee2444326ff45d0f75306769` |
| `src/World/Map.cpp` | `0995d1222da2bb5307cf965191e0a02416ba9235` |
| `src/World/Map.h` | `0df8fe80daa5f567e0b25f80f78a8441122331c0` |
| `tests/ContentValidationTests.cpp` | `ada62ab1706cae419eebde6c9d6570218dd879eb` |
| `tests/DialogueDefinitionTests.cpp` | `106848bc68877812d28c9deb56e1d0b4349a6a05` |
| `tests/QuestDefinitionTests.cpp` | `e6017d7b0cbe7ebe577e0639cff0e6e0f95be232` |
| `tests/test_run_headless_review.py` | `909c052bb7e6bf50f4f077e420c172f439761809` |
| `tools/run_headless_review.py` | `48b4f62408b273a2b5b783c0ce2786e3553bd3a3` |

Preserve the five current #74-only paths: the evidence ledger, audio generator and its tests, world editor and its bridge tests. Preserve any later documentation, including this section, on their own pins. #81 was already synchronized with the shared ancestor ([28 December source-integration record](https://github.com/Adzffs/GameEngine/pull/81#issuecomment-8136298330)); do not replay the old ten-path recipe. Its newer runner owns CTest aggregate/inventory checks ([aggregate](https://github.com/Adzffs/GameEngine/pull/81#issuecomment-8138694320), [inventory](https://github.com/Adzffs/GameEngine/pull/81#issuecomment-8141057705)) and its dialogue change owns the Mara/Sera handoff ([story record](https://github.com/Adzffs/GameEngine/pull/81#issuecomment-8143699237)). No duplicate implementation on #74.

The [frozen-to-inspected #74 compare](https://github.com/Adzffs/GameEngine/compare/9177987f3c1e1be57c919de4561ef8d38aa1c5c8...a9190ef1b3873ac5538fc45f1828a4a191b2bf4d) reports five commits ahead, zero behind and nine modified paths: three documentation files, plus the paired-receipt checker, audio generator and Studio bridge with their respective tests. No production C++, maps, assets or save schema changes in that interval. These later tool changes are not covered by a pass at the frozen pin. In particular, a newer verifier may be run as a separately identified supplemental check against the original raw artifacts, never as a substitute for the original receipt or as evidence that its own candidate passed native acceptance.

### Execution queue and stop rules

1. Execute the two serial native builds at the frozen commit/tree using the commands in Current status, including explicit story registrations and paired artifact verification. Retain both evidence directories, including failures. Do not move the pin because a branch advances.
2. Independently exercise the inspected #81 content/quest/dialogue/world suites, the full runner regression module and full client/headless acceptance on its own exact pin. The extra runner and dialogue changes are included in this lane; the later #74 audio/editor changes are not.
3. If both baselines and focused suites pass, re-fetch live heads and recompute the tree comparison. Only then assemble a review-only successor preserving the exact selected deltas and both histories. Repeat full paired native acceptance on the resulting commit/tree, including the paired-checker, audio and Studio bridge regression modules. If any path overlaps, reconcile it explicitly; do not wholesale replace either tree. No source assembly or master merge in this documentation run.
4. Clean Windows extraction, launchers, slot ownership/relaunch/recovery and unchanged developer saves remain mandatory. Then perform matched earned Warden arms on the recorded #80 experiment, with raw logs retained; #80 now has 13 changed paths, steel reward and contradictory evidence guards, not native economy acceptance. #82 remains a separate route/capture candidate (nine paths); no canonical terrain change. #51 remains Burger's unapproved lore proposal. #79 has an older handoff delta: preserve its historical reproduction instructions when reconciling docs, not a wholesale copy.

Coordination: verified default master `756d207d2715360289841c0b59c1b92e35f62670`, default and candidate roadmap/backlog, recent default and #74 commits, 29 open PR titles and all 29 changed-path inventories, both open issues, and relevant #74/#81 discussion updates. Only #79 among the parallel PRs changes this handoff document; append a new evidence section without replacing its separate branch. Native Git checkout again failed DNS resolution; GitHub connector reads and source identity comparisons succeeded. No native build, full tests, Windows, human, renderer or release acceptance in this run. ENG-002/QA-002 remain in progress; GAME-006/REL-002 remain planned, no gates promoted. No CI, spending, canon, production code, deployment or master changes.


## 29 December 2026 — acceptance queue and branch disposition (20:00 UTC)

Part of #52 / ENG-002 / QA-002 / DOC-003 / GAME-005/006/007 / REL-002. Read master `756d207d2715360289841c0b59c1b92e35f62670`, master and #85 roadmap/backlog, all 31 open PR summaries, issues #52/#53, recent default history and #51's proposed worldbuilding. Inspected 14 relevant PR heads and their ancestry to the latest serial runtime/tooling candidate. Do not interpret draft PR mergeability, ancestry, or an exact blob match as native acceptance.

### Exact source queue (not a merge order or a new release pin)

| Lane | Inspected commit | Git tree |
|---|---|---|
| Frozen acceptance — execute first | `9177987f3c1e1be57c919de4561ef8d38aa1c5c8` | `73551994909e442d1f81ab9ae9bec0bab2d4f509` |
| Core #74 | `0fdd9ed1bf73c2479ea2621643157d98cd336eb1` | `06e8294a02489e3dc299d79b855d2985ef2f27e0` |
| Content #81 | `399f541e05043e596d51023514b9e30330a9fb9e` | `a0fa190eae2154204991f957a3ce2b00bbde8cee` |
| Audio #84 | `dd4534100e46f152da7caace1f1b9cac510e1b24` | `f7599b15910b326ca48e35810dd21774efd0082e` |
| Studio #85 (before this documentation change) | `c51ac02cb9d4501875b951e7eb168333aec25f5f` | `d24ea93677fbc7f4dabe492b181a8d2d248b9589` |
| Earned funding #80 (experiment, separate) | `aaa7780adba3edaf77aad0f1500efbbaf76ac9db` | `f94888240141f589966b122dd42b5616abca77ae` |

GitHub's compare endpoint confirms #85 input contains #74 (14 ahead, 0 behind), #81 (2 ahead, 0 behind) and #84 (1 ahead, 0 behind); #50, #61, #70, #72 and #73 heads are also ancestors. Do not reapply their whole diffs. The current #85 input has 1,255 non-tree entries. The earlier 142/142 SDL and 181/181 Python receipt remains restricted to `64780c14a442e08aa33d1a8cc96eec7b65eb8da9`. No new full native receipt was produced here.

### Remaining independent lanes — exact path/mode/type/object comparison

For each lane, compare its head to its common ancestor with #85 input, then classify each changed path as exact on #85, unchanged from the common ancestor on #85 (lane-only delta), or changed on both with unequal objects. Recursive tree inventories were not truncated. This measures source differences, not automatic merge safety.

| PR | Head | Exact | Lane-only | Unequal both | Disposition |
|---|---|---:|---:|---:|---|
| [#78](https://github.com/Adzffs/GameEngine/pull/78) | `40ec5dc50d8f1eee542f039936b097739c3bac6d` | 2 | 0 | 1 | Packaging code and transaction tests already exact; release doc contains every nonblank original line (and later evidence). Do not overwrite it. |
| [#79](https://github.com/Adzffs/GameEngine/pull/79) | `081dc99d7256959e0b4844e12aee56508c98c8cf` | 0 | 9 | 1 | Historical Warden diagnostic; shared handoff needs semantic reconciliation, not replacement. |
| [#80](https://github.com/Adzffs/GameEngine/pull/80) | `aaa7780adba3edaf77aad0f1500efbbaf76ac9db` | 0 | 17 | 1 | Includes #79 work; keep matched funding experiments separate until executed. |
| [#77](https://github.com/Adzffs/GameEngine/pull/77) | `88d7f4b87aa173f5d048808f63b6860498813d81` | 0 | 2 | 0 | Independent Nessa capacity control; no balance change. |
| [#82](https://github.com/Adzffs/GameEngine/pull/82) | `9dfe6da04bdae71fdfabf64d2750fab72102a114` | 0 | 9 | 0 | Separate geography/capture proposal and draft terrain; native visual/navigation evidence still needed. |

#78–80 and #77 share ancestor `64780c14a442e08aa33d1a8cc96eec7b65eb8da9`; #82 shares `a5f297d0751d503e7dda5f58c3bab3384737661a`. The #78 unequal path is [RELEASE_PROCESS.md](RELEASE_PROCESS.md). The #79/#80 unequal path is this handoff; keep the newer mandatory registrations and frozen-baseline procedure, then link the [historical Warden instructions](https://github.com/Adzffs/GameEngine/blob/aaa7780adba3edaf77aad0f1500efbbaf76ac9db/tools/continuous_story/warden-review.md) when integrating the experiment. #51 remains separate proposed lore; do not make runtime content depend on it. The path counts for #79 and #80 overlap by design and must not be summed as independent implementation.

### Next acceptance work

1. Execute the frozen baseline's exact commands in [Current status](../01-current-state/CURRENT_STATUS.md) with distinct external evidence directories and serial CTest. Retain failed runs as well as passing runs; require paired raw-artifact verification. Do not move the baseline.
2. Then verify a deliberate successor, using its own exact commit/tree and logs. The #85 source pin above includes #81 content checks, #84 catalogue bounds and #85 bounded Studio reads; check the full quest/dialogue suites, audio PCM, editor bridge, recovery/publication and package transactions. A documentation-only descendant also has its own source identity.
3. Preserve independent, clean Windows extraction/launch/save recovery evidence. Run both earned Warden arms at their documented matching experimental pin before deciding on costs, rewards or combat balance. Native gameplay, real audio-device and visual acceptance remain pending.
4. Keep the #82 landmark trial and #51 lore outside the canonical world until their separate acceptance and creative decisions. No new feature branches are needed merely to repeat already represented changes; use existing lanes and exact ancestry (see [GitHub's stacked PR guidance](https://docs.github.com/en/pull-requests/get-started/about-stacked-prs)).

Verification this run: native `git ls-remote https://github.com/Adzffs/GameEngine.git refs/heads/master` failed DNS. GitHub connector source reads, Git commit/tree metadata and recursive inventory comparisons succeeded. No native compilation, CTest, Python suite, actual gameplay or Windows recovery was executed. ENG-002, QA-002, GAME-005/007 remain in progress; GAME-006 and REL-002 acceptance pending. No roadmap task promoted, no CI/master changes, branch deletion, merge, spending, deployment or canon approval. The existing #85 review branch carries this coordination-only addition to avoid another competing PR.


## 30 December 2026 — prevent lost downstream fixes (20:00 UTC)

Scope: #52 / ENG-002 / QA-002 / DOC-003 / REL-002 / GAME-005/006. The latest serial review leaf is [#88](https://github.com/Adzffs/GameEngine/pull/88), but it is **not** a complete consolidation of today's changes. Preserve the frozen acceptance baseline above. The following exact comparisons supersede the 29 December stack disposition; they are source evidence, not runtime results.

| Parent PR / child PR | Inspected parent commit | Inspected child commit | Child ahead / behind parent |
|---|---|---|---:|
| #74 / #81 | `0fdd9ed1bf73c2479ea2621643157d98cd336eb1` | `399f541e05043e596d51023514b9e30330a9fb9e` | 12 / 0 |
| #81 / #84 | `399f541e05043e596d51023514b9e30330a9fb9e` | `10e45e670e683253754eee1c6a7fd02541a967df` | 2 / 0 |
| #84 / #85 | `10e45e670e683253754eee1c6a7fd02541a967df` | `a17b97ddf3818762b6cb7014bf7438bf16bec264` | 3 / 1 |
| #85 / #86 | `a17b97ddf3818762b6cb7014bf7438bf16bec264` | `1a50e6db6666c15dc40d1cb27ed8325ed9c98284` | 1 / 1 |
| #86 / #87 | `1a50e6db6666c15dc40d1cb27ed8325ed9c98284` | `d3057c9c7beb2b43a8bb520b8b68f472bbc43b74` | 2 / 0 |
| #87 / #88 | `d3057c9c7beb2b43a8bb520b8b68f472bbc43b74` | `8b231504da0d15ac4eb89830136f2b978f539a8c` | 3 / 0 |
| #74 / #89 (independent) | `0fdd9ed1bf73c2479ea2621643157d98cd336eb1` | `b72069062fccc7df9af6e1c543f50ed611bb639d` | 1 / 0 |

The seven forward comparisons and two reverse comparisons show two diverged edges. Their common ancestors are `dd4534100e46f152da7caace1f1b9cac510e1b24` (#84/#85) and `228588e397e9c6061de60dbae4d9d58b2b6a65fc` (#85/#86). At each edge the parent-only and child-only changed path sets are disjoint. #88 is 21 commits ahead of #74, zero behind, with 29 changed paths. None of #89's three changed paths appears in that comparison. These comparisons do not establish semantic compatibility, an integrated test pass or automatic merge safety.

### Missing exact source deltas on the serial leaf

Read the blob IDs at the respective source commits and at the inspected #88 head. All nine paths below differ or are absent. The first six are the missing parent updates; the last three are the independent reward validation proposal, not a lost ancestor. Use the full source SHA in the table above rather than a moving branch name.

| Source PR | Path | Desired blob | Inspected #88 blob |
|---|---|---|---|
| #84 | `docs/embervale/06-development/AUDIO_PILOT_BOUNDED_CHECK_2026-12-30.md` | `c4f0797644a2aff61ff1a8d16c84075d5a4cde48` | absent |
| #84 | `tests/test_audio_pilot.py` | `373653967d62bb7018612137b2a6acb3be2b0757` | `d7a55973e0b8a86d7ecb099c71f0557702cdf795` |
| #84 | `tools/audio/build_audio_pilot.py` | `3f6fd8bc0611d7abf5283c11b5244567b2e386ae` | `af7d8133db199f0c08eaaf7b07eb7e2c128a994e` |
| #85 | `docs/embervale/04-studio/VISUAL_WORLD_EDITOR.md` | `9ef7fa7bf02f7a9e7a04c204fe4eef004feebd27` | `e0115fd45ae74ea92471d68329fe551333c5721b` |
| #85 | `tests/test_world_editor_bridge.py` | `ba9f1fb5855fccfc8d55b5cfef473f08330e2fa5` | `60e6456d5d9b1fe1f0fa6a4362c34c9527f75c07` |
| #85 | `tools/embervale_world_editor.py` | `f14cc05a8c2eb83906027e020d84d507febb51c5` | `ffc5a9f6362e17098fe9d929e74f7adc381ccc17` |
| #89 | `docs/embervale/06-development/REWARD_DRAW_RANGE_VALIDATION_2026-12-30.md` | `e8770f4d9e9bc6ce60727d41d5f557bcfb37eba0` | absent |
| #89 | `src/Reward/RewardTableRoller.cpp` | `970e27a7e130aa72c1cb3c3fe8471484e7b8dd5c` | `2b6e23e30c63d849ffde22ae958d40f09e84948a` |
| #89 | `tests/RewardTableTests.cpp` | `5515cc6666e20ebb02637bbe8d313d50e6a6aad8` | `3e8bd9fc89102748f916736dfb3547052498910e` |

### Execution and integration stop rules

1. Run the original frozen commit/tree first, with independent serial client/headless receipts and raw artifacts as described above. Do not substitute #88 merely because it is newer.
2. Review the current #84 and #85 focused changes and execute their actual audio-pilot and world-editor bridge modules (normal and optimized Python). Retain original failures, not just reruns. Check #89's native RewardTableTests and review its production caller behavior before deciding inclusion. No price or drop-rate tuning.
3. After required native evidence exists, re-fetch heads and recompute exact deltas. Reconcile #84's late update through #85, then #85 through #86 and the remaining stack, or assemble one review-only successor that preserves the selected histories and verifies all nine selected paths by object identity. Do not replay the full #74 or #81 diffs, replace the whole tree, drop unrelated paths, or force-push. If there are new shared edits, reconcile them explicitly before acceptance.
4. Capture the resulting commit and tree independently; run full paired native acceptance there, including the map/viewport, quest/dialogue, reward, audio, Studio, paired-receipt and package tests. Keep Windows extraction, isolated slot save/reload/recovery and unchanged developer-save checks distinct. A mergeable PR or isolated probe is not a substitute for those results.
5. [#80](https://github.com/Adzffs/GameEngine/pull/80) at `5ed9a2afbb2bd08e3f65e5a6366d7da131a43c3e` remains a separate historical Warden funding experiment with matched steel inventory evidence; #82 at `97c76e089dd4efb411d62b1021786cdedc0a5f4f` is a geography diagnostic/candidate. Neither is automatically incorporated by the above queue. Burger's [#51](https://github.com/Adzffs/GameEngine/pull/51) at `a0972bfa236cb1cf664f4149e08208695cc910c1` remains proposed lore, not approved canon.

Coordination and evidence: inspected default master `756d207d2715360289841c0b59c1b92e35f62670`, recent default commits, both default and #74 roadmap/backlog, 35 open PR summaries, two open issues and relevant PR head metadata. Checked seven forward and two reverse parent/child comparisons, the cumulative #74-to-#88 comparison and nine target/leaf path identities. This is a selective path audit, not a complete new recursive tree audit or a line-by-line review of all 35 PRs. Native `git ls-remote https://github.com/Adzffs/GameEngine.git refs/heads/master` again failed with "Could not resolve host: github.com". No native build, full tests, Windows or player acceptance executed. ENG-002 / QA-002 / GAME-005 remain in progress; GAME-006 / REL-002 remain planned. This documentation-only update stays on the existing #88 review leaf to avoid further divergence on an upstream branch. No source assembly, merge, CI, master, spending, deployment, public announcement or canon changes.


## 30 December 2026 — exercise the consolidation mechanism (22:00 UTC)

Scope: ENG-002 / QA-002 / DOC-003 / GAME-006 / REL-002 and #52. The two diverged edges recorded above still need reconciliation; the frozen acceptance pin is unchanged. Before any actual source assembly, verify that the existing [local integration preparer](../../../tools/prepare_integration.py) can retain late parent changes and independent changes without disturbing the active checkout. Git's [merge-tree documentation](https://git-scm.com/docs/git-merge-tree/2.43.0) describes its index/worktree-independent merge calculation; a resulting tree alone is not native game evidence.

Added [three executable stack regressions](../../../tests/test_prepare_integration_stack.py) using disposable real Git repositories:

- Two late parent updates plus an independent reward change are combined with the serial leaf. The expected complete tree is independently authored; exact tree identity, all seven file contents, all four input ancestries, clean detached candidate, dirty and untracked source files, active HEAD and source refs are checked.
- A stale expected tree is rejected before creating or registering a worktree, with source HEAD and refs preserved.
- A conflict between a late parent and the leaf is rejected before creating or registering a worktree, with source HEAD and refs preserved.

Verification: reconstructed the unchanged production preparer from the inspected #88 source; local Git blob SHA `836ae9558aefff19878ff53c2fe3467581bfab0f` matched GitHub. The three new methods passed under Python 3.13.5 with Git 2.47.3 in both normal and optimized execution (6/6 method executions, no skips). Test blob `6b06025285ebad720fccc8af4fb880ff72938dce` is the tested file. Reproduce from the repository root:

```sh
python -B -m unittest discover -s tests -p test_prepare_integration_stack.py -v
python -OB -m unittest discover -s tests -p test_prepare_integration_stack.py -v
```

These are synthetic Git histories with the production preparation code, not a merge of Embervale's actual commits. They do not prove that the live branches merge cleanly or that a candidate builds. Do not assemble the live successor until the preceding native acceptance stop rules are met. Then re-fetch heads, independently establish the expected complete tree and check all selected object identities (including the nine paths above), preserve each selected history and run paired native acceptance at the resulting exact commit/tree.

Coordination: reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, recent default history, default and #88 roadmap/backlog, 35 open PR summaries, both open issues, #51 lore status, and integration-related changed-path inventories for #61/#74/#81/#84–#89 (excluding closed/non-stack #83). The existing #88 leaf carries only the new regression module and this record, rather than another upstream divergence. Native repository fetch still fails DNS; no full game build, full test discovery, Windows packaging/recovery, live consolidation or gameplay evidence produced. ENG-002/QA-002 remain in progress; GAME-006/REL-002 acceptance pending. No CI/master changes, paid credits, deployment, canon approval or public announcement.


## 31 December 2026 — preserve other registered review checkouts (00:00 UTC)

Scope: ENG-002 / QA-002 / DOC-003 / GAME-006 / REL-002 and #52. The existing integration preparer rejected a destination nested in its immediate source checkout, but accepted destinations inside another registered linked worktree (or the main worktree when invoked from a linked checkout). Reproduced this with real disposable Git repositories: four of five new tests failed before the fix; the external-destination control passed.

[The preparer](../../../tools/prepare_integration.py) now enumerates registered worktrees before creating merge objects or checking out a candidate, resolves their roots, and rejects destinations inside any of them. Git's [worktree porcelain documentation](https://git-scm.com/docs/git-worktree#_porcelain_format) recommends NUL-delimited output for path names containing newlines. Parse bytes rather than text-mode lines to preserve carriage returns and non-ASCII filesystem bytes. Existing source-checkout, replacement-ref, graft, pin and expected-tree checks remain intact.

[Five new regression methods](../../../tests/test_prepare_integration_worktrees.py) check main-to-linked, linked-to-main, symlink aliases, POSIX control characters in worktree paths and valid external destinations. Rejected cases preserve registered worktrees, refs and existing local files. On Git 2.47.3 and Python 3.13.5, all five passed in each of normal and optimized runs (10/10 method executions, no skips). Original source blob matched GitHub (836ae9558aefff19878ff53c2fe3467581bfab0f); tested new source blob 7ffe7279be99fc93a052572a381e0ba4062417f7 and test blob 7b16eaaf3c3e4fd8b0985336dea6bd601f8ca0ea. Reproduce with:

    python -B -m unittest discover -s tests -p test_prepare_integration_worktrees.py -v
    python -OB -m unittest discover -s tests -p test_prepare_integration_worktrees.py -v

This protects registered worktrees of the same repository at preflight time; it is not a general sandbox against concurrent filesystem changes, unrelated repositories or user-configured checkout hooks. Windows and the existing complete test discovery remain unverified. No production game behavior changes.

Coordination: master 756d207d2715360289841c0b59c1b92e35f62670 and recent default commits reviewed; default and review-leaf roadmap/backlog read; 35 open PR summaries, two open issues and #51 proposed lore status inspected. Relevant #74/#81/#84/#85/#86/#87/#89 file inventories checked for overlapping preparer edits; only #74 owns the existing preparer source, inherited by #88. Extend the existing #88 review leaf rather than opening another branch. Native Git remote lookup failed DNS; no full checkout, frozen baseline execution, live source assembly, Windows packaging, gameplay or acceptance claim. ENG-002 and QA-002 remain in progress; GAME-006 and REL-002 remain planned. Frozen pin unchanged, with native acceptance and reconciliation still next. No master merge, CI changes, spending, deployment, announcement or canon changes.


## 31 December 2026 — preserve exact Git repository path identity (04:00 UTC)

Scope: ENG-002 / QA-002 / DOC-003 / GAME-006 / REL-002 and #52. Completed the path-selection correction investigated in the preceding research run. The preparer previously used text-mode stdout and strip() for Git path output. A source checkout ending in a space could silently select its neighboring repository even when the two repositories held identical pinned commits. Carriage-return/newline and non-UTF-8 POSIX source names also failed.

[The preparer](../../../tools/prepare_integration.py) now reads single-path rev-parse output as bytes, removes only the terminating LF, decodes using os.fsdecode, requires an absolute path and verifies the Git directory identity before and after resolving the worktree root. Graft path lookup uses the same path reader. Existing worktree and pin checks are unchanged. See [Git rev-parse path options](https://git-scm.com/docs/git-rev-parse).

[Four new regression methods](../../../tests/test_prepare_integration_paths.py) exercise identical-history neighbors, carriage returns/trailing newlines, non-UTF-8 path bytes and an ordinary source. They check the actual candidate administrative pointer, not just its tree hash. Before the change, one failed and two errored; the ordinary control passed. With Python 3.13.5 and Git 2.47.3, all four passed under both normal and optimized execution (8/8, no skips). Original tool blob 7ffe7279be99fc93a052572a381e0ba4062417f7 matched the fetched source; tested and published source blob 65e7ac92b78dd6f07e03bdbff798f8a01ae3d2c9, test blob a882b113b28fa60caa472246c33870f8579106ee. Reproduce:

    python -B -m unittest discover -s tests -p test_prepare_integration_paths.py -v
    python -OB -m unittest discover -s tests -p test_prepare_integration_paths.py -v

Coordination: master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commit IDs, both default and #88 roadmap/backlog, 35 open PR summaries, two open issues and #51 proposed lore reviewed. Changed-path inventories for #74/#81/#84–#89 (excluding #83) and #51 showed no parallel preparer changes outside the existing #74/#88 stack. Updated existing #88 rather than advancing an upstream branch. Native git ls-remote again failed DNS. These local tests use the exact preparer with disposable repositories; they are not complete regression discovery, Windows evidence, frozen baseline execution or live source consolidation. ENG-002 / QA-002 / DOC-003 remain in progress; GAME-006 / REL-002 remain planned. Next: execute frozen native baseline, reconcile identified late branch changes and verify the unified candidate and clean Windows install/save recovery. No master, CI, canon, credits, spending, deployment or announcement changes.


## 31 December 2026 — combined integration-preparer regression gate (06:00 UTC)

Scope: ENG-002 / QA-002 / DOC-003 / GAME-006 / REL-002 and #52. Ran all five existing integration-preparer regression modules together against the exact #88 head `98f9fb220a200de639efb776fa10236ad84bdff2`, rather than testing only the most recent individual change. This checks compatibility across the environment, pin, replacement-ref, graft, stack, registered-worktree and raw-path fixes. No production source changes were required.

Local Git 2.47.3 / Python 3.13.5 (Linux). Reconstructed six UTF-8 source files via the GitHub connector; local `git hash-object` matched every published blob before the final runs:

| Path | Verified blob | Methods |
|---|---|---:|
| `tools/prepare_integration.py` | `65e7ac92b78dd6f07e03bdbff798f8a01ae3d2c9` | — |
| `tests/test_prepare_integration.py` | `3c7bf8845f63b9ed055e40ed8e9077662a15332e` | 10 |
| `tests/test_prepare_integration_environment.py` | `4e29a5599ecc583502c24170f1a5f805a9430c97` | 3 |
| `tests/test_prepare_integration_paths.py` | `a882b113b28fa60caa472246c33870f8579106ee` | 4 |
| `tests/test_prepare_integration_stack.py` | `6b06025285ebad720fccc8af4fb880ff72938dce` | 3 |
| `tests/test_prepare_integration_worktrees.py` | `7b16eaaf3c3e4fd8b0985336dea6bd601f8ca0ea` | 5 |

Reproduce from a checkout of the inspected head:

    python -B -m unittest discover -s tests -p 'test_prepare_integration*.py' -v
    python -OB -m unittest discover -s tests -p 'test_prepare_integration*.py' -v

Results: 25/25 normal (3.696 s), 25/25 optimized (4.408 s), both exit 0, no failures, errors or skips. The first reconstruction of the worktree test contained an extra unused assignment and its hash differed; corrected it to match the original and reran both suites in full. Only the exact-match final runs count. This is a complete discovery of the integration-preparer subset at this head, not the complete Embervale regression suite.

Coordination: master `756d207d2715360289841c0b59c1b92e35f62670`, recent default history, default and #88 roadmap/backlog entries, 35 open PR summaries, both open issues and #51 proposed lore reviewed; changed path inventories checked for #51/#74/#81/#84/#85/#86/#87/#88/#89. The selected review leaf already contains the preparer changes, so record cumulative QA here without another branch or redundant code change. Native remote lookup again failed DNS (Could not resolve host: github.com). The original frozen baseline, actual branch consolidation, full game build/tests, Windows clean install and save/recovery and gameplay remain unverified. ENG-002 / QA-002 remain in progress and GAME-006 / REL-002 remain planned. Do not substitute these synthetic histories for frozen baseline evidence. Next: obtain native repository access, execute original pinned baseline, reconcile late changes in the documented order and verify the unified candidate. No master, CI, gameplay, canon, paid credits, spending, deployment or announcement changes.


## 31 December 2026 — late-parent reconciliation queue (20:00 UTC)

Scope: ENG-002 / QA-002 / DOC-003 / GAME-006 / REL-002, issues #52/#53. Default master `756d207d2715360289841c0b59c1b92e35f62670`; keep the already frozen native baseline `9177987f3c1e1be57c919de4561ef8d38aa1c5c8` / tree `73551994909e442d1f81ab9ae9bec0bab2d4f509` unchanged. This is a source-integration queue, not a new build or release pin.

### Inspected review stack

| PR | Exact inspected head | Comparison against preceding listed parent |
|---|---|---|
| #74 | `0fdd9ed1bf73c2479ea2621643157d98cd336eb1` | Consolidated core |
| #81 | `399f541e05043e596d51023514b9e30330a9fb9e` | #74: 12 ahead, 0 behind |
| #84 | `fa624a1af356484eaca18c11321da8f5af7d2963` | #81: 3 ahead, 0 behind |
| #85 | `4ba9345477be66116cdf44f6b36783d274b54f36` | #84: 6 ahead, 2 behind |
| #86 | `1a50e6db6666c15dc40d1cb27ed8325ed9c98284` | #85: 1 ahead, 4 behind |
| #87 | `d3057c9c7beb2b43a8bb520b8b68f472bbc43b74` | #86: 2 ahead, 0 behind |
| #88 | `6d8f0eee77c746b24407b8d08568d71a0c5ee895` | #87: 11 ahead, 0 behind |
| #89 | `b72069062fccc7df9af6e1c543f50ed611bb639d` | Independent child of #74: 1 ahead, 0 behind |

The live #88 leaf does not automatically contain the latest #84 and #85 work merely because they appear earlier in the PR stack. Compare both directions against the exact leaf (not a moving branch name). The following are GitHub merge-base-relative changed paths; no same-path intersection was returned by the reverse comparison in any of the three pairs. This is not a full tree or semantic merge verification.

| Late delta | Compare | Ahead / behind relative to #88 | Forward / reverse changed paths | Same-path intersection |
|---|---|---:|---:|---:|
| #84 audio | [exact compare](https://github.com/Adzffs/GameEngine/compare/6d8f0eee77c746b24407b8d08568d71a0c5ee895...fa624a1af356484eaca18c11321da8f5af7d2963) | 2 / 16 | 7 / 24 | 0 |
| #85 Studio | [exact compare](https://github.com/Adzffs/GameEngine/compare/6d8f0eee77c746b24407b8d08568d71a0c5ee895...4ba9345477be66116cdf44f6b36783d274b54f36) | 4 / 14 | 3 / 21 | 0 |
| #89 reward | [exact compare](https://github.com/Adzffs/GameEngine/compare/6d8f0eee77c746b24407b8d08568d71a0c5ee895...b72069062fccc7df9af6e1c543f50ed611bb639d) | 1 / 29 | 3 / 34 | 0 |

The 13 distinct forward paths to reconcile (not an instruction to overwrite entire directories):

- #84: `assets/embervale/audio-pilot/README.md`, `docs/embervale/06-development/AUDIO_PILOT_BOUNDED_CHECK_2026-12-30.md`, `src/Audio/AudioPilotWav.h`, `src/Audio/SdlAudioPlayer.cpp`, `tests/AudioPcmPeakTests.cpp`, `tests/test_audio_pilot.py`, `tools/audio/build_audio_pilot.py`.
- #85: `docs/embervale/04-studio/VISUAL_WORLD_EDITOR.md`, `tests/test_world_editor_bridge.py`, `tools/embervale_world_editor.py`.
- #89: `docs/embervale/06-development/REWARD_DRAW_RANGE_VALIDATION_2026-12-30.md`, `src/Reward/RewardTableRoller.cpp`, `tests/RewardTableTests.cpp`.

The inspected comparison merge bases were respectively `dd4534100e46f152da7caace1f1b9cac510e1b24`, `228588e397e9c6061de60dbae4d9d58b2b6a65fc` and `0fdd9ed1bf73c2479ea2621643157d98cd336eb1`. The forward lists are disjoint from one another. Compare results did not report too-large responses; the connector does not supply a complete tree inventory in this lookup. Preserve the full #88 tree and the later #84/#85/#89 deltas with their source histories. Do not replay all ancestor PRs.

### Next execution

1. Run the existing frozen pin's full serial native client and SDL-free acceptance first, preserving receipts and failure logs. Do not substitute an isolated check or newer leaf for this pin.
2. Re-read all live heads and compare both directions again. Inspect full tree identities, modes and hashes for the selected deltas and independently exercise the audio, Studio and reward regression suites. The #88 documentation-only successor also has a different commit identity.
3. In a disposable real checkout, use the existing integration preparer with #74 as common base and the reviewed #88, #84, #85 and #89 heads as children in that order. Each is descended from #74 at the inspected pins. Independently review and supply the expected resulting tree; if conflicts or an unexpected tree appear, stop and preserve the evidence. Do not create a worktree in an existing registered checkout or advance master. This is a proposed command order, not a successfully produced merge.
4. On the resulting verified candidate, run the full paired acceptance, including `AudioPcmPeakTests`, `AudioPlaybackTests`, `RewardTableTests`, the Studio bridge/recovery and integration-preparer Python modules and the registered content/quest suites. Then verify clean Windows extraction, launchers, save ownership/relaunch/recovery and developer save preservation. Complete both earned Warden routes before economy signoff.
5. Keep #54 UI, #82 geography and #79/#80 funding experiments distinct until their focused review; the older #79 handoff delta requires preservation. #51 remains Burger's separate, unapproved lore proposal. No automatic canon adoption or runtime dependency.

Coordination: refreshed default and #74/#88 roadmap/backlog, eight recent default commit IDs, 35 open PR summaries and both open issue bodies; inspected #51 and ten relevant PR/stack comparisons. Native git ls-remote again failed DNS (Could not resolve host: github.com); no native game build, actual merge tree, Windows, player acceptance or full docs checker executed. ENG-002, QA-002 and DOC-003 remain in progress; GAME-006 and REL-002 planned. No master, CI, canon, spending, deployment, public announcement or release gate changes. This documentation-only update stays on the existing #88 leaf to avoid another competing PR.

## 1 January 2027 — refuse ambiguous main worktree locations (00:00 UTC)

ENG-002 / QA-002 / DOC-003 / GAME-006 / REL-002 (#52/#53). In a disposable Git 2.47.3 repository created with `git init --separate-git-dir`, porcelain worktree listing reported the metadata directory in place of the main checkout. Running the existing preparer from a linked checkout accepted a destination inside the actual main checkout, producing an untracked nested checkout. Two new fail-closed scenarios failed before the fix; the two direct-main controls passed.

The [preparer](../../../tools/prepare_integration.py) now independently checks the reported main checkout's root and Git directory when invoked from a linked checkout, unless the main entry is bare. If its identity cannot be established, use the explicitly known main checkout or a clean review clone; do not guess its location. Destinations inside the shared Git metadata are explicitly forbidden. Git documents main-first ordering and the bare flag in [worktree porcelain output](https://git-scm.com/docs/git-worktree). The new [regression module](../../../tests/test_prepare_integration_separate_git_dir.py) records the ambiguity and preserves ordinary external checkout behavior when using the main checkout.

Verification: Git 2.47.3, Python 3.13.5, real disposable repositories. Original preparer SHA matched GitHub (`65e7ac92b78dd6f07e03bdbff798f8a01ae3d2c9`). New source `3afd7d5f92f6bc8faa7a80a401140f311c4d4783`, new test `96cb0bbf20232dd1ac1a611e9c3a1c33c9386fe9`, existing worktree tests `7b16eaaf3c3e4fd8b0985336dea6bd601f8ca0ea`. Four new and five existing worktree tests passed in both normal and optimized Python (18/18 executions, no skips). The separate-directory scenarios reflect the observed Git 2.47.3 listing behavior; other Git versions and Windows remain unverified. Reproduce with:

    python -B -m unittest discover -s tests -p 'test_prepare_integration*git_dir.py' -v
    python -OB -m unittest discover -s tests -p 'test_prepare_integration*git_dir.py' -v
    python -B -m unittest discover -s tests -p test_prepare_integration_worktrees.py -v
    python -OB -m unittest discover -s tests -p test_prepare_integration_worktrees.py -v

Coordination: default master `756d207d2715360289841c0b59c1b92e35f62670`, eight recent default commit IDs, default and #88 roadmap/backlog, 35 open PR summaries, issues #52/#53, Burger #51 and eight relevant PR path inventories inspected. Extend existing #88 to avoid a parallel branch. This changes the review leaf; yesterday's predicted consolidated tree `67e22ee4f85a38caea84f8c76de04ee2cd689581` applies only to the previously inspected four exact inputs, not this newer leaf. Recompute before actual consolidation. The frozen native acceptance pin is unchanged. Native Git remote DNS remains blocked; no full checkout, full acceptance, live merge, Windows or gameplay evidence. No master, CI, paid credits, deployment, announcement or canon changes. ENG-002/QA-002/DOC-003 in progress; GAME-006/REL-002 planned.

## 1 January 2027 — isolate review checkout from local hooks (02:00 UTC)

ENG-002 / QA-002 / DOC-003 (#52/#53). Research: [Git hooks](https://git-scm.com/docs/githooks#_post_checkout) documents that worktree add invokes post-checkout after populating the checkout; [Git configuration](https://git-scm.com/docs/git-config#Documentation/git-config.txt-corehooksPath) supports a command-local hooks path. In disposable real repositories the prior preparer ran both default and custom post-checkout hooks, introducing an untracked marker; a failing hook returned 17 after creating the checkout and prevented the receipt. This is a reproduced tooling issue, not evidence of harmful hooks in Adam's repository.

The [preparer](../../../tools/prepare_integration.py) now supplies an absolute empty temporary hooks directory to the worktree-add command only. The source repository's hooks, refs and configuration remain unchanged. This is not a general sandbox: configured merge drivers, checkout filters and other Git configuration can still execute or affect output. Use a trusted clean review clone and independently verify the pinned tree and acceptance receipt. No change to ordinary developer Git commands or CI.

Verification: Git 2.47.3, Python 3.13.5. Original preparer blob 3afd7d5f92f6bc8faa7a80a401140f311c4d4783 matched GitHub. Three new [hook regressions](../../../tests/test_prepare_integration_hooks.py) reproduced two failures and one error before the fix; ordinary worktree-add positive controls executed the hooks. After the fix all three plus five existing worktree regressions passed normally and with Python optimization (16/16 executions; no skips). Tests verify clean destination, correct candidate tree and contents, unchanged local configuration/refs/status and preserved hook files. Tested source blob 104dc14c16e2dd8d94ca7d69b3054fdcbe2aa4c1; new test blob 07b365af37f0a89bbb1f34fe5675171b24210833; existing worktree tests 7b16eaaf3c3e4fd8b0985336dea6bd601f8ca0ea. Reproduce:

    python -B -m unittest discover -s tests -p test_prepare_integration_hooks.py -v
    python -OB -m unittest discover -s tests -p test_prepare_integration_hooks.py -v
    python -B -m unittest discover -s tests -p test_prepare_integration_worktrees.py -v
    python -OB -m unittest discover -s tests -p test_prepare_integration_worktrees.py -v

Coordination: master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commits, both roadmap/backlog versions, 35 open PR summaries, two open issues, ten targeted changed-file inventories and Burger #51 reviewed. Existing #88 is the owner of the preparer fix, not another competing branch. Native remote DNS still fails; no full checkout, full test discovery, game build, Windows or live acceptance performed. The frozen baseline is unchanged; recompute the proposed consolidated tree after this leaf change. ENG-002/QA-002/DOC-003 remain in progress; GAME-006/REL-002 remain planned. Next: run frozen baseline on a native clone, reconcile the previously identified 13 late files and verify the unified tree and game. No master merge, canon, paid credits, CI, deployment or release change.

## 1 January 2027 — integrate late appearance hit-region fix (06:00 UTC)

ENG-002 / QA-003 / GAME-012 / ART-003 / GAME-006 (#52). Continue the #88 combined review leaf `267dd9ec4782f6c3c3067ae28d7c57cacffb4b1b` (tree `3e770240477a299e7ec3ec836c190cb0a347b236`), not master or the frozen native acceptance pin. Reviewed master at 756d207d2715360289841c0b59c1b92e35f62670, eight recent master commits, default and candidate roadmap/backlog, 35 open PRs and issues #52/#53; Burger #51 is still separate, unapproved canon. Direct Burger conversation search unavailable. #82 geography and funding experiments remain separate.

The broad #54 comparison includes six paths, all previously touched by the combined candidate; two are already byte-identical, Graphics.cpp has independent later changes, and three carry the latest appearance delta. Exact predecessor `1f6e1b57f43fb0a48cb9fe2e52d6cf86261afb56` to #54 tip `f93f5bfc8ad3af59cf833447f163554a1bb5553e` has only three changed leaf entries. All three predecessor blob SHAs, modes and types match #88; transplant only these exact reviewed blobs, preserving the newer Graphics.cpp and all other entries. No ancestor replay or merge of #54 itself. This includes the hit-region correction, two permanent SDL regression assertions and original evidence chapter.

Independent QA on the copied production Row/Arrow/Inside and branch expressions: GCC C++20 with fatal UBSan, -O0 and -O2, 593,886 cases per build (half-logical-pixel grid including outer edges and NaN/+Inf/-Inf input controls), 277,416 old mismatches per build and zero corrected mismatches. Total 1,187,772 corrected geometry case executions. The oracle uses explicit half-open bounds x=[747,786) or [1000,1039), y=[row+5,row+46). This is an isolated geometry probe, not the SDL event path, game build or visual acceptance. The regression coordinates in AppearancePanelTests.cpp were inspected against the same rectangles. Full CMake/SDL tests, viewport scaling, Windows and actual gameplay remain unverified; native git ls-remote still fails DNS. No spending, CI change, master merge, deployment or canon change.

Keep ENG-002/QA-003/GAME-012/ART-003 in progress and GAME-006/REL-002 planned. Next: run frozen native baseline, then paired native acceptance of the latest review leaf, with AppearancePanelTests and QuestGraphicsTests; preserve receipts, verify physical input and save/relaunch. Do not confuse source integration with a release gate pass.

## 1 January 2027 — headless shipped-audio parser gate (08:00 UTC)

ENG-002 / QA-002 / ART-004 / GAME-006 (#52). Extend the combined review leaf [8f2b821](https://github.com/Adzffs/GameEngine/commit/8f2b82133ac5ef7b50c6f532eb744ec1cb18fbb8), tree `1a4b3d233d6594a00c579c2e080505f118662ed5`. Keep frozen acceptance baseline `9177987f3c1e1be57c919de4561ef8d38aa1c5c8` / `73551994909e442d1f81ab9ae9bec0bab2d4f509` distinct and unchanged. The consolidated leaf already carries #84's bounded parser and #54's input fix.

The existing SDL-free AudioPcmPeakTests checks synthetic WAV buffers but never reads the authored clip directory; passing a missing directory to the old executable was silently ignored. The Python AudioAssetChecks checks generation consistency and SDL AudioPlaybackTests checks actual loading, but the headless native parser should also exercise every required source clip. Extend the existing executable with an optional explicit asset-directory argument and pass the absolute source asset directory in its existing CTest registration (see [CMake add_test](https://cmake.org/cmake/help/latest/command/add_test.html)). Enumerate variants from AudioCues, refuse missing/nonregular files before opening, and pass each file through the unchanged production ReadAudioPilotWav. No-argument isolated synthetic checks remain available; CTest always supplies the directory. No new test name, new runtime behavior, gain, asset content, or CI policy. This is not a race-proof filesystem validator or an audible acceptance check.

Evidence: native Git checkout still fails DNS. Reconstructed four exact candidate source/test files and verified all original Git blob IDs: AudioCue.h 40a3913b3fcf48dc87ec3b35f85ccccaf90de359, AudioPcmPeak.h fcfdfabf482614b8089e3c0558c923548a57186b, AudioPilotWav.h 15a409c3636f9ae2d74dcbf4dfbd02d34ff8f7ae, AudioPcmPeakTests.cpp 0811b8449bac8bba147bdf4f38707cb0995efc7c. GCC 14.2 C++20, strict warnings and fatal UBSan, -O0 and -O2. The original executable accepted a missing explicit asset path; the revised test passed 11 invocation scenarios per build (22 total): no argument, all 15 synthetic clip files, absent directory, excess arguments, missing final clip, truncation, trailing byte, excessive peak, incorrect channel format, directory and FIFO. The final-clip failures exercise the entire catalogue iteration, not merely the first file. Existing 65,536 sample, six buffer and 102 canonical WAV checks passed in the positive runs. Tested test-source blob `7163def51d86b4f22c03fefd199608e0c63abb9a`. Minimal standalone CMake/Ninja fixture with the new registration passed (1/1) and returned CTest exit 8 after removing eat-1.wav. Full project CMake and CTest are unverified. The local WAV files are synthetic, not shipped assets; a separate GitHub directory inventory comparison confirms all 15 WAV blob IDs, manifest and README equal #84's exact head `fa624a1af356484eaca18c11321da8f5af7d2963`, whose earlier asset inspection is recorded in AUDIO_PILOT_BOUNDED_CHECK_2026-12-30.md. No claim that the shipped WAVs were run through the C++ test locally.

Coordination: master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commit IDs, default and #88 roadmap/backlog, all 35 open PR summaries, two open issues and 11 targeted PR path inventories plus #51 and #88 reviewed. #84 shares the already-integrated test file; preserve its exact existing code, extend only on #88. No other targeted sibling has the modified CMake/test paths. Burger #51 remains proposed and untouched; separate dot conversation search unavailable. Reuse existing review branch to avoid increasing backlog. ENG-002/QA-002/ART-004 remain in progress; GAME-006/REL-002 planned. Next run frozen native baseline, then full paired candidate acceptance (including AudioPcmPeakTests, AudioAssetChecks and AudioPlaybackTests), Windows clean install/recovery and physical-device listening. No spending, master merge, CI change, deployment, canon or release promotion.


## 1 January 2027 — validate item identity at the bank restore boundary (12:00 UTC)

ENG-002 / QA-002 / GAME-004 / GAME-006 / REL-002 (#52). On the combined review leaf [165396a](https://github.com/Adzffs/GameEngine/commit/165396a0e7efe4f5c97dbe2a7269aca56558fba9), `Bank::TryRestore` rejected NONE, nonpositive quantities, duplicate types and excess entries, but accepted unregistered enum values. A directly supplied invalid entry could replace a valid bank, reset its revision, and leave items the normal inventory cannot accept. The existing PlayerSaveState validation and text codec already reject unknown bank items/tokens; this is defense in depth at the lower public restore boundary, not a reproduced exploit through normal player saves or evidence of actual player data loss.

Add the same catalogue identity check used by Inventory::AddItem to [Bank.h](../../../src/Bank/Bank.h), before the temporary map accepts the entry. Preserve the existing atomic replacement, success revision reset, canonical ordering, bank limits and quantities. No save schema, gameplay prices, drop tables or runtime content changes. [InventoryTransactionTests.cpp](../../../tests/InventoryTransactionTests.cpp) adds 70 expected assertions covering invalid enum values (-1, 99999, INT_MIN, INT_MAX and NONE) alone and following a valid entry, prior nonzero revision and contents, every defined item at INT_MAX, duplicate/zero/negative and empty restore controls. No new CTest registration.

Isolated native evidence: Git 2.47.3, GCC 14.2 C++20, strict warnings and fatal UBSan. Exact original Bank.h Git blob 660653a35ee8c0272d1fc7d1e90adee4991f9de3, tested replacement 97e93e65b303f83a25bb051d067d434ef0a9b812, copied item enum blob c8d31a7aa86a7eef3168d9983cd945209af9239c. The standalone probe compiled the exact Bank header with minimal Inventory and ItemDatabase doubles (not the production implementations). The doubles reproduce the inspected production catalogue identity lookup and a deposit sufficient to establish a revision; they do not exercise full inventory transactions. Original failed 16 of 70 assertions (eight unknown-type scenarios each accepted and replaced prior state); revised passed 70/70 at -O0 and -O2, 140 corrected assertion executions. Production ItemDatabase::Get was inspected: the switch returns matching registered definitions and defaults to NONE. The full permanent test executable, complete CTest, save/reload and game acceptance were not executed. Native Git ls-remote was retried this run and failed DNS; no full checkout.

Coordination: master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commits, both roadmap/backlog versions, all 35 open PR summaries and issues #52/#53 inspected. Eighteen targeted PR path inventories reviewed: #50, #54, #56, #58, #59, #60, #63, #65, #74, #77, #79, #80, #81, #82, #84, #85, #86, #87, plus #89 (19 total). #51 remains separate, unapproved Burger lore; its latest visible head a0972bfa236cb1cf664f4149e08208695cc910c1; no direct access to Burger's conversation. Use existing #88 review branch to avoid adding a competing PR. The historical frozen native baseline remains distinct and unchanged. ENG-002 and QA-002 remain in progress; GAME-004/006 and REL-002 still require complete route and installation/recovery acceptance. Next: native frozen baseline, full latest candidate CTest (including InventoryTransactionTests and persistence), both earned Warden routes and clean Windows save/relaunch/recovery. No CI settings, master, spending, paid assets, deployment or canon changes.


## 1 January 2027 — align generated WAV acceptance with runtime (14:00 UTC)

ART-004 / QA-002 / ENG-002 / GAME-006 (#52). On the consolidated #88 leaf [d629cc2](https://github.com/Adzffs/GameEngine/commit/d629cc2ce62a81c7c5513aea036c32bdf81d8b4b), Python's general-purpose wave reader accepted trailing bytes, an extra JUNK chunk, an inconsistent RIFF size, incorrect byte rate and incorrect block alignment, although ReadAudioPilotWav rejects these. A late malformed synthesized clip also passed generation preflight, replacing previously preserved files. This is an authoring/runtime contract mismatch, not observed corruption of the shipped library. Keep the existing sample, duration, peak, RMS and format checks, then require the exact canonical 44-byte header and total length in describe_clip. This is specific to the pilot, not a general WAV standard. Reference: [Python wave documentation](https://docs.python.org/3.13/library/wave.html). No synthesis, gain, runtime parser, asset bytes, CTest registration or gameplay changes.

Evidence: native Git ls-remote again failed DNS. Reconstructed exact generator and test blobs 3f6fd8bc0611d7abf5283c11b5244567b2e386ae and 373653967d62bb7018612137b2a6acb3be2b0757. Python 3.13.5: new regression reproduced six failures (five malformed containers plus a late invalid batch accepted); revised full ten-test audio suite passed normally and with -O (20 test executions). Generated all 15 effects in a disposable directory and ran optimized --check; every local WAV Git blob and manifest blob matched the pinned repository asset individually (16/16). This also enables stronger native evidence than the 08:00 synthetic-only gate: reconstructed exact production AudioPilotWav.h (15a409c3636f9ae2d74dcbf4dfbd02d34ff8f7ae) and AudioPcmPeak.h (fcfdfabf482614b8089e3c0558c923548a57186b), compiled an isolated driver with GCC 14.2 C++20 strict warnings and fatal UBSan at -O0 and -O2, and all 15 byte-identical clips passed the production parser in both builds (30 clip parses). This is not SDL playback or the full registered CTest executable. Tested replacement generator 77f1d1ecce75862c0af012033147e71487396525, tests 9c45609a9656b8163cde86cd6f459158083da411. Reproduction: python -B tests/test_audio_pilot.py; python -OB tests/test_audio_pilot.py; python -B tools/audio/build_audio_pilot.py; python -OB tools/audio/build_audio_pilot.py --check (generate only in disposable checkout).

Coordination: reviewed master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commit IDs, both roadmap/backlog versions, current status, 35 open PR summaries, two issues, and twelve targeted PR path inventories (#84, #64, #71, #74, #88, #54, #85, #86, #87, #89, #51, #82). #84 and #74 already touch the generator/tests; their exact integrated blobs were preserved as the starting point. Extend #88 only; no overlapping sibling changes. Burger's #51 remains separate and unapproved, direct conversation not available. ENG-002/QA-002/ART-004 remain in progress; GAME-006/REL-002 remain planned. Next: frozen native baseline then paired candidate full build/CTest, Windows installation/recovery and physical listening/uncoached playthrough. No CI, master, paid credits, deployment or canon changes.

## 1 January 2027 — guard Studio snapshot descriptors against file substitution (16:00 UTC)

STUDIO-021 / STUDIO-030 / QA-002 / ENG-002 (#52). Continue the consolidated #88 leaf [45c37b8](https://github.com/Adzffs/GameEngine/commit/45c37b8bbbf3b784b269a500526842cce8e1b2de). The earlier #85 byte cap remains essential, but read_bounded_snapshot used stat followed by Path.open: the helper accepted symlinks and could wait indefinitely on a FIFO. The three existing callers already reject nonregular paths before invoking the helper; a file swapped between that check and open could bypass that protection. No claim of actual player data loss or observed end-user hang.

Use the same descriptor inspection pattern as tools/art/world_art_resources.py: lstat before opening, feature-detected binary/nonblocking/no-follow flags, fstat and a second lstat, available inode identity checks, size check on the opened descriptor and the original limit-plus-one read. Always close the descriptor. Preserve existing caller validation, authoritative hashes, replay parity, save semantics and the 2 MiB bound. See [Python os documentation](https://docs.python.org/3.13/library/os.html#os.open). This is defense in depth, not a fully race-free filesystem sandbox: platform flags/identity differ, ancestor directory races and concurrent same-file writes are not eliminated.

Evidence: native Git ls-remote failed DNS again. Isolated Python 3.13.5 reproduction of the exact prior helper: direct FIFO read timed out (exit 124 after one second), direct symlink read accepted target bytes. Reconstructed replacement helper and six permanent SnapshotReadBoundaryTests in an isolated module. Normal and optimized execution passed 6/6 each (12 total), including exact 2 MiB limit, pre-open oversize rejection, directory/link and FIFO rejection, real FIFO and regular-file substitution at os.open, descriptor closure after rejection and growth beyond the read cap. Updated existing bridge mocks to target the new os.open/os.fdopen boundary. These are isolated helper tests, not the complete bridge module, C++ editor, GUI or Windows acceptance. No new registration or content change.

Coordination: default master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commit IDs, default/candidate roadmap and backlog, 35 open PR summaries, two open issues, #51 and #88 metadata and 11 relevant changed-file inventories (#74, #85, #88, #82, #51, #87, #54, #84, #89, #81, #86) reviewed. #85/#74 already own the earlier read cap; preserve the exact integrated starting files and extend only #88 to avoid another competing branch. Burger #51 remains separate unapproved lore; direct conversation not accessed. STUDIO-021/030, QA-002 and ENG-002 remain in progress; GAME-006/REL-002 remain planned. Next: frozen native baseline, then full candidate CTest and Python discovery including bridge/recovery/publication tests, Windows clean install/save recovery and actual River Crossing routes. No master, CI settings, paid credits, deployment or canon changes.

## 1 January 2027 — direct fresh starter review launch (18:00 UTC)

ENG-002 / GAME-001 / GAME-005 / GAME-006 / QA-003 / REL-002 (#52). Adam requested the latest playable build. The existing source launcher only offered a saved-slot menu or a temporary sample-gear character; a normal fitted, no-save starter journey required manually supplying engine arguments. On #88 at 7081b9713fe50c4a44165678ed1f1de264881f0b add a source-only `--fresh-playtest` shortcut passing `--world "%worldFile%" --profile fresh --custom-character --no-save`. Keep the existing build-only, equipment test, menu and custom-character alias unchanged. Update the misleading missing-source advice (master is behind the review), and document an isolated new Windows checkout, revision recording and launch procedure. No source updates are performed automatically and no packaged shortcuts, runtime content, save schemas, CI or canonical lore are modified.

Evidence: master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commits, both roadmap/backlog versions, 35 open PR summaries and issues #52/#53 reviewed. #50 owns the original launcher; targeted filename checks for #50/#54/#57/#61/#74/#78/#86/#88/#51/#82 found no newer source-launcher change. #51 Burger remains separate and unapproved, direct conversation unavailable. Native git ls-remote again failed DNS; the local container has no SDL3, Windows cross compiler, Wine or PowerShell. GCC 14.2 C++20 fatal UBSan isolated native argument-parser probe passed 23 assertions each at -O0 and -O2 (46 executions). Copied production parser function (5008 bytes, FNV-1a 0x0ec98ce1 matched remote function) and exact launch header and player mode blobs 2c3a1fa4e3055f446c47fe55547b57c017b9568e and 6f5d6f98e77e89ff3bbcbe99b5d83e4a9332d371; omitted the unused save-slot include and unrelated functions from the isolated translation unit. Covers relative/space-containing paths, normal fresh fitted no-save args, existing sample equipment and menu modes, development default. Permanent GameLaunchOptionsTests covers the new exact argv at both paths; complete test executable, cmd.exe dispatch, Windows build, actual player loadout, save I/O, SDL and gameplay remain unverified. No claim of a new executable or remote PC access.

ENG-002/GAME-001/GAME-005/QA-003 remain in progress; GAME-006 and REL-002 remain planned. Preserve the frozen native acceptance pin. Next: obtain full candidate checkout in a native environment, build and run the complete paired baseline and candidate suites, verify source launcher and clean Windows package/recovery, then play both earned Cinder Warden routes. No master merge, spending, credits, deployment, announcements or CI settings change.

## 2 January 2027 — require recent regression registrations in the native gate (02:00 UTC)

ENG-002 / QA-002 / GAME-006 / REL-002 (#52). The latest candidate [97d5515](https://github.com/Adzffs/GameEngine/commit/97d5515bb0a52feb9d34e6c617e39900c8917318) contains recent bank restore, loot, map-coordinate, source launcher and asset validation work. The runner checks the exact CTest inventory but its mandatory headless subset omitted six relevant registrations; losing any one could still yield a consistent pass over a smaller inventory. Extend the existing shared `REQUIRED_TESTS` from 30 to 36 (both headless and client modes; the paired checker already imports it). Explicitly require GameLaunchOptionsTests, StarterRegionTests, InventoryTransactionTests, RewardTableTests, AudioAssetChecks and WorldArtAssetChecks. All six are already registered in the pinned CMake source; the asset checks require the existing content-tools/Python configuration. No new CTest targets or content changes. This strengthens the minimum inventory, not authentication or proof of a production pass. Historical receipts must be assessed with their historical checker/pins, not promoted under the new requirements. Reference: [CTest inventory format and label filtering](https://cmake.org/cmake/help/latest/manual/ctest.1.html).

Evidence: Git 2.47.3, CMake/CTest 3.31.6 and Python 3.13.5. Native git ls-remote failed DNS again; SDL3 and Windows cross compiler unavailable. Seven disposable CMake configurations produced real JSON inventories with 36 registrations in the positive control and 35 in each of six single-omission cases. Isolated Python comparisons of the exact old mandatory set and proposed expanded set passed 21 assertions: old set accepted all six incomplete inventories; expanded set identified exactly the omitted registration and accepted the complete control. These were synthetic no-op registrations, not production CTest executions or a run of the full runner/checker. Permanent regression methods exercise each missing name in the runner and both paired receipt scopes; they remain unexecuted here. Existing shared set import in check_review_pair.py was inspected. Preserve frozen acceptance pin and previous evidence.

Coordination: reviewed master 756d207d2715360289841c0b59c1b92e35f62670, eight recent master and eight candidate commits, both roadmap/backlog versions, 35 open PRs and issues #52/#53, and twelve targeted PR file lists (#74/#87/#88/#89/#85/#86/#84/#81/#82/#51/#54/#78). #74/#81/#87 already own earlier runner work, so extend only the integrated #88 leaf. Burger #51 remains separate and unapproved at a0972bfa236cb1cf664f4149e08208695cc910c1; no direct conversation access. ENG-002 and QA-002 remain in progress, GAME-006 and REL-002 remain pending. Next: execute the frozen native baseline, then full current candidate build, CTest/Python and paired receipts, both earned Warden routes and Windows install/recovery. No master merge, CI settings change, spending, deployment or canon change.

## 2 January 2027 — reject unregistered skill awards (04:00 UTC)

ENG-002 / QA-002 / GAME-006 (#52). On consolidated input [e248b53](https://github.com/Adzffs/GameEngine/commit/e248b53786592f1799cfa248b92063c5ddb33907), SkillSet::AddXP uses map operator[] and silently creates an entry for NONE or an unknown enum, even when the award is zero or negative. Preserve the constructor's five registered skills and the existing GetSkill throwing lookup contract. Use find and ignore awards to unregistered skills; valid XP thresholds and saturation remain unchanged. This is a defensive internal boundary correction, not evidence of an externally exploitable progression bug. No save format, skill catalogue, balance or content change.

Evidence: five production Skill/SkillSet/SkillType source and header blobs reconstructed and individually Git-hash matched to the input. GCC 14.2 C++20 with fatal undefined-behaviour sanitization at -O0 and -O2: standalone probe executed 27 assertions per mode, original implementation failed 12 per mode, corrected implementation passed all 54 executions. Tests cover NONE, -1 and INT_MAX enum values with zero, INT_MIN, ordinary and maximum awards, preservation of known skills, each valid skill's level-two threshold and XP saturation. Permanent assertions are added to the existing ProgressionIntegerLimitsTests, linked to GameEngineCore and already in the mandatory acceptance inventory; its full target was not executed. Native git ls-remote still fails DNS; SDL3 and Windows cross compiler unavailable. No playable executable produced.

Coordination: inspected master 756d207, five recent master and eight candidate commits, roadmap/backlog on both branches, 35 open PRs, issues #52/#53 and nine targeted file lists including #62, #74 and #88. Earlier integer-limit work #62 did not change SkillSet; retain its existing health/skill assertions. Burger #51 remains separate at a0972bfa, no canon change or direct conversation access. Extend the existing #88 integration branch instead of creating another stacked PR. ENG-002 / QA-002 remain in progress; GAME-006 / REL-002 acceptance pending. Next: frozen native baseline, full current candidate headless/client test runs, Windows package and earned Warden journeys. No spending, deployment, master merge or CI changes.

## 2 January 2027 — reject known client-only registrations in headless acceptance (06:00 UTC)

ENG-002 / QA-002 / GAME-006 / REL-002 (#52). The selected headless CTest inventory uses `-L headless`; a known client-only test accidentally registered with that label would previously satisfy the minimum-name check. If both inventories made the same mistake, the paired label comparison would also accept it. Preserve existing mandatory names and parity checks but reject any intersection with the 32 known `CLIENT_REQUIRED_TESTS` in the selected headless inventory, including the client receipt's headless-labelled subset. Reject explicitly required client-only names in headless summaries. This is an additional classification guard, not proof of the build's SDL linkage or receipt authenticity; it does not discover arbitrary unknown client tests or registrations excluded by the headless filter. No CMake targets or test labels changed.

Evidence: CMake/CTest 3.31.6 and Python isolated probe using five disposable CMake configurations and actual `ctest -L headless --show-only=json-v1` output. 31 assertions passed: old minimum-name and parity logic accepted the three erroneous cases; new scoped logic rejects AudioPlaybackTests, CharacterFitPreviewTests.diagonal and all 32 known client-only registrations when headless-labelled, allows the core-only and additional unknown headless controls, preserves client-mode minimum-name checks and detects ordinary parity mismatch. Probe transcribed the relevant guard logic; the production runner, permanent Python regression methods and full production suites were not executed. New permanent tests cover a real disposable runner fixture, malformed headless summary and matching contaminated paired inventories. Native git ls-remote again failed DNS, SDL3 unavailable locally; no new executable or release acceptance.

Coordination: inspected default master 756d207, eight recent master commits, eight candidate commits through 238337c, both roadmap/backlog versions, 35 open PR summaries, two open issues and seven targeted file inventories (#74/#87/#88/#81/#51/#82/#89). Extend the existing #88 leaf; #51 Burger proposal at a0972bfa remains separate, direct conversation unavailable. Preserve frozen 9177987 and historical receipts. ENG-002/QA-002 remain in progress, GAME-006/REL-002 planned. Next: native frozen baseline and current candidate paired runs, clean Windows package/recovery, then earned story routes. No CI, master, paid assets, canon, deployment or spending changes.

## 2 January 2027 — single-conversation objective contract (12:00 UTC)

GAME-005 / GAME-006 / STUDIO-070 / QA-002 (#52). `QuestSystem::RecordTalkedToAgainstDefinitions` assigns the full required amount and changes the objective to ready on one matching conversation. The catalogue previously accepted positive talk quantities greater than one; such content would advertise a count the runtime cannot enforce. Require exactly one for TALK_TO_CHARACTER in `QuestDefinitionDatabase::IsValidDefinition`, which also feeds catalogue and ContentValidator checks. Do not alter existing quests, reward choices, progression, save format, or multi-quantity gathering/crafting/defeat objectives. Repeated-conversation objectives would need an explicit new contract, not a larger count. The existing canonical Tracks in the Ash requires one conversation.

Evidence: isolated C++20 predicate harness with GCC 14.2.0, fatal UBSan, -O0 and -O2. Cross-product of four objective kinds and seven counts (INT_MIN, -1, 0, 1, 2, 3, INT_MAX): original quantity predicate failed three expectations per build; corrected predicate passed all 28 per build (56 executions). Harness transcribes only the quantity predicate with other fields assumed valid, not the production catalogue or runtime. Added permanent QuestDefinitionTests cases for zero, two, three, maximum and valid one through both definition and content validation. Full test target, native client and gameplay remain unexecuted; git ls-remote failed DNS, SDL3 missing. No new executable.

Coordination: reviewed default master 756d207 and eight recent commits, consolidated fafa8c6 and eight recent commits, both roadmap/backlog versions, 35 open PRs and two open issues, and ten targeted PR file inventories. #81 already validates talkable NPC and reward dialogue context; this increment adds the distinct quantity contract on its downstream #88 candidate. #82 geography candidate 68dfd1a and unapproved Burger #51 at a0972bfa untouched. No direct Burger conversation access. ENG-002 and QA-002 remain in progress; GAME-006, STUDIO-070 and REL-002 acceptance not closed. Prioritize frozen native baseline and current candidate verification, Windows package and both earned Warden routes before adding further content. No CI, master, spending, deployment or canon change.

## 2 January 2027 — 16:00 UTC: reject sparse integration sources

Scope: ENG-002, QA-002, STUDIO-092 (bounded review tooling), issue #52. Inspected default master at `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap/backlog revisions, eight recent default commits and eight current candidate commits, all 35 open PR titles and two issues; examined #61/#74/#85/#87/#88/#89 changed-file inventories and #51 proposal. #51 remains proposed only; no runtime/lore/map change. Use the existing #88 stack rather than introduce another overlapping PR.

**Finding:** a local Git sparse checkout can produce a successful `prepare_integration.py` receipt with the correct commit/tree but missing tracked files in the new linked worktree. Reproduced with Git 2.47.3: after setting cone mode to include only one directory, `git worktree add --detach` inherited sparse checkout and the omitted directory had skip-worktree entries. The acceptance runner already rejects incomplete indexes; fail at preparation instead, before creating merge objects or a worktree. [Git worktree configuration documentation](https://git-scm.com/docs/git-worktree.html#_configuration_file) describes the shared/worktree-specific configuration boundary.

**Decision:** read effective `core.sparseCheckout` as a boolean and refuse enabled sources, recommending a full review clone. Do not disable the developer's sparse checkout, alter configuration, remove refs or change CI. A full source with a different sparse sibling remains usable. The check is a conservative preflight, not a general verification of all checkout filters or a substitute for runner cleanliness/inventory checks.

**Evidence:** exact original tool blob `104dc14c16e2dd8d94ca7d69b3054fdcbe2aa4c1` was reconstructed and hash-verified in the local sandbox. New native Git fixture module initially failed 2/4 tests (main and linked sparse sources were accepted). After the change, 4/4 passed under Python 3.13.5 and again under `-O` (8 test executions), using disposable repositories. Refusal leaves destination absent and source refs, index flags, configuration and worktree inventory unchanged; full sources still materialize the omitted test fixture. Locally tested production/test blobs: `78900b1add88732c6d78d85f65420ac53db247b2` and `f2b4c063622b930c913ab131a397330b1052a0e1`.

Reproduce from a full checkout: `python -B -m unittest discover -s tests -p 'test_prepare_integration_sparse.py' -v`; repeat with `-O`. Native production checkout still fails DNS resolution; SDL3 not installed. Full regression discovery, actual candidate checkout, Windows and gameplay remain unverified. ENG-002 and QA-002 remain in progress; STUDIO-092 remains planned overall. No acceptance or release gate promoted. Next: use a clean non-sparse full clone, select the live reviewed candidate commit/tree, run paired native acceptance, then clean Windows extraction/save recovery. Preserve the prior frozen evidence pin.

## 2 January 2027 — 18:00 UTC: fresh bank visit defaults

Scope: GAME-005, GAME-006, QA-003, GAME-004; issue #52. Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, eight recent default and eight candidate commits, both roadmap and backlog versions, 35 open PR summaries, two open issues and nine targeted PR file inventories (#54/#74/#88/#51/#82/#80/#81/#89/#85). #54 owns earlier HUD/bank usability work; the current consolidated #88 source already contains those bank changes. #51 remains unapproved proposal at a0972bfa; no direct Burger conversation access. Extend #88 rather than add another competing PR.

Finding: bank search and the 1/5/10/ALL quantity control survive menu closure; the next visit can open with hidden items and an unexpected bulk transfer setting. A new explicit bank menu opening now clears the search and defaults to one item. The current visit retains its chosen search and quantity across ordinary authoritative refreshes. No changes to bank contents, server validation, transaction quantities selected during a visit, prices, save formats, or other station behavior. This is a conservative UX choice; persistent quantity preferences can be a separate explicit setting later if desired.

Evidence: isolated GCC 14.2 C++20 probe of the exact prior OpenStationMenu function (531 ASCII bytes, FNV-1a 896cd4b2 matched the fetched source). Controlled stand-ins for DismissStationMenu and SDL text input, no real SDL. 48 assertions each at -O0 and -O2 with fatal UBSan: original 34/48 per build; replacement 48/48 per build (96 successful assertions). Checks include with/without a window, reopen after each of four transfer quantities, empty filter, default amount, other station and text-input behavior. Extended existing ClientBankIntegrationTests with actual SDL input, ordinary authoritative refresh and a close/reopen through the existing world station interaction. Those permanent integration assertions are not executed here. Native git ls-remote failed DNS; SDL3 is absent. No new executable, rendered UI, complete CTest, Windows package or player acceptance.

Roadmap: ENG-002/QA-003/GAME-005 remain in progress; GAME-006 and REL-002 remain pending. Next: frozen native baseline, full integrated candidate build and tests (including ClientBankIntegrationTests), Windows install/recovery and both earned Warden routes; observe actual bank reopen and bulk transfers during uncoached play. No CI settings, master merge, spending, paid credits, deployment, public announcements or canon changes.
