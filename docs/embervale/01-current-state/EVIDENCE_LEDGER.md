# Evidence ledger and review limits

**11 December 2026** · [Current branch, Windows test results and limitations](CURRENT_STATUS.md) · [Dated reports](../06-development/REPORTS.md)

The [launcher candidate](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md) records interim Windows results and the remaining build and extraction checks. The [10 December package record](../06-development/CHARACTER_APPEARANCE_2026-12-10.md) identifies the earlier character playtest. [Playtest findings](../06-development/playtest-research-2026-12-10/README.md) separate reproduced behaviour from proposals. The [documentation audit](../06-development/DOCUMENTATION_REVIEW_2026-12-10.md) describes what was checked again. The November figures below remain attached to their individual sources.

The [11 December follow-up](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md) records the save changes, Windows results, separate recovery package, archive review and remaining limits. Use its source pin when repeating those checks.

**Custom-character evidence, 22 November:** The [pilot review](../06-development/CUSTOM_CHARACTER_REVIEW_2026-11-22.md) records eight standing body views, twelve south idle/walk source-exact cells, independent tunic/trouser layers, binary alpha, zero off-body clothing pixels for this close-fitting proof and exact dressed composition. The [retained source](../../../assets/embervale/custom-character-pilot/README.md) includes original hashes and decision files. Browser interaction checking was blocked by unverified active Windows browser URL; preview syntax passed. This is authoring/reference evidence, not a game-renderer, save/creator, full eight-way animation or owner-acceptance result. Default runtime f2b5c6b and separate art candidate 2c7b915 are distinguished in the [plan](../05-game/CUSTOM_CHARACTERS.md).

**Linux asset-validation evidence, 20 November.** [Asset resource validation](../06-development/ASSET_RESOURCE_VALIDATION_2026-11-20.md) pins code 4d7d01cb16ce5025687d2f1e0f2bb87513475f58: Linux 120/120 SDL and 98/98 standalone headless CTest entries, 79/79 Python units per interpreter, bounded PNG/metadata/budget rejection, real SDL fallback/accounting and private package refusal/repair with spaced Multi-Config Release. Current source art/masters/bindings remain unchanged. Texture memory is a recorded RGBA estimate, not measured VRAM. Earlier publication/recovery/Windows results retain their source pins. See [current status](CURRENT_STATUS.md); historical sections below retain their scope.


**Original review:** 18 November 2026.\
**Game-code baseline:** `e9d32932e8f9b27e96283313cca320058792a81f`.\
**Original review method:** Read-only GitHub metadata, pinned source reads, recursive tree/history inventory, PR inspection and source-derived counts. That initial documentation review did not build the game.
**Subsequent verification:** A clean local build of documentation merge `c697386382845f17ce02027e6bade24591a9eb36` passed all 81 existing tests. The exporter change passed all 83 CTest entries. The [dated record](../06-development/BASELINE_VERIFICATION_2026-11-18.md) preserves those baseline/export results. Later parser/runtime changes require evidence for their own source revision.

This ledger is the factual boundary for the documentation pack. A roadmap can describe ambitious future work while this file remains conservative about what exists and what was verified.

## 24 December 2026 — Audio authoring validation under optimization (14:00)

ART-004 / QA-002, [consolidated candidate #74](https://github.com/Adzffs/GameEngine/pull/74), starting at `8891d0faab330dbd3f71a659ac29331c892a207b`. The audio pilot used Python assertions for endpoint silence, duration, peak/RMS and WAV metadata. Python's [assert specification](https://docs.python.org/3/reference/simple_stmts.html#the-assert-statement) removes these checks under optimization. A synthetic cue with a nonzero initial sample was rejected normally but successfully written and verified by the original generator under -O. This is an authoring/verification boundary defect, not a fault in the existing shipped sound bytes.

Replace debug assertions with explicit ValueError checks in both modes, validate WAV metadata, frame count and exact decoded PCM against the synthesized sample vector, and retain read-only byte/manifest comparison in check mode. Keep the original synthesis, gain and manifest schema unchanged. This is not an atomic multi-file export or an arbitrary-input WAV security sandbox.

Native Python 3.13.5: reconstructed the exact prior generator (blob a3551b281d699c9d8eb9008edde0ec6b0f1d1436); all 15 regenerated WAV Git blob hashes and the manifest blob d3e8d85a88c83a4fbd81c86df23959396fed37af match the pinned Git tree. Five new unit tests pass normally and under -O (including eight invalid PCM and five invalid WAV subcases); both full 15-clip check-mode runs pass. Tested new generator blob 9d95feae49c9155372894356843c119f4da895cd and test blob 8a07a347b1614d50cb61f15b919f34c9db6abc36. Reproduction: `python -m unittest discover -s tests -p test_audio_pilot.py`, repeat with `python -O`, and `python tools/audio/build_audio_pilot.py --check`, repeat with `python -O`. Tests use temporary synthetic assets; existing sounds were regenerated locally only to compare hashes, not changed in the repository.

Coordination: default master 756d207d2715360289841c0b59c1b92e35f62670, both roadmap/backlog versions, 29 open PRs, issues #52/#53 and Burger's #51 proposal reviewed; relevant audio, packaging and consolidated PR paths inspected. Native GitHub checkout failed DNS; full CTest, full Python discovery, actual SDL playback, physical-device mixing and Windows acceptance remain unverified. No asset bytes, runtime audio, gameplay, CI, canon, paid credits or release gates changed. ART-004 and QA-002 remain open; integrated runtime/save safety and clean package acceptance remain higher priority. See [audio feedback evidence](../06-development/AUDIO_FEEDBACK_IDENTITY_2026-12-14.md).

## 24 December 2026 — Mandatory client packaging integration (06:00)

QA-002 / REL-002, [consolidated review #74](https://github.com/Adzffs/GameEngine/pull/74), starting at `9cd13b3f664ebfc02b96833ee669139e078c6dce`. The pinned CMake registers WorldArtPackagingIntegration only when the generator matches Ninja. Previously the acceptance runner inherited the generator and did not require this test by default, so a normal Makefiles client fixture could produce commands_passed without the packaging check. Align the client runner with the existing native handoff: explicitly configure with `-G Ninja` and require WorldArtPackagingIntegration; headless generator selection is unchanged. The existing explicit `--require-test` remains compatible. This is a review-tool contract, not a change to general game builds or the Windows packaging implementation.

Native verification: reconstructed the exact prior runner (Git blob `fb9d80d0c01eaaacb5ea7e5c90d6322e39b6b813`) and tested the modified runner (blob `379cc17c9df3f8b3939b4b79f8daf139a4277ff7`) with disposable Git/CMake repositories using Git 2.47.3, CMake 3.31.6, Ninja 1.12.1 and Python 3.13.5. Five focused scenarios passed: prior Makefiles fixture returned commands_passed with 58 synthetic CTest entries and no packaging gate; new runner overrode the inherited generator, passed 59/59 synthetic entries with the gate; missing gate failed before CTest; disabled gate failed despite CTest's zero exit; headless mode still passed 27/27 without the gate. The initial fixture assertions used counts one too low; corrected them and reran all five against the hash-matched runner. Two new analogous repository tests and updated controls are included but the full repository test module is not executed here. No real SDL library, game or package is used by the isolated fixtures.

Coordination: master remains `756d207d2715360289841c0b59c1b92e35f62670`; reviewed both roadmap/backlog versions, 29 open PR titles, two open issues, #78 packaging boundary and Burger's #51 proposal. No runtime, CI, map, lore, save format or release changes. Native GitHub checkout failed DNS again. The fresh full native client acceptance, clean Windows extraction/recovery and continuous player journey remain open; no historical receipt is promoted. See the updated [acceptance handoff](../06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md).

## 24 December 2026 — Git checkout identity preflight (04:00)

QA-002 / REL-002, [consolidated review #74](https://github.com/Adzffs/GameEngine/pull/74), starting at `29745905c6865539c12d2e3f5ac1d4361d851b6b`. A caller's alternate Git index can hide real staged changes while the worktree bytes match HEAD, allowing the existing runner to produce a successful receipt despite its clean-checkout requirement. Following [Git rev-parse --local-env-vars](https://git-scm.com/docs/git-rev-parse.html), query the installed Git's repository-local variable names in an environment without Git overrides, then refuse inherited repository-local settings before inspecting the checkout or creating evidence. Report variable names only; do not change the caller's environment, index, or repository. Nonlocal settings such as GIT_TERMINAL_PROMPT remain allowed. Run from an ordinary clean shell, without inherited Git hook/index/worktree settings. This is a provenance guard, not a security sandbox for an untrusted Git executable, local configuration, filesystem or concurrent writer.

Native verification: reconstructed the exact pre-change runner (Git blob `cc67af74c87b01f03811017f1dffc0193c3e45b5`) and exercised it and the modified runner (blob `fb9d80d0c01eaaacb5ea7e5c90d6322e39b6b813`) on disposable Git/CMake/Ninja repositories using Git 2.47.3, CMake 3.31.6, Ninja 1.12.1 and Python 3.13.5. Four focused scenarios passed: old runner rejects the actual dirty index but returns commands_passed under a clean alternate index (27 synthetic CTest entries), new runner rejects that override before output; new runner rejects inherited config injection; rejects directory/worktree overrides; and allows a nonlocal setting with 27/27 synthetic CTest entries and 1/1 Python test passing. The actual index remained dirty in the negative case. Four analogous tests are added to the repository module; these exact module methods and full game acceptance have not yet run.

Coordination: reviewed unchanged master `756d207d2715360289841c0b59c1b92e35f62670`, 29 open PRs, two open issues, master and candidate roadmap/backlog and Burger's #51 proposal. Extended the existing review branch only, without changing runtime code, map, save format, lore, CI or release gates. Native GitHub checkout again failed DNS; full current-pin native acceptance and clean Windows packaging/recovery remain next. Historical test receipts are not promoted to this revision.

## 24 December 2026 — Python acceptance receipt coverage (02:00)

On [PR #74](https://github.com/Adzffs/GameEngine/pull/74), after `2328d3839a94daebf2f73844f78dc18d63e397f1`, extend the existing Python discovery receipt for QA-002 / REL-002. The previous count-only report made it difficult to distinguish an intentional platform skip from missing coverage. Following the [Python unittest TestResult contract](https://docs.python.org/3/library/unittest.html#unittest.TestResult), retain existing counters and exit policy, record skipped IDs and reasons plus failure/error/expected-failure/unexpected-success IDs (including fixture and subtest IDs), and explicitly report `all_discovered_passed`. Mixed skips and expected failures remain allowed by the existing command-status policy, but do not constitute complete discovery coverage. This flag is not a substitute for the full suite or release gates.

Verification: native Python 3.13.5 ran nine disposable discovery scenarios: clean, method skip, class fixture skip, failure, error, expected failure, unexpected success, failed subtest and empty discovery. All nine matched the expected exit code, details and completeness indicator. Three additional full-runner fixture methods and two existing fixture assertions are provided; the complete repository test module and full game suite are not executed here. Native GitHub checkout failed DNS resolution on this run. No gameplay, CI, saves, map or lore changes. Current Windows packaging, full pinned Linux acceptance and human starter acceptance remain open. Review skip identities before any release decision; do not transfer earlier receipts to this revision.

## 22 December 2026 — River Crossing review evidence and remaining acceptance

This is a cross-branch evidence index, not a new test receipt or a release decision. Default branch remains `756d207d2715360289841c0b59c1b92e35f62670`. The following results are contributor reports inspected on 22 December; the exact tested source is not interchangeable with a newer PR head.

| Work | Tested source and evidence | Boundary / next check |
|---|---|---|
| Consolidated Linux review (#74) | `64780c14a442e08aa33d1a8cc96eec7b65eb8da9`, tree `62638d2177827cb30a6e2f0a7be0a3288839a3d4`: [native receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162), 142/142 CTest, 57 required names, 181/181 Python, documentation 163 Markdown files / 2,502 links / 102 tasks. | Dummy SDL, Linux only. Keep the [earlier failed receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7907157576) at its own pin; do not transfer the pass to descendants. |
| Packaging safety (#78) | [Focused exact-source replay](https://github.com/Adzffs/GameEngine/pull/78#issuecomment-7961858474) against `e82cc3e3217b4be7b0ef047994a57a5d29d353d0`: 19/19 normal and 19/19 optimized Python tests, synthetic build files, mocked manifest and dependency discovery. | Actual Windows DLL resolution, no-replace publication, extraction, both launchers and isolated slot recovery remain required. |
| Continuous Warden supply study (#79) | [Native report](https://github.com/Adzffs/GameEngine/pull/79#issuecomment-7944150223): historical runtime `d4072b822878dde4d821a2cd5544a793324289b9`, tooling `51345673f846bcbaf196c2672bd49ce48432afa1`, twelve successful deterministic attempts and reloads across 32/28/24 tonics. | Not the consolidated runtime, not a human playtest, and not evidence for alternate combat styles, full-bag loot, or a safe production supply budget. Recheck retained logs against the subsequently hardened inventory checker. |
| Matched shield funding (#80) | [Draft comparison](https://github.com/Adzffs/GameEngine/pull/80), inspected head `f42d28edcac73c573f3c34c94a814375b8e7bbbf`: source and synthetic tests only; no native shield result found. | Compare both 28-tonic arms on the same historical runtime, with two attempts per route and complete evidence. No production price or recipe change. |
| Proposed lore (#51) | [Worldbuilding proposal](https://github.com/Adzffs/GameEngine/pull/51), separate from the playable map. | Not approved canon. Leave runtime geography and lore unchanged. |

### Pacing decision boundary

The reported copper-funded 28-tonic control took 10,400 / 10,691 total ticks (Torren / Nessa), of which 6,352 / 6,118 were preparation. At 0.6 seconds per tick the 60-minute upper design target is 6,000 ticks. Holding other phases constant leaves 1,952 / 1,427 preparation ticks respectively; this requires about 69% / 77% less preparation than the control. These are diagnostic budgets, not measured player times or a prediction that crafting achieves them. The 24-tonic arm still takes 94.86 / 97.82 nominal minutes and leaves only one / two tonics and no meat. Do not lower healing further solely to satisfy the clock. Compare funding throughput before deciding whether to tune the economy or make Warden a later optional milestone.

### Roadmap order and ownership

- Order 1: REL-002 remains planned; QA-002 remains in progress. Verify a clean Windows package and recovery on a pinned candidate using the [release process](../06-development/RELEASE_PROCESS.md).
- Order 2: GAME-004/005/007 remain in progress. Native matched funding evidence is the next actionable experiment; preserve distinct source pins and receipts.
- Orders 3–4: QA-003, GAME-002, ART-002/004 and QA-005 still require the [observed journey and hardware checks](../06-development/playtest-research-2026-12-10/validation.md). Do not equate a scripted route with uncoached acceptance.
- [Issues #52](https://github.com/Adzffs/GameEngine/issues/52) and [#53](https://github.com/Adzffs/GameEngine/issues/53) stay open. Avoid new sibling tooling until existing evidence is obtained; no release, CI or production changes.

Coordination: reviewed the latest default branch, consolidated roadmap/backlog and release gates, 27 open PR summaries, both outstanding issues and the current #51/#74/#78/#79/#80 evidence. Native Git access failed DNS again; no new local build or test run. This ledger update preserves the previously accepted source pin and does not assert a pass for the documentation successor.

## 23 December 2026 — integration disposition and next acceptance pin

The master head is unchanged at `756d207d2715360289841c0b59c1b92e35f62670`; #50 remains `aad4cfaa9417199308292e3c44545c8e47769544`. Reviewed the 29 open PR summaries, issues [#52](https://github.com/Adzffs/GameEngine/issues/52) and [#53](https://github.com/Adzffs/GameEngine/issues/53), both master and consolidated roadmap/backlog versions, release gates, and recent #74/#80/#81/#82 evidence. This is a source-level coordination update, not a new receipt.

### What is in the review candidate?

Pre-documentation #74 pin [a5f297d](https://github.com/Adzffs/GameEngine/commit/a5f297d0751d503e7dda5f58c3bab3384737661a), tree `b290fab444e59ccf6ca582afc1f65b8156fe3b18`: 1,246 non-directory entries in the complete recursive Git tree. Against the last full passing Linux pin `64780c14a442e08aa33d1a8cc96eec7b65eb8da9` exactly four paths differ: this ledger, RELEASE_PROCESS.md, tools/package_character_playtest.py and tests/test_playtest_package_transaction.py. The three packaging paths are byte/object and mode identical to #78's current head. The [22 December integration comment](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7969329217) records their incorporation. Do not reapply #78 or close it solely on source identity.

| Review lane | Inspected head | Source disposition and required evidence |
|---|---|---|
| [#78 packaging](https://github.com/Adzffs/GameEngine/pull/78) | `40ec5dc50d8f1eee542f039936b097739c3bac6d` | 3/3 PR paths exactly present in #74. Integrated Linux suite and Windows extraction/recovery pending; no duplicate merge. |
| [#81 content validator](https://github.com/Adzffs/GameEngine/pull/81) | `8c6219235f8c1bc67f12ab491edab4880f157b59` | 0/6 exact paths, all six already exist in #74 with older content. Includes three runtime source files, two registered test files and the consolidated report. Isolated quest scenarios and map parity checks reported in PR; production catalogue/full CTest unverified. Validate ContentValidationTests and QuestDefinitionTests plus full native suite before incorporating; retain shared report changes. |
| [#82 world and capture](https://github.com/Adzffs/GameEngine/pull/82) | `580429cc1ee7f09d1547982032647c4a9de9cd07` (reviewed source); [942c988](https://github.com/Adzffs/GameEngine/commit/942c98813d030056349a8a38fd945827738d7ec1) adds one report index row | Original 0/8 exact PR paths in #74, six newly authored paths and two changed diagnostic files. No shared changed paths with #81 at the reviewed pins. Static route and synthetic capture evidence are not native map import or screenshot acceptance. Verify actual renderer and compare all 12 pairs before approving map adoption. The index fix is one line only; verified root README → REPORTS.md → review document at the published head. Full documentation sweep pending. |
| [#77 capacity experiment](https://github.com/Adzffs/GameEngine/pull/77) | `88d7f4b87aa173f5d048808f63b6860498813d81` | 0/2 exact paths, both differ from #74. Keep experiment and original control separate; do not replace the baseline continuous-story source. |
| [#79 Warden](https://github.com/Adzffs/GameEngine/pull/79) → [#80 funding](https://github.com/Adzffs/GameEngine/pull/80) | `081dc99d7256959e0b4844e12aee56508c98c8cf` → `0a062beca18f1c5332f5de0f73bbebc923a122e3` | #79 has 0/10 exact paths (one existing report differs, nine absent); #80 has 0/10 exact paths, all absent. #80 is explicitly stacked on #79, not an independent second patch. [Latest comparator evidence](https://github.com/Adzffs/GameEngine/pull/80#issuecomment-8003379440) is 11 mocked focused tests in each Python mode, not matched native results. Preserve original receipt pins; use #80 for paired funding experiment before integration or tuning. |
| [#51 worldbuilding](https://github.com/Adzffs/GameEngine/pull/51) | `edb6d83c19c284bff6c7472bfdc4bc41e823e147` | 0/5 exact paths, two existing docs differ, three absent. Proposed lore remains excluded, not a lost feature or canon approval. |

Method: compared paginated changed-path inventories of the seven lanes (counting #79 and #80 separately) against their complete recursive head trees and #74 tree by path, mode, type and object SHA. No semantic-equivalence or Git ancestry inference from matches. The earlier [source reconciliation](../06-development/RIVER_CROSSING_RECONCILED_EVIDENCE_2026-12-20.md) remains the disposition for older runtime sibling PRs; do not merge those independently simply because they remain open. No closures or ancestry changes made.

### Next executable sequence (no additional branch needed for these checks)

1. **Order 1 / QA-002, REL-002:** take the latest reviewed #74 head and its exact tree from GitHub after this ledger-only change; use a clean detached checkout and the [serial acceptance command](../06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md). Keep the prior passing 142 SDL / 181 Python receipt pinned to 64780c1. Include the new package transaction tests, documentation sweep, then a clean Windows package/extraction, both launchers, slot ownership/recovery and an unchanged developer save. Do not accept a historical receipt as the new result.
2. **Order 2 / GAME-007, QA-002:** independently validate #81 with the named native tests and complete suite; incorporate on the review branch only after review. For GAME-004/005, execute the eight matched attempts from #80 (two routes × two funding arms × two repeats); compare actual tick costs, health, supply use, coins and reward/reload, retaining failures. Do not change prices or healing target before this evidence.
3. **Orders 3–4 / GAME-002/005, ART-002/004, QA-005:** use #82's separate landmark map, validate actual importer, capture all 24 images, inspect matched scenes and record human navigation/visual/audio acceptance separately. Keep canonical world selected until approval.
4. GAME-006 and broader alpha/multiplayer expansion remain gated; no new task is marked complete. #52/#53 remain open. The owner need not perform a playtest before developers run the available native checks.

Native `git ls-remote` returned exit 128 (Could not resolve host: github.com) this session. GitHub connector readback and tree comparison succeeded; no new native build, full test run, gameplay, Windows or device acceptance was performed. No paid credits, CI, master, deployment, balance or canon changes.

## 23 December 2026 — mandatory native acceptance inventory

QA-002 / GAME-007 / ART-004, issue #52, existing #74 review lane. At reviewed head `7a9449b63edd22b0aa28d0aeb481d35227d10cec`, the pinned runner only required the PCM peak regression when the caller supplied an explicit flag; it also did not require the registered content and quest definition checks. A missing registration could therefore yield a green command receipt. The CMake source registers all three as headless tests even without SDL. Require `ContentValidationTests`, `QuestDefinitionTests` and `AudioPcmPeakTests` by default in both headless and client modes, independent of optional flags. The Ninja-only `WorldArtPackagingIntegration` remains an explicit requirement of the full acceptance handoff; no generator, CMake or CI changes.

Evidence: copied the exact original runner (Git blob `01ca8d928ac929ee1867bc68afef45f85129a8a4`) into an isolated Linux directory and verified its object hash; patched runner blob `a1b2f00f82c03865a9e69e28af351fb336f6e01b`. Exercised both with real Git, Ninja, CMake, CTest and Python on disposable synthetic repositories. All six old-runner omission scenarios returned commands_passed (one missing name at a time in headless and client modes); all six corresponding patched cases failed before CTest execution and recorded the missing name. Two complete-inventory patched controls passed (27 and 58 synthetic CTest cases). Client fixtures use a stub SDL package config, not actual SDL. Added four repository regression methods, including a client missing-headless check; the full repository test module and actual game suite were not run. Updated existing optional-registration fixtures to use a genuinely optional name.

Coordination: master unchanged at `756d207d2715360289841c0b59c1b92e35f62670`; reviewed 29 open PRs, issues #52/#53, both master and #74 roadmap/backlog versions and #51 proposal. No new sibling PR; #81 changes runtime content validation and #82 changes world/capture tooling, neither edits this runner/test pair. #51 remains proposed lore. Native Git fetch still failed DNS. Fresh full candidate acceptance, native Windows package/recovery, human journey and physical audio remain open; no promotion of historical receipts or roadmap statuses. Continue with the pinned serial command in the [acceptance handoff](../06-development/RIVER_CROSSING_ACCEPTANCE_HANDOFF_2026-12-21.md), including the explicit Ninja packaging requirement.

## 1. Status vocabulary

| Status | Meaning | Evidence required to use it |
|---|---|---|
| SOURCE VERIFIED | A definition, path, algorithm, configuration, or behaviour is present in inspected source. | Exact commit and source path; explain any inference. |
| REMOTE RESULT VERIFIED | A specific repository action has an observed outcome. | Exact commit where applicable, result URL, date, outcome, and limitations. |
| HISTORICAL REPORT | An earlier PR, note, or document claims an outcome. | Link and date; preserve the distinction from current verification. |
| PLANNED | Work is included in the current proposed implementation sequence. | Scope, dependency, owner when assigned, and exit evidence. |
| PROPOSED | A design option or recommendation awaits an implementation/design decision. | Rationale, tradeoffs, and decision point. |
| UNVERIFIED | Evidence is missing or does not establish the claimed outcome. | State what would resolve it. |

“Done” in a work tracker should require the relevant acceptance evidence and merged implementation. A source inventory, generated document, passing isolated unit test, or test result for a different commit is not a substitute.

## 2. Original source-review observations before PR #3

| ID | Observation | Evidence and interpretation |
|---|---|---|
| EV-001 | Default branch is `master`; reviewed head is `e9d3293…`. | [Repository](https://github.com/Adzffs/GameEngine), [branch API](https://api.github.com/repos/Adzffs/GameEngine/branches/master), and [commit](https://github.com/Adzffs/GameEngine/commit/e9d32932e8f9b27e96283313cca320058792a81f), checked 18 November. |
| EV-002 | Head merged PR #2 on 17 November 2026 at 04:39:29 GMT. | [Merge commit](https://github.com/Adzffs/GameEngine/commit/e9d32932e8f9b27e96283313cca320058792a81f) and [PR #2](https://github.com/Adzffs/GameEngine/pull/2). |
| EV-003 | Complete recursive baseline tree returned 363 file entries, including 272 `src/` files and 81 test `.cpp` files. | [Pinned tree](https://github.com/Adzffs/GameEngine/tree/e9d32932e8f9b27e96283313cca320058792a81f); API recursive response was not truncated. Counts exclude directories. |
| EV-004 | Exactly three Markdown documents are on the reviewed default branch, with no root README or licence file in that tree. | Same complete tree. This describes the baseline before this pack is integrated. It is not a claim about every branch. |
| EV-005 | PR #1 was open and unmerged at the baseline review. | [PR #1](https://github.com/Adzffs/GameEngine/pull/1), branch `docs/project-documentation`, inspected head `6e61d4984e55385ab2031d5a99b11189b4f87c23`. It proposes eighteen documentation files based on a September snapshot. |
| EV-006 | No release objects were returned by the releases endpoint. | [Releases](https://github.com/Adzffs/GameEngine/releases), checked 18 November. This does not rule out untagged/manual builds. |
| EV-007 | The branch summary reported `protected: false`; the repository rulesets endpoint returned an empty array. | [Branch API](https://api.github.com/repos/Adzffs/GameEngine/branches/master) and [rulesets API](https://api.github.com/repos/Adzffs/GameEngine/rulesets), checked 18 November. Record as observed settings, not a full organisation/security audit. |

## 3. Updated local build evidence

[PR #3](https://github.com/Adzffs/GameEngine/pull/3) merged the handbook and focused cleanup at `c697386382845f17ce02027e6bade24591a9eb36` without changing engine/test source. A separate clean worktree at that commit built successfully on Linux; all **81 original tests passed**, including 4 client and 7 graphics tests using SDL’s dummy driver. The exporter implementation also passed its **72-test headless configuration** and **83-test client configuration**.

The [verification record](../06-development/BASELINE_VERIFICATION_2026-11-18.md) preserves the environment, commands, limitations and machine-readable test/source record. No Windows execution is claimed.

### Current runtime-input implementation

The current slice implements a strict schema-1 parser and file reader, 100×100 runtime geography validation, selected spawn authority and an opt-in World construction path. `EmbervaleWorldValidate` and `GameEngine --world` share that interpretation. Imported playtests default to no player save; explicit save selection includes world/save-sidecar alias checks. [Current source and usage](../04-studio/STARTER_WORLD_IMPORT.md) and [ADR-017](../07-decisions/ADR_017_BOUNDED_STARTER_WORLD_IMPORT.md) identify the implementation boundary.

The runtime-import implementation passed **77/77 headless tests** and **89/89 tests** in the Linux SDL configuration (77 headless, 5 client, 7 graphics). A content-tools-disabled build passed its two selected runtime/launch tests. A real game process loaded an edited normal-tree coordinate `(40,20)`, ran for two seconds with temporary progress and stopped gracefully with exit `0`; it created no files. This used dummy video/software rendering, not visible manual gameplay. The [runtime verification record](../06-development/RUNTIME_IMPORT_VERIFICATION_2026-11-18.md) contains exact source, environment and commands. Windows execution is unverified.

## 4. Principal source evidence

All links in this table are pinned to the reviewed game-code baseline.

| ID | Source | Supports |
|---|---|---|
| EV-010 | [CMakeLists.txt](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/CMakeLists.txt) | C++20, target split, SDL conditions, 70 headless/7 graphics/4 client test registrations. |
| EV-011 | [World.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/World/World.cpp) | Construction, ordered update, command integration, occupancy, spawn validation, recovery and persistence integration. |
| EV-012 | [DevelopmentWorldContent.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/World/Development/DevelopmentWorldContent.cpp) and [header](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/World/Development/DevelopmentWorldContent.h) | 100×100 dimensions, `(0,0)` spawn, fifteen terrain rectangles, seven resources, three stations. |
| EV-013 | [Map.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/World/Map.cpp) and [Tile.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/World/Tile/Tile.cpp) | Constructor pond, unchecked low-level tile access, bounds-aware traversability, terrain/occupancy coupling. |
| EV-014 | [NpcSpawnDatabase.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/NPC/NpcSpawnDatabase.cpp) and [NpcDefinitionDatabase.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/NPC/NpcDefinitionDatabase.cpp) | Ten definitions and spawn anchors; six friendly names and four enemy roles. |
| EV-015 | [ServerCommand.h](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Command/ServerCommand.h) and [Engine.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Core/Engine.cpp) | Existing command boundary and client integration; direct running-toggle seam. |
| EV-016 | [PlayerSaveData.h](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Persistence/PlayerSaveData.h) and [codec](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Persistence/PlayerSaveTextCodec.cpp) | Current version 13, saved fields, version-dependent decoding and migration code. |
| EV-017 | [File store](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Persistence/PlayerSaveFileStore.cpp), [entry point](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/main.cpp), and [existing persistence document](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/docs/DevelopmentPlayerPersistence.md) | Temporary/backup handling, relative save-path policy, startup and controlled-shutdown guarantees and limitations. |
| EV-018 | [Quest catalogue](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Quest/QuestDefinitionDatabase.cpp), [dialogue catalogue](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Dialogue/DialogueDefinitionDatabase.cpp), and [tutorial](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Tutorial/TutorialState.h) | Six quests, prerequisites, alternate completions, dialogue and tutorial definitions. |
| EV-019 | [Item catalogue](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Item/ItemDatabase.cpp), [recipes](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Recipe/RecipeDatabase.cpp), and [shop](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Shop/ShopDefinitionDatabase.cpp) | 23 registered items, 14 recipes, one shop; current economic connections. |
| EV-020 | [Player.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Player/Player.cpp) and [DevelopmentConfig.h](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Core/DevelopmentConfig.h) | Stamina implementation and enabled development XP boosts. |
| EV-021 | [Graphics.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Graphics/Graphics.cpp) and [header](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Graphics/Graphics.h) | Procedural rendering, 32-pixel tile size, camera/minimap and UI features, presentation coupling. |
| EV-022 | [ContentValidator.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Content/ContentValidator.cpp) | Existing catalogue and cross-reference validation to reuse in Studio. |
| EV-023 | [Shop catalogue](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Shop/ShopDefinitionDatabase.cpp), [recipes](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Recipe/RecipeDatabase.cpp), and [starter recipe book](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Recipe/RecipeBook.cpp) | Source-derived profitable cycle: 3 logs cost 3 coins, yield 12 planks, produce 2 shields sold for 24 coins; net +21 before time costs. This inference has not been replayed through runtime transactions. |

## 5. How quantities were derived

Repository file counts were calculated from entries whose Git-tree type is `blob`. Test counts were calculated from CMake calls: seventy `add_gameengine_headless_test`, seven `add_gameengine_graphics_test`, and four explicitly registered client targets. This is not an assertion count. Catalogue counts came from the explicit registered lists, excluding `NONE` sentinels, rather than from the number of switch cases or enum tokens in an entire file.

The history appendix selects gameplay and project commits from the reviewed `master` history. A commit title is evidence that the change was recorded; it does not establish that the original implementation remains unchanged or currently passes tests. The current source is the stronger evidence for current behaviour.

## 6. Review limits and unresolved questions

- The recursive tree was fully inventoried; source inspection was selective. This is not a line-by-line audit of every source or test file.
- Local builds and automated tests are now recorded above. No visible manual playthrough, performance profile, coverage measurement, accessibility assessment or production security audit was performed.
- Existing save codec, file-store, world and engine persistence tests passed in the local suites. This does not prove every legacy edge case or a future edited-map saved-location migration matrix.
- Branch/ruleset observations do not establish all account, organisation, or external enforcement settings.
- The original baseline had no Studio files. Later work adds export, bounded validation and starter runtime import. A narrow resource/station move-preview command is now on a development branch; full editing, guarded publication, undo and graphical preview remain future work.
- Existing economy and character documents contain design intentions as well as factual claims. Code and explicit current decisions take precedence where the documents are stale.
- The old PR #1 quest-verification gaps are historical review notes. Recheck them against current code and tests before marking them unresolved defects or closing them.

## 7. Refresh protocol

For each future baseline, record the new game-code SHA, date, changed systems, exact build/test commands and environments, result records, and a concise limitation statement. Keep old evidence immutable or clearly dated. Update current-state pages and roadmap statuses together so that implementation and documentation do not drift apart.

When a check is blocked, record the operation, observed failure, and what remains unknown. When a hypothesis is tested, link the result and remove only the uncertainty that result resolves. This keeps the roadmap useful as both a plan and a trustworthy record.

## 8. Bounded guarded draft experiment (18 November 2026)

The separate development branch `studio/guarded-draft-revisions` adds a raw-byte SHA-256 inspector and guarded *new sibling file* publication to the resource/station move preview. The source is re-read under a cooperative lock, the expected hash must still match, and a new destination is installed using a same-filesystem hard link from private staging. This is **not** in-place replacement, noncooperating-writer isolation, power-loss durability, full editor support, or a guarantee across every filesystem. The parent move PR #9 is itself still a draft.

The source file and test harness compiled with strict GCC C++20 settings on Linux in a local isolated workspace; NIST SHA-256 test vectors, create-only publication, existing-target rejection, stale source detection, lock rejection and input symlink rejection passed. The expanded CLI compiled and ran against **mocked gameplay validation and move APIs**, and its CMake command script passed against that mock. The local container could not resolve GitHub to check out the complete repository. Neither the actual game tests nor the full-game executable were run at this branch tip. See [bounded verification record](../06-development/GUARDED_DRAFT_VERIFICATION_2026-11-18.md). The experimental source must remain under review until those checks run.

## 9. Bounded in-memory placement history experiment (18 November 2026)

On the separate stacked `studio/placement-undo-redo` branch, `StarterWorldHistory` supports grouped reversible resource/workstation moves by durable ID. Undo and redo replay validated inverse/forward commands, reject unexpected canonical semantic revisions, preserve base terrain and avoid overwriting unrelated content. The history is process-local and writes neither snapshots nor player saves. The registered new regression suite was compiled and executed **only with reconstructed mock snapshot/runtime definitions**: 30 checks passed; full repository builds, real geometry/runtime tests and Windows remain unverified. Do not consider STUDIO-023 complete before integration and editor-session verification. [Evidence](../06-development/STUDIO_HISTORY_VERIFICATION_2026-11-18.md).

## Earlier build comparisons

These results were previously interleaved with current status. The [combined actions record](../06-development/PLAYER_ACTION_INTEGRATION_2026-11-20.md), [Windows follow-up](../06-development/WINDOWS_USABILITY_2026-11-20.md), [asset validation](../06-development/ASSET_RESOURCE_VALIDATION_2026-11-20.md) and [project review](../06-development/PROJECT_REVIEW_2026-11-20.md) provide the corresponding November evidence.

| Source/configuration | Executed result | Scope |
|---|---:|---|
| Integrated player actions, Windows Debug SDL | 124/124 CTest entries | 99 headless, 10 client, 15 graphics; dummy/software/audio; guarded packaging |
| Same integrated source, separate Windows SDL-free | 99/99 CTest entries | No SDL reference in its Ninja graph; full starter/safety/editor coverage |
| Same integrated source, Python 3.14.6 | 81 run: 79 pass, two skips | Symbolic links unavailable; mixed pose-count guards included |
| Earlier Windows usability source, Debug SDL configuration | 122/122 CTest entries | 98 headless, 10 client, 14 graphics; dummy/software/audio and private packaging checks |
| Same earlier usability source, separate Windows SDL-free build | 98/98 CTest entries | Core, replay, saves, recovery, publication and resource checks |
| Earlier usability Python 3.14.6 suite | 80 run: 78 pass, two skips | Symlink creation unavailable; no other skipped checks |
| Asset-validation source, Linux SDL configuration | 120/120 CTest entries | 98 headless, 9 client, 13 graphics; dummy video/software/audio and real private packaging checks |
| Same asset-validation source, Linux with client/graphics disabled | 98/98 CTest entries | SDL-free/zlib-linked core, starter replay, autosave, editor recovery, publication and asset checks |
| Asset-validation Python authoring/editor unit suite | 79/79 tests per interpreter | Python 3.12.14 and 3.13.5; includes 15 new resource cases; separate integration suites remain included in CTest totals |
| Earlier published source plus critical fixes, Windows SDL client configuration | 102/102 CTest entries | Includes 87 headless, 5 client and 10 graphics labels; SDL dummy/software presentation |
| Same source, separate Windows build with client and graphics disabled | 87/87 CTest entries | Confirms the changed core builds without SDL |
| Python editor unit tests | 42/42 tests | Run directly with Python 3.14.6 |
| Real executable-backed editor bridge | 12/12 cases | Included in the CTest bridge entry above, not 12 additional CTest entries |
| Local animation line after the same safety fixes | 101/101 CTest entries | Different source snapshot; does not establish combined Mining/melee acceptance |

The November Windows follow-up uses UCRT64 GCC 16.1.0, CMake 4.4.3, Ninja 1.13.2, SDL 3.4.12, zlib 1.3.2 and Python 3.14.6. The preceding Linux asset-validation line used GCC 14.2.0, CMake 4.4.5, SDL 3.4.12, zlib 1.3.1 and Python 3.12.14. Its published source blobs match the tested files. Earlier Windows review results use UCRT64 GCC 16.1.0/CMake 4.4.3 and their own recorded source. The integrated sound plumbing passes Windows automated checks; physical-device audible quality remains unaccepted, and no uncoached human/full visible starter playthrough is claimed.
