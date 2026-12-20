# Testing, validation and evidence

**11 December 2026** · [Current Windows configurations](../01-current-state/CURRENT_STATUS.md#executed-checks) · [Earlier build comparisons](../01-current-state/EVIDENCE_LEDGER.md#earlier-build-comparisons)

[Launcher and starter checks](./RIVER_CROSSING_LAUNCHER_2026-12-11.md#verification) cover menu controls, stale selections, independent quest counters, tool protection and loot capacity. Run both configurations again before packaging the candidate.

[December save checks](./PLAYER_SAVE_SAFETY_2026-12-11.md#windows-verification) cover local ownership, interrupted transactions, explicit recovery and retained files. The [playtest checklist](playtest-research-2026-12-10/validation.md) also covers inventory, input and player acceptance. The [original Linux asset checks](ASSET_RESOURCE_VALIDATION_2026-11-20.md) remain dated to their build.

Select an actual installed interpreter with `-DPython3_EXECUTABLE=...` when needed. Windows Store shortcuts were inaccessible during this review; the executable enabled a previously omitted bridge entry. Confirm `ctest -N` contains `StarterWorldVisualBridgeIntegration`, and run `python -m unittest discover -s tests -p "test_*.py"` separately. A configuration omitting Python does not establish a full editor pass.

## 1. Recorded baseline/export counts and executed results

The original engine baseline registers 70 headless, 7 graphics and 4 client executables: 81 total. All 81 passed in a fresh local Linux run at documentation merge `c697386382845f17ce02027e6bade24591a9eb36`, with SDL’s dummy display driver. This is independent of the older PR report.

At the exporter milestone, with `GAMEENGINE_BUILD_CONTENT_TOOLS=ON`, the exporter added one C++ snapshot test and one CMake CLI integration test: **72 headless + 7 graphics + 4 client = 83 CTest entries**. Both changed configurations passed: 72/72 headless and 83/83 in the SDL client build, with no failures or skips. Later parser/runtime additions change the registrations; use `ctest -N` on the current build for its actual test list. See [current CMake](../../../CMakeLists.txt) and the [machine-readable results](verification/2026-11-18/results.json).

Local Linux success does not establish a Windows result. Platform claims must match the configurations actually exercised.

### Historical runtime-input verification

Use `ctest --test-dir build-headless --output-on-failure -R 'StarterWorld|GameLaunchOptions'` for the relevant current entries. The suites cover bounded parsing, runtime input/file rejection, compiled-versus-imported World parity, edited geography and selected positions, launch/save defaults and aliases, and the actual validation executable. See [Starter-world import](../04-studio/STARTER_WORLD_IMPORT.md) for the commands, source links and supported contract. The executed runtime-import counts are **77/77 headless** and **89/89 Linux SDL** (77 headless, 5 client, 7 graphics), with **2/2 selected runtime/launch tests** in the content-tools-disabled build. A real edited-world process also passed a bounded dummy-video startup/shutdown smoke. See the [runtime verification record](RUNTIME_IMPORT_VERIFICATION_2026-11-18.md).

## 2. Existing verification layers

| Layer | Current examples | What it tells us |
|---|---|---|
| Headless unit/system tests | Combat formulas, inventory transactions, save codec/store, movement, quests, commands and scheduling | Behaviour exercised without SDL graphics |
| Headless integration tests | World/player persistence, quest/world interactions, gathering, crafting and shops | Interactions across authoritative systems |
| Client tests | Engine persistence, dialogue, shop and crafting integration | Selected application/input/presentation integration |
| Graphics tests | Camera, combat feedback, quest and crafting presentation | Selected rendering/presentation behaviour |
| Startup content validation | Compiled catalogue validation before running the engine | Invalid supported content is rejected at startup |
| Manual playtests | Actual navigation, comprehension and gameplay observations | Experience not demonstrated by automated assertions |

These categories describe existing registrations and entry points, not proof that each feature is fully covered. Inspect individual assertions when deciding which risk a test protects. [Sources: CMakeLists.txt](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/CMakeLists.txt), [main.cpp](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/main.cpp).

## 3. Commands for the current build

Configure the intended environment using [Getting started](GETTING_STARTED.md). Then use the following commands from the repository root:

```bash
ctest --test-dir build-headless -N
ctest --test-dir build-headless --output-on-failure
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ctest --test-dir build-client --output-on-failure
python -m unittest discover -s tests -p "test_*.py"
python tools/check_documentation.py
```

These commands use Bash or MSYS2 Bash and an installed Python 3 interpreter. `-N` lists configured tests without running them. To restrict CTest to one group, append `-L headless`, `-L client` or `-L graphics`. The complete client build already includes headless checks. List separate configurations individually. Dummy drivers cannot establish visible or audible quality.

Preserve the test command’s exit status when piping output to a log. In Bash, use `set -o pipefail` or inspect `PIPESTATUS[0]` after `tee` so logging does not hide a failing `ctest` command.

### Pinned local integration review — 13 December 2026

Part of [#52](https://github.com/Adzffs/GameEngine/issues/52), roadmap order 1 (QA-002 / REL-002), then orders 2–3. Master was still `756d207d2715360289841c0b59c1b92e35f62670`. Nine open PRs were inspected: #50 plus eight children, all based on the same workshop commit, with pairwise-disjoint changed paths among the children. The two standalone issues (#52 and #53) remain open. Clean path lists and GitHub mergeability are not evidence of compatible behaviour.

Instead of adding another runtime candidate, [the local review preparer](../../../tools/prepare_integration.py) builds a detached worktree from exact reviewed commits using Git's real three-way merge. It needs Git 2.38+ (SHA-1 repository) and Python 3.9+. It does not fetch, push, change CI, merge a branch ref or edit the active checkout/index. It writes local merge objects and worktree metadata; conflicts stop before checkout creation. Use a trusted local repository and a new destination outside its checkout. A checkout failure may leave worktree metadata; inspect `git worktree list` before any cleanup. Never remove an existing dirty worktree by force.

From a checkout of the tooling branch, fetch the relevant PR objects (network needed), then prepare the separate review directory. These are the exact heads inspected on 13 December, not moving branch names. If a PR has advanced and a pinned object is missing, stop and re-review the changed heads instead of substituting the latest.

```bash
git fetch origin refs/pull/50/head refs/pull/58/head refs/pull/57/head refs/pull/55/head refs/pull/59/head refs/pull/60/head refs/pull/54/head refs/pull/56/head
python tools/prepare_integration.py . ../embervale-combined-review \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  317349a72bdf1da3b5e5c5ff9cc5110d35096c78 \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  22c6fd9e6a738ce2cc75f586c86b73c6cb98a00a \
  ce8d3743fe51910819c40cf9c805102817db1a04 \
  3c675b6f18ca0a0ea3a63d1a1013ee39b1c7d0e1
```

Order: #50 launcher foundation; #58 appearance regression; #57 asset packaging; #55 guidance; #59 quest and save migration; #60 death/tool safety; #54 HUD/draft controls; #56 combat evidence tooling. Burger's #51 worldbuilding proposal is deliberately excluded because it is non-canon and not needed for runtime acceptance. #53/C1 remains unimplemented. This sequence is a local review decision, not merge approval. The script and its tests are not included in the resulting runtime worktree unless explicitly supplied as another reviewed pin.

Keep the printed JSON receipt with the build logs: it identifies the original base, ordered children, combined commit and tree. Commit IDs can vary with local timestamps; the tree ID identifies the merged source. The receipt is not a build attestation. In the review directory, configure clean headless and SDL builds using [Getting started](GETTING_STARTED.md), list and run all registered tests, run Python discovery and the documentation check, then package into a new path. Verify the normal and temporary launchers, appearance reload and recovery-copy flow with disposable profiles. Only then replay the short and prepared starter routes, including full inventory, alternate quest rewards, migrated saves, death/pile expiry and lost tools. Do not use the developer's save. Record actual test counts, failures and skips; keep the separate manual GPU/audio and uncoached acceptance gates open until observed. Remove the temporary worktree using `git worktree remove ../embervale-combined-review` only when it is clean and evidence has been retained elsewhere.

**Executed tooling evidence:** Python 3.13.5 / Git 2.47.3 on Linux, seven tests passed with no skips (`python -m unittest discover -s tests -p "test_prepare_integration.py" -v`). Disposable repositories exercised two disjoint siblings and ancestor preservation with a dirty original checkout, conflict refusal, an existing destination, missing/symbolic pins, wrong ancestry, duplicate/nested destination and a directory alias into the source. Executed blobs: script `9c7f38c4ab09350455a02d9a60c000c58611685e`; tests `97d2ea238221659efc2e7d604c4249d9deac71a3`. Actual Embervale checkout still fails DNS resolution here; the real stack, Windows worktree, full C++ build, packaging and gameplay were not executed. No roadmap completion is claimed.


**22:00 follow-up, 13 December:** Rechecked master at `756d207d2715360289841c0b59c1b92e35f62670`, #50 at the unchanged workshop pin, all ten open PRs (including this one), both roadmap versions and #52/#53. All nine child PRs still have disjoint changed paths; all reported mergeable individually. The seven runtime/research child pins above are unchanged. #51 remains a separate proposed-worldbuilding review; no canonical or runtime changes.

A pinned commit ID alone did not guarantee reviewed contents: Git's [replacement refs](https://git-scm.com/docs/git-replace) can substitute commits or blobs while keeping the requested ID in the receipt. Reproduced both cases with the previous exact script: receipt reported the reviewed pin but the detached worktree contained substituted text. A legacy graft file can likewise alter ancestry. The preparer now refuses repositories containing replacement refs or a legacy graft file, and invokes Git with `--no-replace-objects`. This is intentionally conservative even for unrelated replacements, because subsequent ordinary Git commands in the worktree should see the same objects. No refs or grafts are removed by the tool; use a clean review clone. This is not a sandbox for an untrusted repository or a guarantee against concurrent changes to local Git metadata, hooks, filters or configuration.

**Executed:** original seven tests passed; three new regression cases failed on the old script (commit replacement, blob replacement and explicit graft refusal). All ten passed with no skips after the fix on Linux, Git 2.47.3 / Python 3.13.5, using the same command above. New tested blobs: script `d7812e7962331e59fde68b6e5a27072714b3a900`; tests `3c7bf8845f63b9ed055e40ed8e9077662a15332e`. `git ls-remote https://github.com/Adzffs/GameEngine.git HEAD` again failed DNS resolution; no actual combined build, Windows or gameplay evidence added. Roadmap order 1 remains open. Next: prepare the actual pinned candidate in a network-capable clean clone and run the existing gates before expansion.


### Updated combined-source checkpoint — 14 December 2026

Roadmap order 1 / #52 remains the priority. Master is still `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed 11 open PRs and issues #52/#53. #51 is Burger's separate non-canon proposal; #61 is the review tooling, not runtime. All eight selected children report mergeable individually against the unchanged #50 head. The previous commands omit new engine PR #62 and are historical only.

Independently enumerated the complete Git trees at the exact commit pins using GitHub's Git data API (no truncated results), compared leaf path, mode, type and object SHA against the #50 base, and rejected duplicate changed paths and file/directory collisions. Applied the 41 disjoint leaf changes to the actual base tree `2dbea52f494df12080cd8b6aac139346ea9544c5` through the tree API. Read back the resulting tree and compared all 1,209 leaf entries to the expected union (base: 1,200); all matched. Expected combined tree: `474bc64b35f3f28ef240faf0ff8263e526dc05fb`. This is an unreferenced Git object, not a published branch or a real three-way merge; it may be garbage collected. The pins suffice to reproduce the local tree. The independent expected-tree check detects divergence from that union, not behavioural compatibility.

From a checkout of #61, use the updated pins and mandatory expected-tree check for this review candidate:

```bash
git fetch origin refs/pull/50/head refs/pull/58/head refs/pull/57/head refs/pull/55/head refs/pull/59/head refs/pull/60/head refs/pull/54/head refs/pull/56/head refs/pull/62/head
python tools/prepare_integration.py . ../embervale-combined-review \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  317349a72bdf1da3b5e5c5ff9cc5110d35096c78 \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  22c6fd9e6a738ce2cc75f586c86b73c6cb98a00a \
  ce8d3743fe51910819c40cf9c805102817db1a04 \
  3c675b6f18ca0a0ea3a63d1a1013ee39b1c7d0e1 \
  dde9528884d5b0a1013dcea31d45c50017394280 \
  --expected-tree 474bc64b35f3f28ef240faf0ff8263e526dc05fb
```

The optional `--expected-tree` CLI argument preserves existing callers and refuses a mismatched or malformed reviewed tree before creating a worktree. Local merge objects may still be written. Four new isolated Git fixture tests passed: independent expected-tree match, mismatch with unchanged source refs and absent destination, malformed ID, and CLI receipt. Command: `python -m unittest discover -s tests -p "test_tree_check.py" -v`. Tested blobs: script `50ac5d9ed060fc36fa8e9d390bd3b994087e98f5`, tests `8480e51d04a4b768ebd17bc0196dd12bdd8349f2`. The ten earlier tests were not rerun in this session. Direct GitHub DNS remains unavailable; no actual game merge-tree invocation, CMake build, Windows launch, saves or gameplay verified.

Next: execute the real pinned merge and existing acceptance matrix in a network-capable clean checkout, including #62's new CTest targets. A mismatch must halt the candidate rather than replace the expected ID without review. Emergency tool loaners and C1 remain outstanding; no task status or CI changes.

### Single-checkout review snapshot — 14 December 2026 (through #64)

Roadmap order 1 / [#52](https://github.com/Adzffs/GameEngine/issues/52) remains open. Master remains `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed both roadmap versions, all 13 open PRs and both issues; all PRs reported individually mergeable at inspection. The 12 siblings of #50 have no overlapping changed leaf paths. #51 (Burger's proposed lore) and #61 (this review tooling) are excluded. C1/#53 and emergency loaners remain outstanding.

**A single immutable source snapshot is now available for build verification**, rather than requiring each reviewer to fetch and merge ten separate heads. [Review branch](https://github.com/Adzffs/GameEngine/tree/review/river-crossing-combined-2026-12-14) · [Exact snapshot commit](https://github.com/Adzffs/GameEngine/commit/4a35ed10e06e1fa2dc93a7b7e090e665bfc77ce0). This is a synthetic source-tree union with #50 as its sole parent, not a real Git merge, a release or a substitute for individual PR review. **Do not merge this snapshot branch.** It exists solely to make the combined source accessible for disposable builds. The underlying contributor refs and master were not changed.

Compared complete non-truncated recursive trees of #50 and each of the 12 siblings, including paths, modes, object types and SHAs. The selected ten children contribute 48 distinct changed leaves; the result has 1,211 leaves (base 1,200). No overlapping changes or file/directory collisions were found. Created the combined tree using the Git data API; read it back independently and compared all 1,211 entries with the expected union, with zero mismatches. Confirmed the published branch resolves to the snapshot commit, whose tree is `43b3d300cb7f1d846cf3c52633d1a7a282c4585a`. This verifies source composition only, not compilability or equivalence to a native Git merge.

Use the following from a directory outside existing checkouts (requires a network-capable machine, Git and the prerequisites in [Getting started](GETTING_STARTED.md)). Stop on any failed command; do not point the game at an existing player save.

```bash
git clone --branch review/river-crossing-combined-2026-12-14 --single-branch https://github.com/Adzffs/GameEngine.git embervale-review-2026-12-14
cd embervale-review-2026-12-14
git checkout --detach 4a35ed10e06e1fa2dc93a7b7e090e665bfc77ce0
git rev-parse HEAD
git rev-parse HEAD^{tree}
git status --short
```

Verify the exact commit and tree above and an empty status. Run the clean headless configuration and Windows SDL configuration from Getting started, then Python discovery and documentation checks as in section 3. Record all counts and logs against this commit; explicitly include the additional #62 numerical limits targets, #63 inventory and #64 audio regressions. The ordinary developer and packaged launchers, fresh slots, recovery copy and both starter routes require separate acceptance. Use disposable profiles and fresh build/package directories. Physical audio, graphics and uncoached pacing remain manual gates.

For a reviewer who wants a genuine local merge instead, the existing preparer can independently check the same expected tree. From #61's checkout:

```bash
git fetch origin refs/pull/50/head refs/pull/58/head refs/pull/57/head refs/pull/55/head refs/pull/59/head refs/pull/60/head refs/pull/54/head refs/pull/56/head refs/pull/62/head refs/pull/63/head refs/pull/64/head
python tools/prepare_integration.py . ../embervale-combined-review-through-64 \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  317349a72bdf1da3b5e5c5ff9cc5110d35096c78 \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  22c6fd9e6a738ce2cc75f586c86b73c6cb98a00a \
  ce8d3743fe51910819c40cf9c805102817db1a04 \
  3c675b6f18ca0a0ea3a63d1a1013ee39b1c7d0e1 \
  dde9528884d5b0a1013dcea31d45c50017394280 \
  b3b17b8cf130c453dcebd210aa0fe37b804b5a00 \
  9e6c026d3907415a9851f2dbccd57c49b340807e \
  --expected-tree 43b3d300cb7f1d846cf3c52633d1a7a282c4585a
```

A native merge mismatch is a review failure; do not bypass the expected tree or silently substitute moving refs. The earlier through-#62 checkpoint is historical. This snapshot does not advance automatically with PR heads; a new candidate must be independently reviewed and identified.

**Executed evidence:** repository/tree/branch reads and exact leaf comparison above. Native `git ls-remote https://github.com/Adzffs/GameEngine.git HEAD` again failed DNS. No actual snapshot checkout, CMake compilation, CTest execution, Windows ZIP, physical audio or gameplay observed in this session. No CI settings or roadmap statuses changed. Next: verify the single pinned source candidate and fix any concrete integration failures before opening unrelated feature PRs.


### Documentation navigation correction — 14 December 2026

The previous combined snapshot added three new verification reports without links to them in any of its changed Markdown pages. The handbook checker requires each scanned Markdown page to be reachable from README; the isolated PR test evidence is not a full documentation pass. To make these reports discoverable without editing the shared handbook index (which Burger's #51 also changes), updated three distinct existing pages in their respective PRs:

| PR | Maintained entry point | New exact head |
|---|---|---|
| #62 | Architecture → progression integer limits | `51f8df44050d099aa1b8158bccc3d1d7fa25d33d` |
| #63 | Content model → inventory stack alias safety | `e79b8065438286c3ca76d96b2c5f5ebc241ac17c` |
| #64 | Art and audio → audio feedback identity | `a406722b30aabcb839447fce3f51280beffef91c` |

Each comparison to the previous child head contains exactly one Markdown file change. The old combined candidate remains available by its immutable SHA; the review branch now fast-forwards to [the documentation-corrected snapshot](https://github.com/Adzffs/GameEngine/commit/d6e816f1ea97852685b6c4d1640f7493aa567609), tree `7ea8b334aefb0ca009eaee53d38a94fee6d5d70a`. The old pins and tree describe the historical snapshot only. For the current single-checkout candidate, use the same clone command above and then `git checkout --detach d6e816f1ea97852685b6c4d1640f7493aa567609`; verify HEAD and `git rev-parse HEAD^{tree}` against the updated values. For a native merge, use this exact command from the #61 checkout (fetch the same PR refs as above first):

```bash
python tools/prepare_integration.py . ../embervale-combined-review-doclinks \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  317349a72bdf1da3b5e5c5ff9cc5110d35096c78 \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  22c6fd9e6a738ce2cc75f586c86b73c6cb98a00a \
  ce8d3743fe51910819c40cf9c805102817db1a04 \
  3c675b6f18ca0a0ea3a63d1a1013ee39b1c7d0e1 \
  51f8df44050d099aa1b8158bccc3d1d7fa25d33d \
  e79b8065438286c3ca76d96b2c5f5ebc241ac17c \
  a406722b30aabcb839447fce3f51280beffef91c \
  --expected-tree 7ea8b334aefb0ca009eaee53d38a94fee6d5d70a
```

 The updated synthetic commit has the previous snapshot as parent, not real sibling merge ancestry. Do not merge the review branch.

Verified all 1,211 leaves by comparing the old tree plus precisely the three replacement Markdown blobs with the published tree; the comparison has exactly three Markdown paths and zero source/test/build changes. Verified each complete navigation route from root README to handbook index to maintained page to new report against the pinned GitHub files. All three report destinations exist. This is a targeted navigation check, not execution of the full documentation checker or CMake/CTest. Native GitHub checkout and source ZIP retrieval failed in this environment; no runtime evidence or milestone status changed. Master remains unchanged and #51 is untouched. The next priority remains the full clean headless/SDL build, documentation checker and starter replay rather than another speculative runtime fix.



### Repeatable headless acceptance runner — 14 December 2026

Roadmap order 1 / #52 (QA-001, QA-002, REL-002) remains open. Rechecked master at `756d207d2715360289841c0b59c1b92e35f62670`, its roadmap and current status, #50's revised work order/backlog, all 13 open PR path lists and both outstanding issues. Burger's five-path worldbuilding proposal (#51) remains separate and non-canon. No runtime changes or new PRs were needed for this step.

The [local acceptance runner](../../../tools/run_headless_review.py) is on #61, not in the synthetic runtime review snapshot. It turns the repeated headless instructions into one command with an explicit source identity and a fresh evidence directory. From the tooling checkout, after cloning and detaching the separate runtime checkout at the current reviewed snapshot, run (paths below are examples; choose a new sibling directory for evidence):

```bash
python tools/run_headless_review.py ../embervale-review-2026-12-14 ../embervale-headless-evidence d6e816f1ea97852685b6c4d1640f7493aa567609 7ea8b334aefb0ca009eaee53d38a94fee6d5d70a --jobs 2
```

Use a trusted, disposable clean checkout and the installed compiler, zlib, Git, CMake and Python prerequisites. The runner uses the selected CMake environment/default generator, Debug configuration and explicit Python interpreter; SDL client and graphics are disabled, content tools and tests enabled. It refuses a wrong commit/tree, dirty checkout, replace refs/grafts, an existing evidence directory or one inside the source. No source checkout is created or switched, no ref is pushed, no CI setting is changed. It keeps configure/build/tool-version logs and the CTest JSON inventory, requires 15 named headless registrations (including the starter replay, Python bridge, save safety and newer numerical/inventory/audio checks), then runs the whole headless label, Python unittest discovery and the actual documentation checker. Test-command failures do not conceal the remaining independent checks. Setup/build/inventory failures stop dependent work. Receipt records exit codes, paths, commands, registration count and missing names; a nonzero exit indicates failure. The source is checked again before success is recorded.

The receipt's `commands_passed` status means those commands returned zero, not that every possible test ran or every gate passed. Inspect the logs for skips, actual execution counts, compiler/toolchain details and errors, including Python discovery counts; this runner does not adjudicate skip/disabled-test policy. It does not sandbox a hostile checkout, prove ignored/untracked-generated input integrity or protect against concurrent source mutation. Paths in local logs can identify the machine; sanitize before sharing. Windows SDL, package verification, real audio/GPU and uncoached gameplay remain separate gates. Do not merge the synthetic review branch.

**Executed tooling evidence:** Linux, Git 2.47.3, CMake/CTest 3.31.6, Python 3.13.5. `python -m unittest discover -s tests -p 'test_run_headless_review.py' -v`: 5/5 passed, no skips. Real disposable Git/CMake fixture repositories exercised successful orchestration, missing registration refusal, a failing CTest while retaining Python/docs outcomes, dirty/wrong-pin refusal and existing-output preservation. The fixture tests are not Embervale gameplay tests. Tested/published blobs: runner `42023f6ab05ff9b13cad5899f672e370553b3a9b`, fixture suite `3bd0e4c98b95b305220683f01ce4c3bc79ca12da`. Native GitHub checkout still fails DNS in this environment. No actual combined game compilation or regression execution was possible; no roadmap status changed. Next: run this command against the exact reviewed candidate on a network-capable machine, inspect the receipt/logs, then resolve actual failures before new feature work.

### Headless execution evidence correction — 14 December 2026

Roadmap order 1 / #52 (QA-001, QA-002, REL-002) remains open. The previous runner's exit-code-only policy is superseded: CTest can return zero with disabled and skipped tests, even when a required registration exists. Reproduced both false passes in disposable CMake projects using the previous exact runner. The combined snapshot's CMake source contains all 15 required names; this static check does not establish their registration or execution in a configured game build.

The same runner command above now requires CTest 3.21 or newer (for [JUnit output](https://cmake.org/cmake/help/v3.21/manual/ctest.1.html#cmdoption-ctest-output-junit)); this is a review-tool prerequisite, not a change to the engine's CMake minimum. It retains `ctest.junit.xml`, requires exactly one result per inventoried headless test, rejects missing/duplicate/unexpected results and treats every non-run, failed, skipped or disabled case as nonpassing. The receipt records `ctest_reported`, `ctest_passed` and `ctest_nonpassing`. Even when CTest returns zero, a nonpassing case makes the review fail. Python and documentation checks still run independently after CTest; Python unittest skip/zero-discovery assessment remains manual. No release approval is implied.

**Executed:** Git 2.47.3, CMake/CTest 3.31.6 and Python 3.13.5 on Linux. The two new disabled/skip fixtures failed against the previous exact runner (five existing tests passed). The corrected suite passed 8/8, with no skips, including incomplete/duplicate JUnit rejection. Tested source blobs: runner `dd7cf1f982e3754a9c004c48f5716444ff9dac39`, tests `c8def01684c4de948b13955e3326ace47d7b1d58`. The policy intentionally requires an explicit review of a skipped CTest rather than silently passing a release candidate. It is not an attestation that assertions ran inside each test executable.

Rechecked master, both roadmap versions, 13 open PRs and issues #52/#53; the three changed paths do not overlap the sibling PRs of #61 (the shared testing chapter is inherited from #50). Burger's #51 remains separate. Direct native checkout failed DNS again. No real game build, CTest execution, Windows package or player acceptance is established. No runtime snapshot or CI changes; next work is actual combined-build execution, then legacy missing-tool recovery (J2), and separately C1/#53.

### Death recovery refresh — 15 December 2026

The earlier death-recovery review snapshot was [`662c179c6eeefac8c34bb66edb79d8c64c535771`](https://github.com/Adzffs/GameEngine/commit/662c179c6eeefac8c34bb66edb79d8c64c535771), tree `de57cf32f324514c8ddad922d1df683f682826d6`. It supersedes the December 14 documentation-corrected snapshot for current acceptance. Master is still `756d207d2715360289841c0b59c1b92e35f62670`. All 13 open PRs (including Burger's separate #51 proposal) and issues #52/#53 were inspected; all PRs were reported mergeable before this update. No other runtime/evidence pin changed.

#60 advanced from `22c6fd9e6a738ce2cc75f586c86b73c6cb98a00a` to `56440f84ef82a322544bffacccf06aa783059172` in four commits. Exactly three existing paths changed: `src/World/World.cpp`, `tests/EntityDeathEventTests.cpp` and the starter combat recovery report. Before applying them, verified all three prior leaf identities (mode/type/blob) against the old combined snapshot; after applying, compared all 1,211 leaves against the expected map and verified the published branch ref. No overlap or additional changes. The review branch is a synthetic snapshot, not a merge candidate. Keep it separate from master.

From the #61 tooling checkout, use a fresh clean runtime checkout at the new exact commit:

```bash
python tools/run_headless_review.py ../embervale-review-2026-12-15 ../embervale-headless-evidence-2026-12-15 662c179c6eeefac8c34bb66edb79d8c64c535771 de57cf32f324514c8ddad922d1df683f682826d6 --jobs 2
```

For a genuine native merge, fetch the same PR refs as in the documentation-corrected command above; substitute only the #60 pin with `56440f84ef82a322544bffacccf06aa783059172`, use a new destination, and set `--expected-tree de57cf32f324514c8ddad922d1df683f682826d6`. Recheck the required headless registrations, especially EntityDeathEventTests, then exercise two successive deaths, capacity-bound retention, protected tools, save/reload and complete recovery in the actual world. The previous #60 isolated arithmetic evidence is not a production test result. J2 legacy no-tools recovery and C1 remain open; no roadmap status advanced. Native GitHub checkout still failed DNS on 15 December. No integrated compilation, CTest, Windows package or gameplay was performed for this refresh. No CI changes, no money spent.

### Current combined checkpoint — emergency tool preflight, 15 December 2026

The current immutable [review snapshot](https://github.com/Adzffs/GameEngine/commit/0179d72d2d73a389120b5bfdae7c13998fb09b46) has tree `e3500ad1688870cbc8e53272e6aa74f483d80243` and supersedes all earlier pins for current acceptance. The default branch remains `756d207d2715360289841c0b59c1b92e35f62670`; #50 is unchanged. #55 now includes oversized-pile guidance and alternate recoverable tool funding. #60 now includes partial legacy pile recovery and the read-only emergency tool ownership preflight. Re-enumerated complete non-truncated trees of #50 and the ten included children at the exact pins below, checking changed leaf identity (path/mode/type/SHA) and file/directory collisions. All 54 changed leaves were disjoint across the children; all 1,213 resulting leaves matched the readback tree. Nine paths changed since the prior synthetic snapshot (three #55 and six #60, including two new headers); the published review branch ref was read back at the new SHA. #51 (Burger's proposed non-canon worldbuilding) and #61 (review tools) remain excluded from runtime. This is a synthetic source-tree snapshot, not a native merge or release. Do not merge it.

For a clean single-checkout review, run from outside the tooling checkout:

```bash
git clone --branch review/river-crossing-combined-2026-12-14 --single-branch https://github.com/Adzffs/GameEngine.git embervale-review-preflight
git -C embervale-review-preflight checkout --detach 0179d72d2d73a389120b5bfdae7c13998fb09b46
```

From the #61 tooling checkout, run:

```bash
python tools/run_headless_review.py ../embervale-review-preflight ../embervale-headless-evidence-preflight 0179d72d2d73a389120b5bfdae7c13998fb09b46 e3500ad1688870cbc8e53272e6aa74f483d80243 --jobs 2
```

For a real local merge (from #61 tooling checkout in a clean clone):

```bash
git fetch origin refs/pull/50/head refs/pull/58/head refs/pull/57/head refs/pull/55/head refs/pull/59/head refs/pull/60/head refs/pull/54/head refs/pull/56/head refs/pull/62/head refs/pull/63/head refs/pull/64/head
python tools/prepare_integration.py . ../embervale-combined-review-preflight \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  3f6d347fe649eaa2c7e476c1ac021f81e70fb56e \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  0289a8fef39f785b2d2e77768c1a9b979fc68836 \
  ce8d3743fe51910819c40cf9c805102817db1a04 \
  3c675b6f18ca0a0ea3a63d1a1013ee39b1c7d0e1 \
  51f8df44050d099aa1b8158bccc3d1d7fa25d33d \
  e79b8065438286c3ca76d96b2c5f5ebc241ac17c \
  a406722b30aabcb839447fce3f51280beffef91c \
  --expected-tree e3500ad1688870cbc8e53272e6aa74f483d80243
```

Priority acceptance: run EntityDeathEventTests and StarterLessonSafetyTests on this exact candidate; reproduce partial claims and tool funding, compare preflight outcomes for live ownership, expired/foreign recovery and full bags, and exercise the normal starter route. The preflight is not an item grant or a client-visible recovery mechanic. J2 is open for exhausted saves, explicit Mara issuance, non-saleable definitions, funding, persistence and anti-duplication enforcement. C1/#53 and #52 remain open. Native GitHub checkout was retried and failed DNS; neither the real Git merge, combined build, production tests, Windows package nor gameplay has been executed here. Source-tree verification and the isolated #60 probe do not establish an accepted game. No CI changes or money spent.


### Current combined checkpoint — emergency loaner journey, 15 December 2026 (supersedes earlier pins)

The immutable [review snapshot](https://github.com/Adzffs/GameEngine/commit/124035c04a7aac07e5d8ae4ab64241074cc032c6) has tree `81b24ff43807a7cc8f34deabc37faec6307cffe8`. Master remains `756d207d2715360289841c0b59c1b92e35f62670`; #50 remains unchanged. #55 and #60 now supply the actual emergency loaner dialogue, item definitions, persistence tokens, funding checks and companion read-only guidance. All 13 open PRs, both outstanding issues and both roadmap versions were inspected. The full non-truncated tree readback matches the independently recomputed #50 plus ten child leaf union: 1,213 leaves, 68 disjoint changed paths relative to #50, 20 changed paths relative to the prior review snapshot (17 #60 and three #55). The review ref was read back at the new commit. No path intersections with the separate #51 lore proposal or #61 tooling. This is a synthetic snapshot, not a native merge; do not merge it.

Use a fresh runtime checkout (outside the #61 tooling checkout):

```bash
git clone --branch review/river-crossing-combined-2026-12-14 --single-branch https://github.com/Adzffs/GameEngine.git embervale-review-loaners
git -C embervale-review-loaners checkout --detach 124035c04a7aac07e5d8ae4ab64241074cc032c6
```

From the #61 tooling checkout:

```bash
python tools/run_headless_review.py ../embervale-review-loaners ../embervale-headless-evidence-loaners 124035c04a7aac07e5d8ae4ab64241074cc032c6 81b24ff43807a7cc8f34deabc37faec6307cffe8 --jobs 2
```

For a real local merge (from the #61 tooling checkout in a clean clone):

```bash
git fetch origin refs/pull/50/head refs/pull/58/head refs/pull/57/head refs/pull/55/head refs/pull/59/head refs/pull/60/head refs/pull/54/head refs/pull/56/head refs/pull/62/head refs/pull/63/head refs/pull/64/head
python tools/prepare_integration.py . ../embervale-combined-review-loaners \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  0c2c0c2fc54b76dc69acfe414c3c1c8401b672fd \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  97aeb31851f84d48248053eedc2d22ce31cad49d \
  ce8d3743fe51910819c40cf9c805102817db1a04 \
  3c675b6f18ca0a0ea3a63d1a1013ee39b1c7d0e1 \
  51f8df44050d099aa1b8158bccc3d1d7fa25d33d \
  e79b8065438286c3ca76d96b2c5f5ebc241ac17c \
  a406722b30aabcb839447fce3f51280beffef91c \
  --expected-tree 81b24ff43807a7cc8f34deabc37faec6307cffe8
```

Acceptance obligations (not executed): run the whole headless suite, including ContentValidationTests, DialogueDefinitionTests, DialogueChoiceTests, EntityDeathEventTests and StarterLessonSafetyTests. Then verify this joint journey using disposable character slots:

| Case | Expected observation |
|---|---|
| Both tools absent, no usable holdings/funds, two free slots | Mara offers the lost-tools topic; one axe and one pickaxe granted, no coins or XP. |
| Same state with one slot or none | One slot grants only the axe; full bag grants nothing; subsequent requests cannot duplicate an owned tool. |
| Usable item in own bank, equipment, crafting or live recovery | Existing recovery guidance remains usable; no emergency duplication. Foreign or expired holdings do not block a legitimate grant. |
| Sufficient recoverable funds or saleable holdings | Purchase/funding route, no free item. Sales remain voluntary; advisory guidance is not authoritative eligibility. |
| Loaner equipment usage | Level-one gathering works with six action ticks; Bronze visual alias matches the existing artwork; normal drops and XP rules unchanged. |
| Sale/drop, repeated death, recovery, expiry and reload | No resale or ground transfer; private recovery semantics preserved; no duplicate requests or item loss on save/reload; a legitimate expired/lost loaner can be replaced if all gates recur. |
| Existing saves and new loaner saves | Existing tokens retain their meaning; new tokens round-trip on this build. Do not downgrade a save containing loaner tokens. |
| Normal Woodcutting and Mining starter routes | No new dead ends, forced sales or inaccessible dialogue; record HUD fit, elapsed time and actual rewards. |

Use the [recovery authority evidence](STARTER_COMBAT_RECOVERY_2026-11-20.md) and [starter guidance evidence](playtest-research-2026-12-10/starter-journey.md) for isolated checks and design caveats. Native GitHub checkout retried and failed DNS on 15 December; no native merge, production compilation, test execution, Windows package or gameplay verified in this refresh. The earlier isolated probes are not integrated evidence. J2 / #52 remains open; C1 / #53 is next after recovery verification. No lore, CI or roadmap completion changes. No money spent.

### Previous combined checkpoint — Practice Mossling, 16 December 2026

The immutable [review snapshot](https://github.com/Adzffs/GameEngine/commit/e2f0cf8482105d01f7d0fb68263e1896e8735b44) has tree `372051cae0341502bfd2b4ecd4ff5f1660d66946`. Master remains `756d207d2715360289841c0b59c1b92e35f62670`. Inspected both roadmap versions, all 13 open PRs and both open standalone issues. The ten runtime/evidence siblings remain stacked on #50. #51 (Burger's proposed non-canon worldbuilding) and #61 tooling remain excluded from the runtime tree.

Reconstructed the complete tree from #50 and the ten pinned children. Five shared files required reconciliation; for each of the ten PR/file patches, validated every old/context line against the pinned #50 source and reconstructed the exact pinned child text before combining non-overlapping base-relative edit spans. No conflicting edit spans were found. Verified the full non-truncated tree readback against the expected leaf map (path, mode, type, SHA): 1,217 leaves; 93 changed paths against #50; 31 changed paths from the previous snapshot. Read back the updated review ref. This is a synthetic source snapshot, not a native merge, a tested build, or a merge candidate. Do not merge it.

| Shared path | PRs | Edit spans by PR (not tests) |
|---|---|---|
| `src/World/World.cpp` | #60, #56 | 12 + 14 |
| `src/Persistence/PlayerSaveTextCodec.cpp` | #59, #56 | 2 + 25 |
| `tests/PlayerSaveTextCodecTests.cpp` | #59, #56 | 1 + 9 |
| `src/Graphics/Graphics.cpp` | #54, #56 | 6 + 12 |
| `src/Tutorial/StarterJourney.cpp` | #55, #56 | 16 + 1 |

Fresh runtime checkout outside the #61 tooling checkout:

```bash
git clone --branch review/river-crossing-combined-2026-12-14 --single-branch https://github.com/Adzffs/GameEngine.git embervale-review-practice
git -C embervale-review-practice checkout --detach e2f0cf8482105d01f7d0fb68263e1896e8735b44
```

From #61 tooling checkout:

```bash
python tools/run_headless_review.py ../embervale-review-practice ../embervale-headless-evidence-practice e2f0cf8482105d01f7d0fb68263e1896e8735b44 372051cae0341502bfd2b4ecd4ff5f1660d66946 --jobs 2
```

For genuine local merge, use the earlier loaner command and replace only the #56 pin with `c96ceaf8f0f59df14a25dce2d79e3763930801d8`, use a fresh destination and set `--expected-tree 372051cae0341502bfd2b4ecd4ff5f1660d66946`. The native tool may report context conflicts even when the base-relative edit ranges are disjoint; do not override a failure or tree mismatch. Other nine child pins are unchanged from the loaner checkpoint above.

Acceptance gate (not executed):

- Run the complete headless suite; verify version 1–13 migration, version 14 round trips, stale quest unlock repair and emergency loaner item round trips together. Keep pre-upgrade backups; do not downgrade saves with new fields or tokens.
- Run both unboosted starter journey replays, explicitly target the owner-bound 10 HP Practice Mossling and check damage/XP, loot, checkpoint advancement and retirement. Exercise interruption, death, reload and owner removal, plus ordinary Mossling combat unchanged.
- Recheck all loaner recovery cases from the previous checkpoint, HUD/appearance suspension and quest guidance on the combined source. Practice encounter remains solo-only; no multiplayer visibility or disconnect acceptance.
- Build the SDL/Windows package, verify both launchers from fresh extraction, disposable profiles, readable practice marker, and physical-device audio. Record actual route timing and player confusion before changing pacing.

Native GitHub access was retried on 16 December with `git ls-remote` and failed DNS resolution. No native merge, combined compilation, production CTest, Windows package or gameplay was performed. Source equality and non-overlapping textual edits do not establish semantic compatibility. Roadmap order 1 (QA-002 / REL-002), J2, C1 / #53 and #52 remain open. Consolidation and actual execution take priority over new features. No CI changes, spending, canon or master changes.

### Review runner integrity — 16 December 2026

The pinned headless runner now requires `StarterTutorialCheckpointTests` (registered in the combined candidate CMakeLists.txt; contains owner lifecycle regressions from #56). This raises the minimum required inventory from 15 to 16 without replacing full headless discovery. The runner refuses ignored/untracked source files and assume-unchanged/skip-worktree index flags before and after its commands; ordinary `git status` alone misses those cases. Python subprocesses suppress bytecode generation to avoid introducing ignored caches. See [Git ls-files](https://git-scm.com/docs/git-ls-files) and [Git update-index](https://git-scm.com/docs/git-update-index). Use a fresh full checkout and an external evidence/build directory; do not delete existing saves or ignored files to satisfy the gate. The check is not a hermetic build or a defense against concurrent or deliberately concealed modifications.

Verified exact original runner/test blob IDs (`dd7cf1f982e3754a9c004c48f5716444ff9dac39`, `c8def01684c4de948b13955e3326ace47d7b1d58`). On Linux, Python 3.13.5, Git 2.47.3 and CMake/CTest 3.31.6, the extended disposable-repository suite failed against the old runner (four failures, one cascading existing-output error), then passed 12/12 with the fix, including both index flags and ignored files introduced by a subprocess. Command: `python -m unittest discover -s tests -p 'test_run_headless_review.py' -v`. New tested blobs: `71efd57210d262f9424053ad2a93a33e95c19702` and `6be1be2d78d16dacc46270678da9c4d54594711d`. These are tool fixtures, not Embervale runtime tests. Native GitHub DNS still prevents checkout; #52/#53 and QA-002/REL-002 stay open, combined runtime pin unchanged, #51 proposed lore untouched. Next: run the actual combined acceptance build; do not interpret a fixture pass as a playable build.


### Current combined checkpoint — partial encounter persistence regression, 16 December 2026 (supersedes earlier pins)

The [immutable review snapshot](https://github.com/Adzffs/GameEngine/commit/81650318a65ae10b92d58de0f25fe6a681ccb6dc) has tree `313821ba9aa6b4e6dd4781a9425eaff5b76beb22`. It changes only the WorldPlayerPersistenceTests fixture and its combat evidence document from the preceding Practice Mossling snapshot; all 1,217 leaf identities match the previous tree with those two replacements from #56. No production source, asset or save-format change.

From a clean separate runtime checkout of `review/river-crossing-combined-2026-12-14`:

```sh
git -C embervale-review-partial checkout --detach 81650318a65ae10b92d58de0f25fe6a681ccb6dc
```

From the #61 tooling checkout (use a fresh external evidence directory):

```sh
python tools/run_headless_review.py ../embervale-review-partial ../embervale-headless-evidence-partial 81650318a65ae10b92d58de0f25fe6a681ccb6dc 313821ba9aa6b4e6dd4781a9425eaff5b76beb22 --jobs 2
```

For the genuine local merge use the earlier loaner command with #56 replaced by `b739843f266494e12879c96dda725c2364a80b4f`, a fresh destination, and `--expected-tree 313821ba9aa6b4e6dd4781a9425eaff5b76beb22`. Other nine sibling heads and #50 remain unchanged; #51 is excluded. The synthetic branch is not a merge candidate.

The existing `WorldPlayerPersistenceTests` target is registered as headless in CMake. Its new fixture uses the real World save and load APIs, checks a one-HP remaining budget, a different owner/target identity, canonical bytes and absence of idle respawn duplication. The fixture seeds a matching damage commit; it does not measure combat RNG or XP. Run that test as part of the full headless inventory and retain the receipt. Native checkout still fails DNS; no production test was executed, and #52/#53 and QA-002/REL-002 remain open. The preceding isolated tooling results apply only to the unchanged runner, not this game fixture.


### 16 December — mandatory persistence acceptance inventory

The preceding runner could report `commands_passed` even if the new one-HP World/file-store regression was omitted from registration. Require the four existing headless targets `WorldPlayerPersistenceTests`, `WorldPlayerPersistenceLifecycleTests`, `PlayerSaveFileStoreTests` and `PlayerAutosaveTests` in addition to the previous 16. All four names were confirmed in the pinned runtime CMakeLists.txt. These are registration requirements, not replacement test implementations; continue running the entire headless inventory and checking JUnit results. [CTest reference](https://cmake.org/cmake/help/v3.22/manual/ctest.1.html) explains why discovery and execution are separate operations.

Verification: restored the exact previous runner/test blobs (71efd572 and 6be1be2) into a disposable local directory, added four missing-registration cases, and ran six missing-registration tests against the old runner: four new failures (each incorrectly returned commands_passed), two existing passes. With the corrected runner, all 16 isolated Python/Git/CMake fixture tests passed, no skips (Python 3.13.5, Git 2.47.3, CMake 3.31.6). Expected tested blobs: runner 038e5a5ccc5c24c3f90249d9920f2c0a91fa4578, tests 3bc49adc0e58347043699bc14bc39d269f8efba0. Reproduce from the tooling checkout with `python -B -m unittest discover -s tests -p "test_run_headless_review.py" -v`.

Reviewed master 756d207d, both roadmap work orders, all 13 open PRs, #52/#53 and the current combined runtime 81650318. No sibling changes overlap these paths beyond the #50 stacked documentation baseline. #51 remains proposed lore, excluded. Native GitHub DNS still fails; no production build, actual save/reload or gameplay result. Runtime/tree pins are unchanged. QA-002, REL-002 and C1 remain open; execute the pinned game checks before release or merge.

## 4. Studio coverage already present and still required

The [snapshot test](../../../tests/StarterWorldSnapshotTests.cpp) compares all 10,000 effective cells and collision results with a real World, checks ground under occupied tiles and staged actors, uses actual pathfinder endpoints, performs a furnace interaction, and verifies deterministic output and structural rejection. The [CLI test](../../../tests/StarterWorldExportCliTests.cmake) independently parses executable JSON, compares the reviewed fixture and exercises read-only invocation/argument behaviour.

The following table states continuing coverage obligations. Bounded input, canonical round-trip, registry binding, starter occupancy/access, selected spawn authority and imported-world compatibility now have focused tests; guarded draft/recovery and fixed publication now have executed cases. General authoring and broader platform acceptance remain separate.

| Contract | Meaningful test |
|---|---|
| Input bounds | Reject negative/zero/overflowing dimensions and oversized/deep input before unsafe allocation/indexing |
| Canonical codec | Parse/write/parse preserves semantics; normalisation is deterministic |
| Durable identity | Moving/renaming a placement preserves its ID; copying allocates a new ID |
| References | Unknown definitions/surfaces and duplicate IDs produce precise errors |
| Terrain/occupancy | Moving/deleting a resource restores exact underlying terrain and leaves no phantom blocker |
| Spawn authority | Selected catalogue governs allowed fields without bypassing capacity/lifecycle checks |
| Concurrent writes | Two writers from one base cannot silently overwrite each other; commit recheck catches a changed hash |
| Write interruption | Supported interruption points retain a recoverable draft or previous valid publication |
| Publication | A report for an old hash or incompatible validator cannot publish changed content |
| Undo/redo | Complete command groups restore identity, terrain and references; stale inverses conflict safely |
| Path scope | Traversal/symlink policy and output scope are enforced |
| CLI/GUI equivalence | Equivalent commands produce equivalent canonical content and diagnostics |

Negative tests should assert unchanged committed content and a useful diagnostic, not only that the process exits. Test the actual operation boundary; a unit test of a helper does not alone prove that every CLI entry point uses it correctly.

## 5. Semantic baseline comparisons

Exporter tests cover initial construction, first and subsequent player registration, and a representative action/tick sequence. Imported-world tests extend comparison to selected-content construction, preserved stages/identities, changed ground/coordinates and saved-player/recovery compatibility. Delayed NPC/monster creation makes a single startup snapshot insufficient.

Compare terrain, effective collision, durable placement identity, definition references, spawn population/lifecycle, important interactions and persistent state. Preserve creation order during initial migration where compatibility requires it. Keep temporary runtime IDs as a separate observation when relevant; do not define the entire golden master as “all integers match forever.”

The expected baseline must come from independently inspected existing behaviour. A test that computes both expected and actual values using the new adapter can reproduce the same bug twice. Updating a golden snapshot requires explaining the intended change, not merely accepting current output.

## 6. Reachability and gameplay checks

Use authoritative movement and interaction semantics. A target may be close in straight-line distance yet unreachable from the correct side. Validate legal approach tiles, diagonal corner restrictions, occupied footprints and any interaction-specific side/range rules. Flood-fill connectivity can help locate a problem but must not override the actual game's path/interaction result.

Test required paths from spawn to guide, bank, relevant workstation, quest target and region exits. Optional scenic space need not be reachable unless gameplay requires it. Add fixtures for a blocked spawn, a blocked saved position, an obstructed recovery pile and an NPC whose visible location is reachable but legal interaction approach is not.

Run an end-to-end scenario that gathers, processes or crafts, interacts with a named NPC, completes controlled combat/recovery and saves/reloads. Use a deliberately unboosted profile for starter pacing; current development XP settings are unsuitable evidence for a new player's first upgrade time. [Source: DevelopmentConfig.h](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Core/DevelopmentConfig.h).

## 7. Visual and performance verification

Test tile picking across camera pan, zoom, viewport edges and out-of-bounds pointer positions. A preview should record content hash, renderer/tool version and overlays. Pixel snapshots require a pinned rendering environment or documented tolerance; cross-backend pixel equality is not implied by deterministic content.

Measure parse, validation, world construction, pathfinding, tick/frame work, preview and asset memory separately. Start with the actual 100×100 region and measured larger fixtures when the feature requires them. Set budgets after recording hardware/build conditions. Do not claim an improvement from a single noisy run or introduce chunking without a demonstrated bottleneck.

## 8. Evidence record and stopping rule

Every test report should record commit, content hash where relevant, platform/tool versions, configuration, commands, discovered/executed counts, outcomes, logs and unresolved limitations. Use synthetic saves and scrub personal paths/data from public attachments.

For a small change, run the affected meaningful tests plus required project gates. Broaden testing when a concrete risk remains or a release gate requires it. Documentation fixes need structural/link/factual checks, not an invented game test result. Once the scoped change is adequately verified, update the evidence and continue delivery.


### 16 December — River Crossing static geography diagnostic

The [combined candidate](https://github.com/Adzffs/GameEngine/commit/81650318a65ae10b92d58de0f25fe6a681ccb6dc) contains the same authored and published River Crossing world blob, `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`. Added a read-only [geography diagnostic](../../../tools/audit_river_crossing_geography.js) to quantify approach distances and the new private encounter's placement envelope before altering terrain. This is a static design probe (not a replacement for the authoritative validator, CTest or gameplay replay). Run from the tooling checkout with Node.js:

```sh
node tools/audit_river_crossing_geography.js ../embervale-review-partial/content/worlds/river-crossing.blockout.json
```

Model: 100×100 flat ground, water/resource/station/wall cells blocked, south door open, eight-direction unit-cost steps with diagonal corner restrictions; cardinal-neighbour approach costs are conservative static estimates. Mirrors `Map::IsValidPosition`, `Tile::SetType`, `Building::IsWall`, `World::CreateResource/CreateStation`, `Pathfinder::FindPath` and `IntroductoryMosslingPlacement::Find`. It does not model NPC dynamic movement, action durations, partial-route fallback, combat, player intent, building art, or actual engine execution.

- 9,273 / 9,273 walkable cells connected to spawn; all 31 authored placements have four statically reachable cardinal neighbours.
- Practice anchor (27,68): 167 walkable owner cells inside the activation square, 25 walkable shared-creature wander cells. Across 4,150 distinct owner/shared position pairs (excluding overlap), all find a candidate in 2–6 cardinal steps (2: 2,650; 3: 850; 4: 350; 5: 200; 6: 100). This is conservative static occupancy, not a spawn or combat test.
- River probe at x=49: north opening y=29–31, south y=62–64. Block each opening independently, then both, in the analysis only.

| Target | Both open | North closed | South closed | Both closed |
|---|---:|---:|---:|---:|
| Mara | 8 | 8 | 8 | 8 |
| Bank | 27 | 27 | 27 | 27 |
| Furnace | 63 | 63 | 71 | unreachable |
| Crafting table | 67 | 67 | 76 | unreachable |
| Mossling | 39 | 39 | 39 | 39 |
| Aggressive creature | 78 | 78 | 100 | unreachable |

Distances are minimum steps from fresh spawn to a cardinal neighbour, not a complete journey or measured time. The south approach is strategically important; keep both crossings traversable through art and scenery changes. The first fight's geometry does not justify moving the habitat or increasing spawn radii. Prioritize visible north/south crossing cues, clear bank frontage and workshop yard legibility, then observe actual journey backtracking before relocating services. No map, runtime, lore, save or CI changes. Burger's #51 remains separate proposed lore.

Verification: ran the exact diagnostic function against the pinned authored JSON through a JavaScript runtime; seven explicit checks passed, including blocked-anchor negative case and unsupported schema rejection. Node CLI wrapper, full C++ pathfinder, actual combined compile and native gameplay remain unexecuted (native GitHub DNS failed again). The diagnostic is deliberately not an acceptance gate. #52/#53, QA-002/REL-002 and W1/W2 remain open. Next: obtain native combined build evidence and then compare actual starter journeys against these static measurements.


### Current combined checkpoint — sibling test compatibility, 16 December 2026 (supersedes earlier build pins)

The [review snapshot](https://github.com/Adzffs/GameEngine/commit/601e460de3139b3d9a678e2089771608c1d3ee72) has tree `518f4f128e0fda4091c2bdded779fa48b976f16f`. The three latest sibling fixes were missing from the prior snapshot: #56 disambiguates the placement Tile alias, #60 adds both loaner item tokens to the save-codec fixture, and #54 selects quest tabs using the current layout instead of obsolete dimensions. Apply their four unified-diff hunks to the prior combined snapshot (each original patch reproduced its exact sibling source and each context matched uniquely). Read back the shared save-codec fixture after publishing; verify all 1,217 leaf identities with exactly three test paths changed and the other 1,214 unchanged. No runtime, terrain, asset, or save-format change.

From a fresh separate runtime checkout, then from the #61 tooling checkout:

```sh
git clone --branch review/river-crossing-combined-2026-12-14 --single-branch https://github.com/Adzffs/GameEngine.git embervale-review-sibling-tests
git -C embervale-review-sibling-tests checkout --detach 601e460de3139b3d9a678e2089771608c1d3ee72
python tools/run_headless_review.py ../embervale-review-sibling-tests ../embervale-headless-evidence-sibling-tests 601e460de3139b3d9a678e2089771608c1d3ee72 518f4f128e0fda4091c2bdded779fa48b976f16f --jobs 2
```

For the genuine local merge, use the earlier loaner command with #56 `dcf2847c5c17b40b6e4e5e54597425a635018914`, #60 `8aa821fb0f926c5097052205ea2aa1384a531e92`, #54 `0e679c00bdd6959c72eadf18905e3fec20800aed`, a fresh destination and `--expected-tree 518f4f128e0fda4091c2bdded779fa48b976f16f`. All other sibling heads and #50 match that command. Do not merge the synthetic review branch.

Reviewed master 756d207d, both roadmap versions, all 13 open PRs, #52 and #53. #51 remains separate proposed lore. Native GitHub checkout retried and failed DNS; no native merge, game compilation, production regression execution or Windows/gameplay acceptance. The corrections are existing sibling work, not new feature implementations. QA-002, REL-002, C1 and W1/W2 remain open. Prioritize actual integrated compilation and both starter routes; avoid expanding the unverified runtime backlog. No CI changes.


### 17 December — isolated native progression verification

The current combined review pin remains [601e460](https://github.com/Adzffs/GameEngine/commit/601e460de3139b3d9a678e2089771608c1d3ee72), tree `518f4f128e0fda4091c2bdded779fa48b976f16f`. Native GitHub checkout again failed host resolution, but the repository API supplied the eight files necessary for two existing production regression fixtures. Reconstructed them in a disposable directory and checked every Git blob identity before the final successful executions. No game content, runtime code, test source or build configuration was modified on GitHub.

| File | Expected Git blob |
|---|---|
| `src/Combat/CombatStyle.h` | `52ac3fc8f63935dfb29089d0bbaaa579238f75f9` |
| `src/Stats/CombatRatings.h` | `59bd37f0e91d6a800b7cf0ded347a7c1d64993e2` |
| `src/Skills/Skill.cpp` | `e3719eb3305125efef260ea487b2ea2d61abca36` |
| `src/Skills/Skill.h` | `41756cc01d9e0d6443153ab0b7b30aac024d4bf2` |
| `src/Stats/HealthPool.cpp` | `30b4e9f748af1d3744564e02eb82127c1418c5ea` |
| `src/Stats/HealthPool.h` | `031f752577041e59be94c5492c833524734a1f10` |
| `tests/CombatStyleIntegerLimitsTests.cpp` | `1a8b2e3944688fa67c612e99b63fe2fd0d86dda3` |
| `tests/ProgressionIntegerLimitsTests.cpp` | `2ea0b96abbfec6eaf08590de589af9d06736362f` |

Linux, GCC 14.2.0, C++20, warnings as errors and fatal UndefinedBehaviorSanitizer. From the disposable source root (outputs outside it):

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/CombatStyleIntegerLimitsTests.cpp -o /tmp/embervale-style
/tmp/embervale-style
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/ProgressionIntegerLimitsTests.cpp src/Skills/Skill.cpp src/Stats/HealthPool.cpp -o /tmp/embervale-progression
/tmp/embervale-progression
```

Results: both executables exited 0, reporting **8,788 style scenarios** and **20 progression checks**. This exercises the real combined source for style saturation, unchanged maximum health, skill XP saturation, level boundaries, and health healing/damage limits without substituting gameplay implementations.

Negative controls: from #50 base `aad4cfaa9417199308292e3c44545c8e47769544`, reconstructed `Skill.cpp` (blob `1e0419d2f3262cd042a2371060483d7630cc5227`) and `HealthPool.cpp` (blob `65e88cd6d602196dc95649e7965e1fd15471ca40`), verified both hashes, and substituted each one independently in the progression compile (with `-Isrc/Skills` or `-Isrc/Stats` for the external file). The old XP implementation failed with signed integer overflow at 1 + INT_MAX; the old healing implementation failed at INT_MAX + 16. Both exited 1 under UBSan. These controls validate the regression's ability to detect the original defects, not the full old game.

Scope: two existing regression binaries compiled and executed independently, not CMake/CTest registration, not a full engine link, not the starter journey, not multiplayer or Windows acceptance. Do not count these as a successful headless acceptance receipt. The remaining required suites and native integration are still outstanding. Prioritize further dependency-closed native checks while checkout is blocked; retain the full pinned build as the acceptance gate.

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, thirteen open PRs and issues #52/#53. No sibling head changed since the latest combined checkpoint; #51 remains proposed lore and is excluded. QA-002, REL-002, GAME-004/005 and the combined acceptance gate remain open. This is verification evidence for existing #62 work, not new gameplay implementation. No CI changes.

### 17 December — isolated native stat and status-effect verification

Continued QA-002 / ENG-005 against the unchanged [combined runtime pin 601e460](https://github.com/Adzffs/GameEngine/commit/601e460de3139b3d9a678e2089771608c1d3ee72) (tree `518f4f128e0fda4091c2bdded779fa48b976f16f`). Native `git ls-remote` again failed DNS. Reconstructed the existing #62 production test and its dependency closure in a disposable Linux directory; all twelve source blobs matched the pinned repository before execution.

| File | Verified Git blob |
|---|---|
| `src/Stats/StatBlock.cpp` | `8d9ccb96a576e8972cce87d7048709e1506daf61` |
| `src/Stats/StatBlock.h` | `455ffc397a3b85a9c836d32ddabb40883c879da3` |
| `src/Stats/StatType.h` | `5540cdae51257dc4a26b9486db38c58dea7c0f78` |
| `src/StatusEffect/ActiveStatusEffect.h` | `45e661bf1f73c974cb56fb701fc9aced7e6f322d` |
| `src/StatusEffect/StatusEffectDefinition.h` | `e5cbcb08908f172b13126353cf4e59a58f843a45` |
| `src/StatusEffect/StatusEffectModifiers.h` | `ea24d98aea5a8f9b6f5a13a216a7becf1368383b` |
| `src/StatusEffect/StatusEffectType.h` | `f9f66db74c66f82c88c5a022baed27b44d15ee4f` |
| `src/StatusEffect/StatusEffectManager.cpp` | `91ad92c518d5ec0f57e6014764e661b12d313545` |
| `src/StatusEffect/StatusEffectManager.h` | `fec50c9c1f5371e927b0865c8664538b7b10ee7d` |
| `src/StatusEffect/StatusEffectValidation.cpp` | `6315cc8ea6bac7ebdcbc9dbd43c5e651445e95d4` |
| `src/StatusEffect/StatusEffectValidation.h` | `4ffd1ac8abc9c7fedb28240aa4b2851828309be2` |
| `tests/StatIntegerLimitsTests.cpp` | `6b5804f12fadbdc7fcf5473b95f6b6323dcc892e` |

GCC 14.2.0, C++20, warnings as errors, fatal UBSan ([GCC instrumentation reference](https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html)). From the disposable source root:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/StatIntegerLimitsTests.cpp src/Stats/StatBlock.cpp src/StatusEffect/StatusEffectManager.cpp src/StatusEffect/StatusEffectValidation.cpp -o /tmp/embervale-stat-checks
/tmp/embervale-stat-checks stats
/tmp/embervale-stat-checks effects
/tmp/embervale-stat-checks
```

All three executions exited zero: **149 stat assertions**, **6,750 effect assertions**, and **6,899 assertions in the combined invocation** (same checks, not additional coverage). Effect tests cover 125 value triples × six insertion orders, with wide sums, final saturation, refresh without duplication and expiry. No game implementations were substituted in the positive runs.

Negative controls against #50 `aad4cfaa9417199308292e3c44545c8e47769544`:
- Substitute the exact old StatBlock.cpp (verified blob `f0a6ccfea77ef8a727d62cc613f3ab266defe814`) in the same build and run stats only: fatal signed overflow at INT_MIN + INT_MIN, exit 1.
- Reconstruct the old manager source/header (verified blobs `2583494817e13576b21b24d1fefa69237f169e5b` and `6bdd020c6424fa84f74b4103d4f0f86e23ea5684`). A separate disposable common-API probe applies three different valid effect types with accuracy values INT_MAX, INT_MAX, -INT_MAX, in orders (a,b,c) and (a,c,b), and checks both combined accuracy results equal INT_MAX. The old manager returns 0 and INT_MAX (exit 1); the current manager returns INT_MAX and INT_MAX (exit 0). The probe is not a new committed test; the existing production fixture already tests all six orders. The old API lacks the wide getter, so the full current effect fixture was not run against the old manager.

Reviewed current master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions (section 16), all 13 open PRs and #52/#53. Sibling heads unchanged, including Burger's proposed lore #51 (`edb6d83`); excluded from runtime. This increment records actual component execution for #62 without changing its implementation or duplicating its fixtures. It does not prove Player-derived stats, world combat, equipment aggregation, inventory, persistence, full CMake/CTest registration or Windows acceptance. QA-002, REL-002, C1 and GAME-004/005 remain open. Next: dependency-closed equipment or inventory verification, then the full pinned acceptance run; no CI, canon, runtime, or roadmap gate changes.

### 17 December — isolated native inventory transaction verification

Continued roadmap order 1 / QA-002 and [#63](https://github.com/Adzffs/GameEngine/pull/63) using the unchanged combined runtime commit [601e460](https://github.com/Adzffs/GameEngine/commit/601e460de3139b3d9a678e2089771608c1d3ee72), tree `518f4f128e0fda4091c2bdded779fa48b976f16f`. Native GitHub checkout still failed DNS. Reconstructed the production InventoryStackOperationsTests dependency closure through the repository contents API in a disposable directory, then independently computed the Git SHA-1 blob identity of every file. All 19 matched the pinned source. No catalogue or gameplay implementations were substituted.

| File | Verified Git blob |
|---|---|
| `tests/InventoryStackOperationsTests.cpp` | `3385b89632c3d06b5eefe45ec3604bcb84da534a` |
| `tests/TestSupport.h` | `88deb89ef6d93620021578877653793f7b5aca9e` |
| `src/Inventory/InventoryStackOperations.cpp` | `b9daf546944cccd6731ca6152f3978cd49cf8a4b` |
| `src/Inventory/InventoryStackOperations.h` | `3c11a3eeaf9239ce0184378242d7a4beae65fff9` |
| `src/Inventory/InventorySlot.cpp` | `730679d5f0c56bd1825afd5440cf01aa5c589dc4` |
| `src/Inventory/InventorySlot.h` | `8aeb0a30f22ab032d909d2ca1d4d20eaa179e63b` |
| `src/Inventory/ItemType.h` | `c8d31a7aa86a7eef3168d9983cd945209af9239c` |
| `src/Item/ItemDatabase.cpp` | `f03cae0ccdb15ef90491f509aea0f09d2c9ee0ca` |
| `src/Item/ItemDatabase.h` | `662c349638e551f6910b5df50a22a67e8fd62bdf` |
| `src/Item/ItemDefinition.cpp` | `7f30f7e4986c7f011c89c28690b27acb085f71d4` |
| `src/Item/ItemDefinition.h` | `55162bb928305e91431ffe2ffd089842722be9d6` |
| `src/Item/ToolType.h` | `9d26c26825ec8caf845f655a20940ffbc40d0f07` |
| `src/Item/FoodDefinition.h` | `7846247f133a70e532c5bdfce71384cea9a0f801` |
| `src/Equipment/EquipmentSlotType.h` | `eac0bc61f11ecb3faa32f0a88c9bfa521b729006` |
| `src/Skills/SkillType.h` | `70e2e2c3f19673cd3773097c7db41ad10e719ab5` |
| `src/Stats/StatBlock.h` | `455ffc397a3b85a9c836d32ddabb40883c879da3` |
| `src/Stats/StatType.h` | `5540cdae51257dc4a26b9486db38c58dea7c0f78` |
| `src/Stats/StatBlock.cpp` | `8d9ccb96a576e8972cce87d7048709e1506daf61` |
| `src/Requirement/Requirement.h` | `37aeef140be4ede9a18cf8b526fb89077aab6db2` |

Linux GCC 14.2.0, C++20, warnings as errors, fatal UBSan. From the disposable source root:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/InventoryStackOperationsTests.cpp src/Inventory/InventoryStackOperations.cpp src/Inventory/InventorySlot.cpp src/Item/ItemDatabase.cpp src/Item/ItemDefinition.cpp src/Stats/StatBlock.cpp -o /tmp/embervale-inventory-check
/tmp/embervale-inventory-check
```

Result: exit 0, `[PASS] 2078 assertions`. Includes 1,000 seeded randomized cursor transactions (2,000 assertions: canonical state and conservation per operation), saturation, transfers, overlapping source/destination rejection, cursor alias rejection and valid adjacent subspans. This uses the actual catalogue, not the earlier isolated alias guard model.

Negative control: independently reconstruct the exact #50 implementation of InventoryStackOperations.cpp (baseline commit `aad4cfaa9417199308292e3c44545c8e47769544`, verified blob `492473a574a0e172d91b258c5cf11bf5b4841325`), substitute only that translation unit with `-Isrc/Inventory` added for its header, and repeat the current fixture. Exit 1, 21 of 2,078 assertions failed; some are cascading failures in shared fixture state, not 21 distinct defects. A fresh isolated probe with six empty slots, seven coins in slot 1 and `TryTransfer(all.first(3), 1, all.subspan(1, 3))` independently reproduced the defect: old implementation accepted the transaction and left 14 coins (exit 1); current implementation rejected it and preserved seven coins (exit 0). This directly verifies a duplication regression on real production operations. The existing production fixture already covers the same boundary, so no duplicate fixture or runtime change was introduced.

Reference: [std::span](https://en.cppreference.com/cpp/container/span) describes contiguous storage; the existing overlap guard compares actual slot addresses instead of using relational comparisons on unrelated arrays. The component checks establish item conservation for the exercised transaction paths, not all world/trade/network actions.

Reviewed default master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap work orders, all 13 open PRs and #52/#53. Runtime sibling heads match the current pins; Burger's #51 remains proposed lore and excluded. Recorded evidence on the existing dedicated #61 integration branch rather than duplicating #63. No full CMake/CTest registration, World/Player inventory integration, persistence, equipment aggregate, multiplayer, Windows or gameplay acceptance is established. QA-002, REL-002 and #52/#53 remain open. Next: isolated equipment aggregation or persistence where feasible; full pinned acceptance still required. No runtime, CI, canon or roadmap gate changes.

### 17 December — isolated native equipment aggregation verification

Continued roadmap order 1 / QA-002 and [#62](https://github.com/Adzffs/GameEngine/pull/62). The combined runtime branch still points to [601e460](https://github.com/Adzffs/GameEngine/commit/601e460de3139b3d9a678e2089771608c1d3ee72), tree `518f4f128e0fda4091c2bdded779fa48b976f16f`. Native GitHub checkout and direct API DNS failed again. Reconstructed the existing production EquipmentIntegerLimitsTests and its dependency closure through GitHub file reads in a disposable Linux directory; independently checked every Git blob hash before compilation.

| File | Verified Git blob |
|---|---|
| `src/Equipment/Equipment.cpp` | `ed9f8f651ecbe7c0b0806d1708193ea684bce2d3` |
| `src/Equipment/Equipment.h` | `65c6464e6e1ea51da6b71d40d8ecac5c69d83ae6` |
| `src/Equipment/EquipmentSlotType.h` | `eac0bc61f11ecb3faa32f0a88c9bfa521b729006` |
| `src/Inventory/ItemType.h` | `c8d31a7aa86a7eef3168d9983cd945209af9239c` |
| `src/Item/FoodDefinition.h` | `7846247f133a70e532c5bdfce71384cea9a0f801` |
| `src/Item/ItemDatabase.h` | `662c349638e551f6910b5df50a22a67e8fd62bdf` |
| `src/Item/ItemDefinition.cpp` | `7f30f7e4986c7f011c89c28690b27acb085f71d4` |
| `src/Item/ItemDefinition.h` | `55162bb928305e91431ffe2ffd089842722be9d6` |
| `src/Item/ToolType.h` | `9d26c26825ec8caf845f655a20940ffbc40d0f07` |
| `src/Requirement/Requirement.h` | `37aeef140be4ede9a18cf8b526fb89077aab6db2` |
| `src/Skills/SkillType.h` | `70e2e2c3f19673cd3773097c7db41ad10e719ab5` |
| `src/Stats/StatBlock.cpp` | `8d9ccb96a576e8972cce87d7048709e1506daf61` |
| `src/Stats/StatBlock.h` | `455ffc397a3b85a9c836d32ddabb40883c879da3` |
| `src/Stats/StatType.h` | `5540cdae51257dc4a26b9486db38c58dea7c0f78` |
| `tests/EquipmentIntegerLimitsTests.cpp` | `c550637e9650ad32f0c86e4c948cda025545dbdc` |

GCC 14.2.0, C++20, warnings as errors, fatal UBSan ([instrumentation reference](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html)). From the isolated source root:

```sh
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all -g -Isrc tests/EquipmentIntegerLimitsTests.cpp src/Equipment/Equipment.cpp src/Stats/StatBlock.cpp src/Item/ItemDefinition.cpp -o /tmp/embervale-equipment-check
/tmp/embervale-equipment-check
```

Exit 0: `7776 equipment configurations passed`. Exhausts six choices (empty or one of five synthetic items) for each of five slots; all four stat categories checked against wide reference sums and final clamped values. Production Equipment, StatBlock and ItemDefinition are linked; the original fixture intentionally substitutes only ItemDatabase::Get for extreme values, so this does not validate the authored item catalogue or Player equipment eligibility.

Negative control: reconstruct exact #50 Equipment.cpp and Equipment.h (baseline `aad4cfaa9417199308292e3c44545c8e47769544`, blobs `ee1b689d1ded81f8525f04fb780a8f0573b225b3` and `9be66bda3901d9025351138c28f8fae5e4bfebd7`). Keep current StatBlock and other dependencies to isolate aggregation rather than earlier addition overflow. Make a disposable copy of the fixture omitting only the line `Check(equipment.GetWideStatBonuses() == expected);` because the old header lacks this API. Compile using the same flags against current and historical equipment sources/headers (use matching include root). Current passes all 7,776 configurations; historical exits 1 with `Equipment aggregation mismatch`.

Separate common-API probe using the fixture's synthetic catalogue: equip three items into slots 0–2, using order (WOODEN_SHIELD, WOODEN_SHIELD, BRONZE_AXE) then (WOODEN_SHIELD, BRONZE_AXE, WOODEN_SHIELD), on fresh Equipment instances. Their synthetic accuracy bonuses are INT_MAX, INT_MAX and INT_MIN. Print GetTotalStatBonuses().Get(StatType::ATTACK_ACCURACY). Current returns 2147483646 in both orders; old returns -1 and 2147483646 despite current saturating StatBlock. This demonstrates premature intermediate clamping, not actual gameplay stat values or an additional runtime defect. The existing fixture covers this boundary; no duplicate fixture or change to production behavior needed.

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 13 open PRs and two open issues (#52/#53). Runtime sibling heads and combined pin unchanged, Burger's #51 `edb6d83` remains excluded and non-canon. Evidence recorded on existing #61 dedicated integration branch. No full CMake/CTest, Player derived-stat composition, equipment eligibility/unequip, save/reload, gameplay, Windows or multiplayer acceptance established. QA-002, REL-002 and #52/#53 remain open. Next: isolated native save codec/store verification where possible, then full pinned acceptance. No runtime, CI, canon or roadmap gate changes.

### Current combined checkpoint — complete v14 save-file regression, 17 December 2026 (supersedes earlier build pins)

Roadmap order 1 / QA-002, with #52 and #53 still open. The existing `PlayerSaveFileStoreTests::SameSave` helper compared position, health, skills, equipment and inventory but silently ignored quest records, bank, tutorial flags, combat style, recipe knowledge, recovery pile and v14 introductory encounter health. This is a **test coverage flaw**, not evidence that runtime persistence actually loses those fields.

[PR #56 test-only commit](https://github.com/Adzffs/GameEngine/commit/fde8741879932933284a9403d1c35cf40c836c40) compares all fields directly, independent of the codec's own re-encoding. Recipe knowledge and quest records compare as multisets because their wire representation is canonicalized by recipe/quest ID; bank and recovery item ordering remains exact. It adds twenty negative comparator cases, an order-equivalence case and a non-default v14 file-store fixture. The fixture saves a one-HP practice encounter with banked coins, active gathering quest, additional recipe, defensive style and an active recovery pile; models interruption after moving the primary to .bak; expects the committed state to be restored, different skipped-tutorial .tmp bytes to survive in .tmp.retained, and a second reopen to preserve all progress. No World encounter or wire-format change. The older World one-HP test remains complementary.

Native isolated evidence: compile the two helper functions verbatim with stand-in structs matching the reviewed v14 data fields using GCC 14.2, `-std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`. The 2,460-byte extracted helper (including final LF) has Git blob hash `11675c9b991c2a2732c4b4ad694b0566c75cb07c`, independently matched against the published test. A stand-in probe checks equality, each of the twenty field mutations in both comparison directions, and reordered quests/recipes in both directions: **43/43 passed**. Substituting the old SameSave implementation fails 40/43 checks (all twenty mutations in both directions). This proves comparator sensitivity only; stand-ins are not production PlayerSaveData or the codec/store. Full C++ fixture compilation/execution remains outstanding because native `git ls-remote` fails host resolution. The recovery fixture is source-reviewed, not an observed recovery result. Filesystem rename reference: https://en.cppreference.com/w/cpp/filesystem/rename ; logical rename/recovery does not establish power-loss durability.

The [updated synthetic review snapshot](https://github.com/Adzffs/GameEngine/commit/da740f14d41131b7ebf6eb1a47a371062427d674) has tree `7fa409de96b4b9ad90e0c608c5e23967b1ed2ead`. GitHub comparison confirms exactly one changed path, `tests/PlayerSaveFileStoreTests.cpp`, in both sibling and combined deltas; identical published blob `c54ff607f116a89297332243c5d636013388d8a5`. The new tree uses the prior tree as base and replaces only that blob. No runtime source changed. Prior isolated component results remain pinned to their historical commits; do not mistake them for full acceptance of this snapshot.

```sh
git clone --branch review/river-crossing-combined-2026-12-14 https://github.com/Adzffs/GameEngine.git embervale-review-v14
git -C embervale-review-v14 checkout --detach da740f14d41131b7ebf6eb1a47a371062427d674
python tools/run_headless_review.py ../embervale-review-v14 ../embervale-headless-evidence-v14 da740f14d41131b7ebf6eb1a47a371062427d674 7fa409de96b4b9ad90e0c608c5e23967b1ed2ead --jobs 2
```

For the native merge route use the 16 December sibling-test compatibility command with #56 `fde8741879932933284a9403d1c35cf40c836c40`, a fresh destination and `--expected-tree 7fa409de96b4b9ad90e0c608c5e23967b1ed2ead`; other pins unchanged. Do not merge the synthetic review branch. After building, run `ctest --test-dir <build> -R '^PlayerSaveFileStoreTests$' --output-on-failure` and the full acceptance runner. The standalone helper result is not a substitute.

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, thirteen open PRs and two open issues. Checked all eleven sibling changed-path lists for overlap with this test and the save-store implementation; none touched the test beyond the #50 baseline. Burger's #51 remains separate and untouched. No milestone, save schema, runtime, CI, lore, spending or deployment change. Next: compile and execute the production persistence suites, then the full starter routes and Windows package.


### Current combined checkpoint — staged-save revalidation, 17 December 2026 (supersedes earlier build pins)

Roadmap order 1 (QA-002 / REL-002, S1–S3). Include the unmerged [#65 draft](https://github.com/Adzffs/GameEngine/pull/65) in the **synthetic review candidate only** so the next native run exercises the proposed save revalidation together with the v14 comparator and starter encounter. #65 remains stacked on #56; neither PR is merged or approved by this action. The current review snapshot is [ae61c2b](https://github.com/Adzffs/GameEngine/commit/ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583), tree `04f0b5da98065e8260687932621318eff4eac60c`, parent `da740f14d41131b7ebf6eb1a47a371062427d674`.

Compared the complete non-truncated recursive trees of #56 `fde8741879932933284a9403d1c35cf40c836c40`, #65 `33bc0f2186734ca2b4d03d1aad0fa9f19717adea`, and the previous combined checkpoint. Each of the three changed paths had an identical base blob and mode in #56 and the previous combined tree. Replaced only those entries, then fetched the new recursive tree and verified exactly 3 changed entries and 1,214 unchanged entries (1,217 total non-tree entries). No manual conflict resolution or unrelated file replacement.

| Path | #65 and new candidate blob |
|---|---|
| `src/Persistence/PlayerSaveFileStore.cpp` | `c82eaf42662cc6c93effa90e32ee43321582f530` |
| `tests/PlayerSaveFileStoreTests.cpp` | `a943b09af19f0e8a63755a186458f7b4b2473913` |
| `docs/embervale/06-development/PLAYER_SAVE_SAFETY_2026-12-11.md` | `b3818b38c3ed5ad4b488214305873a8fb87d3d56` |

Source review of the #65 patch confirms that a selected backup is checked before copying and that the primary is inspected even without transaction sidecars. The seven new production scenarios are preserved verbatim. The earlier isolated 23/23 result is inherited evidence, not a new execution. Native `git ls-remote https://github.com/Adzffs/GameEngine.git HEAD` failed DNS again on this run (GCC 14.2.0 available); no full compilation or production tests executed. This tree substitution is not an actual Git three-way merge or a concurrency/durability guarantee. A genuine clean merge must match the expected tree; see [Git merge-tree documentation](https://git-scm.com/docs/git-merge-tree/2.38.0).

From the integration-tool checkout, use fresh sibling directories:

```sh
git clone --branch review/river-crossing-combined-2026-12-14 https://github.com/Adzffs/GameEngine.git embervale-review-staged-save
git -C embervale-review-staged-save checkout --detach ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583
python tools/run_headless_review.py ../embervale-review-staged-save ../embervale-headless-evidence-staged-save ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583 04f0b5da98065e8260687932621318eff4eac60c --jobs 2
```

Run the clone and checkout commands from the parent of the integration-tool checkout (or adjust paths); run the Python command from the tool checkout. For the native merge route, use the prior 16 December sibling-test compatibility command, additionally fetch refs/pull/65/head, replace the #56 pin with its descendant #65 `33bc0f2186734ca2b4d03d1aad0fa9f19717adea`, and use a fresh destination plus `--expected-tree 04f0b5da98065e8260687932621318eff4eac60c`. All other pins stay unchanged. Do not merge the synthetic branch.

Acceptance: execute PlayerSaveFileStoreTests, WorldPlayerPersistenceTests, WorldPlayerPersistenceLifecycleTests and PlayerAutosaveTests, then the complete headless suite and both starter routes. Verify the Windows clean package separately. Review #65 into #56 only after evidence is available; refresh pins if either branch moves. No roadmap status advanced. Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, fourteen open PRs and two issues (#52/#53). Burger's #51 `edb6d83` remains proposed and excluded. No changes to master, sibling branches, CI, schema, lore or spending.


### 17 December — require save interruption and ownership coverage

Roadmap order 1, QA-002 / REL-002, #52. The existing 20-name acceptance allowlist omitted four headless registrations already present in the integrated CMake source at `ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583`: `PlayerSaveStateTests`, `PlayerSaveCrashTests`, `PlayerSaveOwnershipTests`, `PlayerAutosaveInterruptionTests`. The last three are guarded by `Python3_Interpreter_FOUND` and exercise process-level behavior, not just in-memory logic. The runner already requests a specific Python interpreter; absence of any of these names must fail the review. The client-only `PlayerSaveRecoveryCliTests` remains outside the headless gate and must be checked in client acceptance.

The allowlist now requires 24 names (still a minimum, not an exact total). Four independent disposable Git/CMake fixtures each omit one required name while registering the others. Against the exact previous runner blob `038e5a5ccc5c24c3f90249d9920f2c0a91fa4578`, the four new omission tests failed because the runner returned `commands_passed`; six other omission tests passed. Against the corrected runner, all 20 runner tests passed, no skips (Linux, Git 2.47.3, Python 3.13.5, CMake/CTest 3.31.6). Reproduce from the integration-tool checkout with:

```sh
python -m unittest discover -s tests -p 'test_run_headless_review.py' -v
```

Tested runner blob `939e5e6124e6fcb08127214d61a6934c5085e537`, test blob `f6b3b11fdae85eae08f91ad90143b99bef6c076a`; GitHub returned matching blob identities. The fixtures use CMake true/false commands, not game executables: this establishes registration-gate behavior only. No native game regression was executed; native clone remains blocked by DNS. No changes to CMake, CI, combined runtime pin, master or roadmap status. Reviewed current master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 14 open PRs and two issues. No changed-file overlap with the 12 sibling PRs beyond the #50 base; Burger's #51 remains untouched. Next: run the pinned full headless build including the four now-mandatory targets, and separately verify the client recovery CLI and Windows package.


### 17 December — preserve Python assertions in headless acceptance

Roadmap order 1 / QA-002 / REL-002, #52. Source review at combined pin `ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583` found that PlayerSaveCrashTests.py, PlayerSaveOwnershipTests.py and PlayerAutosaveInterruptionTests.py use ordinary Python assertions for process results, saved bytes and ownership. Python's [command-line documentation](https://docs.python.org/3.13/using/cmdline.html#envvar-PYTHONOPTIMIZE) explains that inherited PYTHONOPTIMIZE is equivalent to optimization flags that remove assertions. Registering the tests is insufficient if their checks are optimized away.

The runner now drops PYTHONOPTIMIZE from its child environment while preserving the caller's environment and the existing bytecode suppression. This applies to CTest's Python children, unittest discovery and documentation checks. No CMake or CI changes; direct invocations outside the runner still need normal Python assertion semantics. This is not a hermetic environment or defense against explicit interpreter -O flags or malicious test code.

Evidence: reconstructed the full prior runner verbatim (Git blob `939e5e6124e6fcb08127214d61a6934c5085e537`) and the corrected runner (tested blob `256ae5f1d70f6f351eda2383245358089aa6763e`). Executed the two new test methods with the existing disposable Git/CMake fixture setup copied into a standalone harness, using Linux, Git 2.47.3, CMake/CTest 3.31.6, Python 3.13.5. Under PYTHONOPTIMIZE=2, the old runner incorrectly reports commands_passed for a deliberately failing Python CTest assertion and a deliberately failing unittest assertion; it also fails a valid fixture whose documentation checks for optimization. Both new tests pass with the correction: the failing fixture fails both test steps while retaining the successful documentation result; the valid fixture passes. Parent environment unchanged. The old negative control was rerun separately after a command timeout and reproduced commands_passed. Reproduce in the integration-tool checkout with `python -m unittest discover -s tests -p 'test_run_headless_review.py' -v`. The two new methods were executed in isolation, not the entire published runner suite.

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 14 open PRs, two issues and all 12 non-base sibling changed-path lists; no overlap with the runner/test/documentation paths. Burger's #51 `edb6d83` remains untouched. Both native Git checkout and the pinned codeload archive attempt failed DNS resolution; [archive documentation](https://docs.github.com/en/repositories/working-with-files/using-files/downloading-source-code-archives) describes the alternative. Combined runtime pin and roadmap status unchanged; no actual game compilation, production persistence, Windows package or gameplay evidence. Next: execute the full pinned headless suite and Windows checks on a machine that can fetch the repository, and consider explicit non-assert checks for direct Python test invocation separately.


### 17 December — native Linux slot ownership component verification

Roadmap order 1 / QA-002 / REL-002, #52. Native checkout retried: Git could not resolve github.com. The current combined pin remains `ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583` (tree `04f0b5da98065e8260687932621318eff4eac60c`). Reconstructed the exact full `src/Persistence/PlayerSaveSlot.cpp` and header from that pin, verified with `git hash-object`: implementation `292fec53db367e5c1b9f75b2a7ac7425804a1c72`, header `b879e45122697776eea7f83488c7572835e8e601`. Compiled the actual ownership code without World dependencies: keep the implementation prefix before `bool PlayerSaveSlot::RecoverCopy(`, removing only the three includes for PlayerSaveFileStore, World and CharacterAppearance. No changes to the retained function bodies or header. Linux GCC 14.2.0, C++20, -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all.

31 native subprocess checks passed using real temporary directories, POSIX filesystem objects and OS process termination. Two real holder processes (one clean exit, one killed) each blocked four contenders: absolute, relative, parent traversal, and symlinked-parent aliases. Independent slot acquisition and subsequent reacquisition after exit/kill succeeded; stable lock file remained. Six reserved sidecar name variants rejected (including uppercase .BAK); seven existing save/appearance/recovery paths were reported occupied without altering their bytes. Five invalid lock objects rejected: nonempty file (bytes preserved), symlink (link preserved), hardlink, directory, FIFO; final empty-slot acquisition passed. No UBSan report.

Reproduction: copy the verified header and implementation to a scratch directory, extract as above, and compile with this small probe (the published game's World and lifecycle are intentionally not linked):

```cpp
#include "PlayerSaveSlot.h"
#include <iostream>
#include <string_view>
int main(int argc, char **argv) {
    if (argc != 3) return 9;
    PlayerSaveSlot owner;
    auto c = owner.Acquire(argv[2]);
    using C = PlayerSaveSlot::Claim;
    std::string_view cmd = argv[1];
    if (cmd == "busy") return c == C::BUSY ? 0 : 1;
    if (cmd == "unavailable") return c == C::UNAVAILABLE ? 0 : 2;
    if (c != C::ACQUIRED) return 3;
    if (cmd == "unused") return owner.IsUnused() ? 0 : 4;
    if (cmd == "occupied") return !owner.IsUnused() ? 0 : 5;
    if (cmd == "hold") {
        std::cout << "reserved" << std::endl;
        return std::cin.get() == 'q' ? 0 : 6;
    }
    if (cmd == "acquired") return 0;
    return 7;
}
```

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all PlayerSaveSlot.cpp probe.cpp -o probe
```

Use a disposable directory; start `probe hold <slot>`, wait for "reserved", then run `probe busy` for each alias and `probe unused` for a different slot. Send q or kill the holder and require `probe unused <slot>` to succeed while its .lock remains. Exercise the sidecars and malformed lock objects above only in that disposable directory; each probe must exit zero. This is genuine native component evidence, not the production PlayerSaveOwnershipTests Python/C++ pair: actual World registration, checkpoint bytes, crash recovery, RecoverCopy, malicious concurrent lock-path replacement, Windows locking, full CMake/CTest and gameplay remain unverified.

The previously published direct Python assertion correction branch `test/persistence-process-checks-under-optimization` at `fc1b9f74e8fded4ab441778f7f58693f05b441df` now has [draft PR #66](https://github.com/Adzffs/GameEngine/pull/66), based on #50; three test-script changes only. Do not count that PR as new runtime behavior or silently incorporate it into the pinned snapshot. Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 14 previously open PRs and issues #52/#53. Burger's #51 remains proposed/excluded. No runtime, CI, spending or milestone changes. Next: native full build and production persistence suites; review #66 before repinning the combined test inventory.


### Current combined checkpoint — quest readability and unconditional persistence checks, 17 December 2026 (supersedes earlier build pins)

Roadmap order 1 (QA-002 / REL-002) and order 3 (U1/U2); #52 and #53 remain open. Reconciled the latest existing sibling work, not a new feature implementation. The [synthetic review snapshot](https://github.com/Adzffs/GameEngine/commit/b6178b0cf3dd614e2e95939a50c42fde6fb09d17) has tree `43664280fca4af59f7b528c87757c969309dff3e`, parent `ae61c2b6df9fcb9a89be0d604a9eaf0a7d558583`. Do not merge this synthetic branch.

- #54 advanced from `0e679c00bdd6959c72eadf18905e3fec20800aed` to `1f6e1b57f43fb0a48cb9fe2e52d6cf86261afb56`: two files, seven unified-diff hunks (four Graphics.cpp, three QuestGraphicsTests.cpp). Each hunk had exactly one matching old context, reproduced the full fetched new sibling text when applied to the old sibling, then matched exactly once in the previous combined candidate. The combined Graphics.cpp preserves the already-reconciled #56 changes; the test file equals the #54 head. The changes aim to keep quest reward labels and completion notices readable, with a full-frame SDL test for the actual Quest tab dispatch and glyph rendering.
- #66 at `fc1b9f74e8fded4ab441778f7f58693f05b441df`: three independent process test scripts; the previous combined blob and mode matched the #50 base for each, so replaced exactly with #66's blobs. No runtime persistence change. Previous stand-in process evidence is not new execution.

The non-truncated recursive tree comparison found exactly five changed leaves and 1,212 unchanged leaves (1,217 total). Published branch ref and tree read back; GitHub compare confirms 207 additions and 32 deletions across these five paths.

| Path | New combined Git blob |
|---|---|
| `src/Graphics/Graphics.cpp` | `43c9e94b87d860aa1633bae1c503c9b8ac9d2c77` |
| `tests/QuestGraphicsTests.cpp` | `07f2b596c1ecd7857af23ffa1794c93089b321b8` |
| `tests/PlayerAutosaveInterruptionTests.py` | `9fa20a46a6c8335735ac56b87a96bf26d8042cfb` |
| `tests/PlayerSaveCrashTests.py` | `73d5dddf481d64fa086df0700b84a8e8f9677a39` |
| `tests/PlayerSaveOwnershipTests.py` | `4fe7c46ab84728dd1e9e17e395da61aead2f415d` |

Single-checkout route (from parent of integration-tool checkout, then run the last command from the tool checkout):
```sh
git clone --branch review/river-crossing-combined-2026-12-14 https://github.com/Adzffs/GameEngine.git embervale-review-quest-persistence
git -C embervale-review-quest-persistence checkout --detach b6178b0cf3dd614e2e95939a50c42fde6fb09d17
python tools/run_headless_review.py ../embervale-review-quest-persistence ../embervale-headless-evidence-quest-persistence b6178b0cf3dd614e2e95939a50c42fde6fb09d17 43664280fca4af59f7b528c87757c969309dff3e --jobs 2
```

For the genuine Git merge route, from the integration-tool checkout:
```sh
git fetch origin refs/pull/50/head refs/pull/58/head refs/pull/57/head refs/pull/55/head refs/pull/59/head refs/pull/60/head refs/pull/54/head refs/pull/65/head refs/pull/62/head refs/pull/63/head refs/pull/64/head refs/pull/66/head
python tools/prepare_integration.py . ../embervale-combined-review-quest-persistence \
  aad4cfaa9417199308292e3c44545c8e47769544 \
  fb6a6e04d6634719c954af90756c137438b482fd \
  fb19d1c1ca68fc306ff929cdb4b914f42a22f63f \
  0c2c0c2fc54b76dc69acfe414c3c1c8401b672fd \
  f7b75248c14c0abefc29a3504746df63f41598a5 \
  8aa821fb0f926c5097052205ea2aa1384a531e92 \
  1f6e1b57f43fb0a48cb9fe2e52d6cf86261afb56 \
  33bc0f2186734ca2b4d03d1aad0fa9f19717adea \
  51f8df44050d099aa1b8158bccc3d1d7fa25d33d \
  e79b8065438286c3ca76d96b2c5f5ebc241ac17c \
  a406722b30aabcb839447fce3f51280beffef91c \
  fc1b9f74e8fded4ab441778f7f58693f05b441df \
  --expected-tree 43664280fca4af59f7b528c87757c969309dff3e
```

#65 descends from #56; the latter is not a separate pin. Do not override a native conflict or mismatch. Native `git ls-remote` retried and failed DNS resolution (Git 2.47.3, CMake 3.31.6 available). No new native C++ compilation or production regression execution; SDL full-render behavior, actual save recovery, Windows and both starter routes remain unverified. Run the complete headless gate, then QuestGraphicsTests in an SDL build, the full client/graphics inventory and a fresh Windows package. Verify text clipping and overlapping notices at real display scale; a successful headless runner does not cover that. Prior component results remain historical.

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 15 open PRs, two open issues and the current sibling recursive trees. Burger's #51 `edb6d83` is unchanged, excluded and remains proposed lore. No new feature work, no roadmap status closure, no CI change, no spending or deployment. Master and source sibling branches untouched. Next: full native integrated acceptance rather than another source-only expansion.

### 17 December — integrated Linux evidence and next acceptance work

The [21:00 UTC exact-pin build report](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7820792638) supersedes the earlier **absence of integrated Linux results**, not the release gates. The report identifies runtime `b6178b0cf3dd614e2e95939a50c42fde6fb09d17`, tree `43664280fca4af59f7b528c87757c969309dff3e`, and runner `6173efa3eb4e262f6289182f368a3a12904a301a`. The 21:55 UTC review confirmed master `756d207d2715360289841c0b59c1b92e35f62670`, the current #50 base, all eleven included descendant pins (including #65 which incorporates #56), 15 open PRs and issues #52/#53. The pins still match the prior checkpoint. #51 remains proposed lore and excluded.

| Evidence reported by the separate Linux build | Result | Boundary |
|---|---|---|
| Headless CTest | 109/109 passed, all 24 mandatory names, zero skips | Includes production persistence suites and prepared journey CLI; not a Windows build |
| Python unit tests | 92/92 | Reported against the pinned candidate |
| Documentation | 159 Markdown files / 2,313 links checked | Does not include this new documentation increment |
| Direct optimized persistence process tests | 3/3 passed under PYTHONOPTIMIZE=1; injected wrong crash exit, changed ownership evidence and leftover autosave temp file rejected | Actual production probes, not the earlier stand-ins |
| SDL 3.4.20 client (dummy video/audio) | 138/139 in first CTest sweep; all 63 Quest render assertions passed | CharacterFitPreviewTests reached its 150-second timeout |
| CharacterFitPreviewTests isolated retry | Passed in 122.1 seconds without changing source, test, driver or timeout | Record separately; do not rewrite the first sweep as 139/139 |

Provenance: this is a transcription of the linked contributor report, not a new execution or independent validation of its raw JUnit/logs. No workflow runs were returned for the exact combined head; the current worker's native Git checkout still fails DNS. The linked report does not supply the raw build receipts or replay JSON. Preserve those from the build host if available before release review. Do not infer that an actual Git three-way merge produced the expected tree from the successful synthetic snapshot build.

#### What the green journey test does and does not establish

Source inspection at the exact runtime pin: [EconomyReportMain.cpp](https://github.com/Adzffs/GameEngine/blob/b6178b0cf3dd614e2e95939a50c42fde6fb09d17/src/Tools/EconomyReportMain.cpp#L145-L287), [StarterJourneyReplayCliTests.py](https://github.com/Adzffs/GameEngine/blob/b6178b0cf3dd614e2e95939a50c42fde6fb09d17/tests/StarterJourneyReplayCliTests.py), and the runner's mandatory set show a real coverage distinction. Both CLI modes call the same preparation: accept both basic quests, gather max(material plan, quest amount), craft/equip shield before sword, bank spare logs, claim both rewards, buy two food items. The journey test requires shield before sword, and then exercises the prepared continuation twice, private ten-HP target, bank/return gates, save round trips, and recovery. The upgrade-only mode ends at SAFE_COMBAT, so it is not a second route. The reported complete headless pass therefore supports the prepared command replay; it does **not** prove the short sword-only route where the first normal log is used immediately and Gathering Basics is still unpaid at first combat.

| Roadmap order / finding | Next evidence or implementation | Status |
|---|---|---|
| 1 / QA-002, S1–S3 | Retain exact headless/client receipts; run clean Windows extraction, both launch modes, appearance round trip and recovery to separate slot with developer save unchanged | Linux automated evidence reported; Windows and release open |
| 2 / J1 | Extend the existing authoritative replay (not a parallel harness) with a separately named short-route mode. Accept both basics, gather only sword materials initially, check Gather 1/10 and Mine 3/5 before combat, use no shield or injected resources, earn remaining quest credit after combat and require a committed bank deposit plus live return. Keep prepared default/output stable. Compare both route reports from fresh profiles and retain deterministic repeatability and sentinel-file isolation. | Next engineering priority |
| 2 / J2–J3 | Replay an old stranded slot with the side reward spent, no tools or funds; exercise loaner authority, reload, duplicate requests, capacity 0/1/2 and committed reward outcomes. Do not assume a focused fixture covers the complete recovery route. | Open |
| 3 / C1, U1–U4 | Compare short/prepared practice encounter, XP/loot, repeat shared enemy behavior and all supported combat styles; inspect the timed-out fit test on the same build, preserve initial failure and retry records | #53 and hardware/UI acceptance open |
| 4 / W1–W2 | Separate story-chain command replay and actual fresh-player visit; observe navigation, real display/input, sound and reload | Open; no measured human duration |

On a host with the pinned build, first retain the existing prepared replay evidence (from the runtime root; put output outside the source and use an isolated working directory for the executable if needed):

```sh
ctest --test-dir /path/to/headless-build -R '^StarterJourneyReplayCliTests$' --output-on-failure
/path/to/headless-build/EmbervaleEconomyReport --replay-starter-journey --world "$PWD/content/worlds/river-crossing.blockout.json" > /path/to/evidence/prepared-journey.json
ctest --test-dir /path/to/client-build -R '^CharacterFitPreviewTests$' --output-on-failure
```

The direct replay uses its private scratch saves; do not supply an existing player save. The short mode described above is proposed, not implemented; do not run a guessed flag or treat the existing upgrade command as equivalent. Record per-route ticks, committed damage, XP, loot, food, bank and quest state; simulation ticks are not human elapsed time. Retain original first-sweep failure information and time the graphics test under comparable load; do not change its timeout just to make a report green.

Decision: shift work from repeated isolated verification toward the missing short route and clean-platform acceptance now that integrated Linux evidence exists. No new C++ or tooling changes, no source repin, no roadmap/backlog checkbox closure, no CI or deployment changes. The full #52 milestone and #53 remain open.


### 18 December — short journey source and comparable first-fight metrics

The previous section describes a proposed mode; [#67](https://github.com/Adzffs/GameEngine/pull/67) now implements it. The current review-only combined runtime is `df93eac3f7a5c1a80a3c1a4b747787545ed9669b`, tree `b2b98a5a581b897ba2a7fadf96ec2f98a03dc88b`. This is the previous combined pin `b6178b0cf3dd614e2e95939a50c42fde6fb09d17` with the four #67 blobs from `1d0f98f6b633c9a0a47ca64d45a9cc8f9652361f`. All four preimages matched #65's base `33bc0f2186734ca2b4d03d1aad0fa9f19717adea`; GitHub compare reports exactly these four modified paths, 228 additions and 48 deletions, and all four resulting blob IDs match #67. No other paths changed. The combined branch is a synthetic review snapshot, not a merge candidate.

Both reports now expose the same first-fight boundaries:

| JSON journey field | Meaning |
|---|---|
| first_attack_command_start_tick | Cumulative simulation tick immediately before submitting the first attack; excludes walking to the practice target's habitat before submission |
| first_combat_ticks | First kill tick minus that start tick; includes approach caused by the attack command, combat and any in-fight food actions |
| first_combat_attack_xp / first_combat_defence_xp | XP differences across the first practice encounter, not the later recovery exercise; not a full all-style XP audit |
| first_combat_food_consumed | Food committed after the attack-command boundary and through the first kill; excludes pre-fight equipment healing, post-fight healing and deliberate-death exercise |
| tutorial_return_tick | Cumulative tick after closing the live Mara return dialogue; short route includes its deferred basic reward claims, prepared route excludes subsequent deliberate death/recovery |

Retain the older report fields. Do not compare the entire `total_simulation_ticks` or `food_consumed` across routes as though the endpoints were identical: the prepared continuation includes deliberate death, respawn and recovery; the short one does not. Shared assertions check the attack/kill/return tick ordering, difference arithmetic and nonnegative XP/food. Prepared assertions additionally reconcile the first-fight food count and return tick against its event/stage records; short assertions require zero first-fight food and return at its final tick.

On the build host, select this new pin (not the earlier b6178b0 evidence pin). Use a fresh disposable build directory, then:

```sh
cmake -S . -B build-headless -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DGAMEENGINE_BUILD_CLIENT=OFF -DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF
cmake --build build-headless --parallel
ctest --test-dir build-headless -R '^StarterJourneyReplayCliTests$' --output-on-failure
./build-headless/EmbervaleEconomyReport --replay-starter-journey --world "$PWD/content/worlds/river-crossing.blockout.json" > /path/to/evidence/prepared-journey.json
./build-headless/EmbervaleEconomyReport --replay-starter-short-journey --world "$PWD/content/worlds/river-crossing.blockout.json" > /path/to/evidence/short-journey.json
```

Use an existing external evidence directory, fresh working directory if needed and no real player save. Retain the exact source/build receipt, both JSONs and test logs; assess actual suite duration before any timeout change. Compare first fight and tutorial return separately; do not infer player elapsed time from simulated ticks.

Review basis: master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 16 open PRs, two open issues (#52/#53), all 15 other PR changed-path lists and the latest #61/#67 discussions. Only ancestor #56 touches these replay/test paths. Burger's #51 remains separate proposed lore. Native GitHub checkout and API DNS failed again on this host; the new code and test assertions are source-reviewed only, not compiled or executed. The previously reported 109/109 headless result applies to b6178b0, not this pin. QA-002, J1/GAME-004/005/007 and C1/#53 remain open; Windows, real player acceptance, short recovery and story-chain coverage remain outstanding. No runtime balance, save schema, CI, master, spending, deployment or canon changes.


### 18 December — character rendering partitions in combined review

Current review-only runtime: [db214373](https://github.com/Adzffs/GameEngine/commit/db2143734a58b788b69af2b55a2ca4ded25747ba), tree `b1308d246648a8442cd5c32e5b06dcd0f8526de5`. Supersedes df93eac for new builds, not for historical evidence. It adds the three exact [#68](https://github.com/Adzffs/GameEngine/pull/68) blobs (head `9a4f96a30ea3a6b6057cef4eb79b476b7818f914`) atop the combined #67 route. Each previous blob matched #68's #62 base `51f8df44050d099aa1b8158bccc3d1d7fa25d33d` before replacement. GitHub comparison reports exactly three modified paths, 125 additions / 85 deletions; all three published blob identities and the updated review ref were read back.

| Path | New blob |
|---|---|
| CMakeLists.txt | `908da8ca437c531678199901dbea07c29280824b` |
| tests/CharacterFitPreviewTests.py | `b4f4e8e127bc5e72d200d5adf1bb7d04ec918971` |
| docs/embervale/05-game/CUSTOM_CHARACTERS.md | `aef4fea82199639d78b982e1f711522f060ab693` |

Decision: integrate the already-reviewed test partition without changing artwork or increasing the per-test limit. #68's fixture report is not an actual SDL rendering result. The previous first sweep remains 138/139; the later isolated retry remains separate. Replacing one registration with three gives a net increase of two registrations when the renderer and Python are available; do not assume the total test count is otherwise unchanged after #67. Read the actual inventory.

From a clean clone of the review branch, detach at the exact new SHA before configuring fresh headless and SDL build directories. The previous section's headless commands apply to this pin; the runner still requires StarterJourneyReplayCliTests.

```sh
git clone --branch review/river-crossing-combined-2026-12-14 https://github.com/Adzffs/GameEngine.git embervale-review-fit
git -C embervale-review-fit checkout --detach db2143734a58b788b69af2b55a2ca4ded25747ba
# From the integration-tool checkout:
python tools/run_headless_review.py ../embervale-review-fit ../embervale-headless-evidence-fit db2143734a58b788b69af2b55a2ca4ded25747ba b1308d246648a8442cd5c32e5b06dcd0f8526de5 --jobs 2
```

In the separate configured and built SDL client directory, first inspect inventory then run the focused groups and full sweep (use the platform's supported SDL drivers; dummy video/audio only for automated Linux capture). Keep first-sweep and targeted retry receipts separate.

```sh
ctest --test-dir build-client -N -R '^CharacterFitPreviewTests[.]'
ctest --test-dir build-client -R '^CharacterFitPreviewTests[.]' --output-on-failure
ctest --test-dir build-client --output-on-failure
```

Require exactly the three named tests `CharacterFitPreviewTests.cardinal`, `CharacterFitPreviewTests.diagonal`, `CharacterFitPreviewTests.actions` in the focused inventory, and successful execution of each, not a zero-test successful command. The old anchored selector `^CharacterFitPreviewTests$` in historical instructions no longer applies. All three have independent 150 s limits and RUN_SERIAL; total upper bound is 450 s. Record individual elapsed times and any failing capture; no speed claim follows from partitioning.

For genuine Git merge verification use the preceding 17 December pin order, append #67 `1d0f98f6b633c9a0a47ca64d45a9cc8f9652361f` and #68 `9a4f96a30ea3a6b6057cef4eb79b476b7818f914` after fetching refs/pull/67/head and refs/pull/68/head, and replace the expected tree with the new tree above. Do not bypass a conflict or a tree mismatch. The review snapshot must not be merged.

Review: master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap versions, 17 open PRs and two issues; checked all 17 changed-path lists. #62 is the only non-base sibling modifying these paths and is #68's ancestor; #51 remains separate non-canon proposal. Native git ls-remote retried and failed DNS. The source identity and registration text were verified but neither the new native build nor production tests ran here. QA-002/REL-002, ART-007/ENG-007/QA-005, J1 and C1 remain open. Next obtain exact-pin Linux headless and client receipts, both route JSON reports, then Windows release and actual first-player acceptance. No CI, runtime artwork, canon, spending, deployment or master changes.


### 18 December — publish the Linux-tested short journey correction

Current review-only runtime: [29bb5b2](https://github.com/Adzffs/GameEngine/commit/29bb5b2a838d56d6ccf05678dacccfba306cdfb3), tree `e632b9da1d41eecf7d1517f28c81de133575e220`. Replaces db214373 for new builds; do not merge this synthetic snapshot. The [#67 correction](https://github.com/Adzffs/GameEngine/pull/67#issuecomment-7835402807) at `a95b1d227cbc2ee6d6147bf7aa522235de8a92b8` includes the actual post-bank reload continuation and the fix for expecting tutorial completion too early. The correct World rule is to advance after claiming Gathering Basics, not merely opening Mara's dialogue.

Both db214373 preimage blobs matched the previous #67 pin 1d0f98f before replacement. GitHub comparison from db214373 to the new commit reports exactly two modified paths (+97/-46), and the computed tree matches the contributor's independently tested tree exactly:

| Path | Previous blob | New blob |
|---|---|---|
| src/Tools/StarterJourneyReplay.cpp | `23e1a003932004ca56652f95764d1dab291183db` | `86e966616fd970970165937ea52998291b806b0e` |
| tests/StarterJourneyReplayCliTests.py | `a5012ceb84964eb441f9b936467608cf2cffe9d0` | `3cbbcef549aa0a99e8033885431e4e3bc13edf32` |

**Reported native Linux evidence (separate contributor, not executed in this run):** [full sweeps and correction](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7835461833). On db214373, 108/109 headless and 140/141 SDL CTests passed, with the short journey CLI suite the sole non-pass in each. Python 92/92, 159 Markdown pages / 2,315 links. All 24 mandatory suites present, zero skips. Three actual SDL 3.4.20 dummy-driver rendering groups passed in 106.63 s (cardinal), 96.85 s (diagonal), 39.99 s (actions). After rebuilding the corrected replay translation unit against the pinned production core, the contributor reported 7/7 CLI cases passing in 40.0 s, within the 90 s limit. The resulting tested tree equals the new published tree; the previous full-sweep failures remain historical results, not retrospectively green sweeps.

| First encounter observation | Short | Prepared |
|---|---:|---:|
| First kill simulation tick (cumulative) | 312 | 537 |
| Damage dealt | 10 | 10 |
| Damage taken | 1 | 1 |
| Attack XP | 40 | 40 |

The short route banked two loot items, earned 20 quest coins on both continuations (uninterrupted and after an actual reload), retained equal owned-item totals and banked loot, and passed another save round trip. Prepared JSON was byte-identical before/after correction. The cumulative first kill difference is 225 ticks; at the nominal 600 ms tick this represents 135 seconds of simulation time, not combat duration or measured human pacing. One deterministic encounter per route does not establish all-style balance, shield usefulness, human difficulty or repeat-reward behavior.

For the next fresh integrated run, replace both prior runtime/tree arguments, keeping the existing runner and rendering selectors:

```sh
git clone --branch review/river-crossing-combined-2026-12-14 https://github.com/Adzffs/GameEngine.git embervale-review-reload
git -C embervale-review-reload checkout --detach 29bb5b2a838d56d6ccf05678dacccfba306cdfb3
# From the integration-tool checkout:
python tools/run_headless_review.py ../embervale-review-reload ../embervale-headless-evidence-reload 29bb5b2a838d56d6ccf05678dacccfba306cdfb3 e632b9da1d41eecf7d1517f28c81de133575e220 --jobs 2
```

Use a fresh client build and retain the complete CTest sweep plus the three named rendering results. For genuine native merge verification, replace the preceding #67 pin with a95b1d227cbc2ee6d6147bf7aa522235de8a92b8, retain #68 and the other pins/order, and require the new tree. Do not bypass merge conflicts. Keep both actual route JSONs and receipts. Do not change runtime balance, graphics or timeout settings merely to obtain a green report.

Review scope: default master 756d207d, both roadmap section 16 versions, 17 open PRs and their changed-path lists, issues #52/#53, #61/#67 discussions. #56 is the replay-path ancestor; #51 (Burger's five-path proposed worldbuilding) is unchanged and excluded. #67 currently reports mergeable=false; reason unverified (GitHub's flag alone is not proof of a conflict). The review ref was advanced with an expected-old-head check and read back. Native git ls-remote failed DNS here, so no independent production build/test execution or new player observations this run.

Decision: publish the exact tested tree rather than add another runtime change or duplicate the contributor's correction. QA-002/REL-002, J1/J2/J3, C1/#53, ART-007 and the vertical slice remain open. Next obtain clean exact-pin full headless/client sweeps, retain both reports, then exercise stranded-player recovery and the full story chain; Windows packaging, hardware sound/visual and owner acceptance remain separate. No master, CI, canon, asset, spending or deployment changes.


### 18 December — include stranded-character recovery acceptance fixture

Current review-only source: [22aafd3](https://github.com/Adzffs/GameEngine/commit/22aafd3c859f9a7ba69a7fd5a82ce41461e53bb8), tree `d43303e27193a33665a1fee57a55eda8155d2c4a`. This supersedes 29bb5b2 for new integrated builds, not for historical native evidence. It includes #60 at `498e5ce1611941ece92527fc1af0db87502ebd5e`, two commits ahead of the previous #60 pin 8aa821fb. Before replacement both old blob identities matched exactly; after publishing, both new blobs match #60 and the review ref was read back. Compare confirms exactly two modified paths (+142/-0):

| Path | New blob |
|---|---|
| tests/DialogueChoiceTests.cpp | `51268bd71e259237bacafa115ae395855f9d4c79` |
| docs/embervale/06-development/STARTER_COMBAT_RECOVERY_2026-11-20.md | `1a8f82eb33782c5d4795d957188a7bf238829c1b` |

No runtime or CMake registration changes. The new test uses real World save/load and authoritative commands but a deliberately stranded private save on the default development map. It checks grant, reload, rejected sales/drops, equipped gathering, XP and a second reload. These are expectations, not executed results. See [#60 evidence](https://github.com/Adzffs/GameEngine/pull/60#issuecomment-7839807758). Existing tested runtime remains the baseline for both starter routes; do not call the new tree fully verified.

From a fresh clone of the review branch, detach at the new SHA, then use the runner from this PR:

```sh
git clone --branch review/river-crossing-combined-2026-12-14 https://github.com/Adzffs/GameEngine.git embervale-review-loaners
git -C embervale-review-loaners checkout --detach 22aafd3c859f9a7ba69a7fd5a82ce41461e53bb8
python tools/run_headless_review.py ../embervale-review-loaners ../embervale-headless-evidence-loaners 22aafd3c859f9a7ba69a7fd5a82ce41461e53bb8 d43303e27193a33665a1fee57a55eda8155d2c4a --jobs 2
```

On a configured/built headless directory, isolate recovery with `ctest --test-dir build-headless -N -R '^DialogueChoiceTests$'` (require exactly one test), then `ctest --test-dir build-headless -R '^DialogueChoiceTests$' --output-on-failure --no-tests=error`. The command-line flag was [added in CTest 3.17](https://cmake.org/cmake/help/v3.17/release/3.17.html#ctest) and works with this repository’s CMake 3.20 minimum. CTest 3.26 added [the environment-variable equivalent](https://cmake.org/cmake/help/v3.26/release/3.26.html#ctest), not the flag. Retain focused and full-sweep receipts separately. For native merge verification replace #60 pin with 498e5ce, retain #67 correction a95b1d2 and all other prior pins, and require the new tree; stop on conflicts/mismatch. Synthetic review branch is not for merge.

Review: master 756d207d, both roadmap section 16 versions, 17 open PRs and all changed-path lists, two open issues and latest #60/#61 evidence. #51 proposed worldbuilding remains separate and unchanged. Native Git DNS failed again; no new production tests executed. J2/J3, C1, QA-002/REL-002 and the vertical slice remain open. Next verify the focused fixture and fresh full sweeps, then authored-map recovery with exhausted rewards, bag capacity and death/reissue, followed by complete story chain and Windows acceptance. Decision: reconcile already-written regression before expanding it, avoiding overlapping runtime edits. No CI, master, canon, paid art or deployment changes.


### 19 December — isolate the ore-funding travel cost

Part of #52, GAME-004/GAME-005, W1 and roadmap section 16 orders 3–4. The [native Warden receipt](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7864181683) proves both kills and four reward reloads, but reports 7,333/7,063 preparation ticks before a 1,616-tick fight. The [combat-style experiments](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7865094063) are already being investigated on #59; do not duplicate them or tune damage without their results.

The current probe buys 32 tonics for 640 coins, funding the shortfall by repeated batches of ten copper ore (20 coins per sale). Each sale returns to Mara, the only actual trade contact in the [pinned NPC catalogue](https://github.com/Adzffs/GameEngine/blob/791702e2e71b17a9a201ff93709fe589f7241ff7/src/NPC/NpcDefinitionDatabase.cpp) and [shop definition](https://github.com/Adzffs/GameEngine/blob/791702e2e71b17a9a201ff93709fe589f7241ff7/src/Shop/ShopDefinitionDatabase.cpp). This deliberately simple diagnostic funding strategy is not necessarily an optimal player strategy.

Extended the existing static geography audit (rather than a second pathfinder) to emit `fundingTravel`: minimum eight-neighbour, no-corner-cutting steps between any legal cardinal approach tiles. Map blob `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`:

| Contact | Authored copper (88,58) | Authored copper (84,60) | Best possible round-trip steps |
|---|---:|---:|---:|
| Mara (14,25), actual shop | 73 | 72 | 144 |
| Brann (80,54), hypothetical service location only | 6 | 4 | 8 |

The hypothetical east-side location has a 136-step (94.4%) lower round-trip bound. As an illustrative zero-starting-coins scenario, 32 ten-ore sales could entail at least 4,608 movement steps for 32 complete trips to Mara, versus 256 at Brann's location. This is **not** the measured replay count or elapsed time: existing coins, actual route choice, dynamic occupancy, mining duration, inventory, commands, and combat all matter. Independent approach minima may underestimate actual travel. The map audit treats NPC/monster occupancy as dynamic, not static blocked tiles; it is not the production pathfinder.

**Decision:** keep current map, shops and quest rewards unchanged. Before adding a service, measure actual funding batch count, movement versus gathering ticks, bag capacity and leftover money in the same successful combat style. Compare a capacity-safe larger batch using existing rules, then a lower supply target. If funding still dominates, consider a bounded quarry-side buyer (Brann is only a location candidate); preserve Mara's role, audit buy/sell arbitrage and quest reward integrity, and obtain approval for any consequential character-role change. No claim of new trade availability or lore canon.

Reproduction: `node tools/audit_river_crossing_geography.js content/worlds/river-crossing.blockout.json` and `node tests/test_river_crossing_geography.js`. Executed the exact updated JavaScript and five fixture checks against the fetched map in an isolated V8 harness using injected module contents: actual contact labels, expected round trips, both resources reachable, both crossings blocked (Mara distances null; east contact remains reachable), and missing copper rejected. Old output fields were separately compared byte-for-byte as JSON and match. Published source/test readbacks matched. Native Node CLI, production movement and full regressions not run: fresh native git ls-remote failed DNS. No CI changes.

Review: master `756d207d`, both roadmap versions, all 19 open PR path inventories, #52/#53, #59/#61/#70/#69 and #51. #51 remains proposed worldbuilding, untouched. The combined runtime ref and release gates are unchanged; this is a geography/economy diagnostic on the existing #61 tools branch, not a balance acceptance or a new merge candidate. Next obtain native style results, measure funding stages and reconcile the verified runtime and tests; Windows and uncoached human acceptance remain open.



### 19 December — pacing envelope and equal-output funding comparison

Part of #52, GAME-004 / GAME-005 / GAME-007 (roadmap section 16 orders 2–4). Reviewed master `756d207d`, #50 roadmap at `aad4cfaa`, 19 open PR inventories and issues #52/#53. The [native style comparison](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7869166598) and [native funding control](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7869116737) permit a preliminary pacing envelope before changing authored combat or economy. The new budget and seed probe at [#59 head 8d91737](https://github.com/Adzffs/GameEngine/commit/8d91737f1065c28aae06a5acc3ccf86c46141a1a) has no newer native result in those discussions at this review.

At the nominal 600 ms tick, the **entire** 30–60 minute first-journey target is 3,000–6,000 ticks. A measured Aggressive fight of 1,116 ticks leaves at most 4,884 ticks for all other gameplay. The fixed 32-tonic preparation already uses 7,333 (Torren) or 7,063 (Nessa) ticks. For sensitivity only, suppose each omitted 20-coin tonic removes one ten-copper batch, saving half of the measured +40-coin funding control (246.5 or 239 ticks), and the fight remains 1,116 ticks. Calculate `projected = observedPrep - (32 - targetTonics) * funding40 / 2 + 1116`. The first row for each route is observed prep plus fight; the others are linear scenarios, **not** gameplay observations.

| Route | Target tonics | Prep + fight ticks | Nominal minutes | Remaining ticks within 60 minutes for every other stage |
|---|---:|---:|---:|---:|
| Torren | 32 (observed) | 8,449 | 84.49 | -2,449 |
| Torren | 24 (scenario) | 6,477 | 64.77 | -477 |
| Torren | 20 (scenario) | 5,491 | 54.91 | 509 |
| Nessa | 32 (observed) | 8,179 | 81.79 | -2,179 |
| Nessa | 24 (scenario) | 6,267 | 62.67 | -267 |
| Nessa | 20 (scenario) | 5,311 | 53.11 | 689 |

The #50 roadmap's earlier prepared tutorial return at tick 741 is longer than even the projected 20-tonic remaining allowance. This is an illustrative comparison, not a combined measured journey: the checkpoints, core versions, world resets and replay strategies differ. Fixed movement/tool swaps in the +40-coin probe do not scale linearly; gathering waits, RNG, existing money, equipment and player decisions may alter preparation or fight time. The scenarios neither establish a lower bound nor demonstrate that 20 tonics suffice. Do not subtract projected savings from an acceptance receipt or add incompatible checkpoint timings as though they were one run.

**Decision:** lower supply targets are worth executing, but even if they survive, do not assume they solve first-journey pacing. Prioritize a capacity-safe, equal-output funding comparison before proposing a new vendor. Both earned checkpoints had 18 empty slots with the tool equipped. For an isolated +180-coin comparison (90 copper at two coins each), run nine batches of ten against five batches of eighteen. Both sell exactly 90 ore with no remainder; the candidate makes four fewer sales. The static Mara round-trip minimum is 144 steps, so four omitted *complete* trips would represent 576 steps at that idealized distance. This is not a prediction of actual movement savings: initial/final location, selected nodes, respawn waits and occupancy differ.

Reproduce by adapting the existing [native funding control](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7869116737) from 40 to 180 coins consistently in its loop and final assertion, on the same pinned core and fresh earned checkpoint for every route/arm. Verify at least 18 free slots after equipping, zero loose copper at start, no injected items/XP, actual +180 coins, zero remaining copper, restored sword and all original transaction checks. Record attempted and completed batches, all failures, movement and nonmovement ticks, shop approach and sale ticks, tool swaps, XP and ending inventory; confirm exact elapsed total. If capacity changes, explicitly skip that arm rather than silently altering the inventory. Compare same-route arms only, then rerun the full successful supply/style route using the better batch policy if evidence warrants. Do not combine a different boss seed with a funding-policy change in that comparison. Keep existing accepted replay modes unchanged.

Arithmetic reproduced using Python: all six tick/minute/remaining calculations and 90/10 versus 90/18 batch counts checked; no new simulation or native gameplay run. Native git ls-remote failed DNS again. At review GitHub reports #50/#59/#61/#70 mergeable against their respective bases; that is not full combined-tree verification or merge authorization. #51 remains separate proposed lore. No runtime rules, prices, map, CI, master, combined pin or release gates changed. Next obtain the existing six supply results and viable seed runs; quantify batch efficiency and a continuous tutorial-to-story duration before balancing or declaring GAME-005 complete.


### 20 December — story and audio integration review candidate

Part of [#52](https://github.com/Adzffs/GameEngine/issues/52), QA-002 / REL-002 / ART-004 / GAME-007. The existing combined ref `review/river-crossing-combined-2026-12-14` remains at `d9f8f035`, because it is the base of [#69](https://github.com/Adzffs/GameEngine/pull/69). Advancing it to #69 would erase that PR's review delta. Instead publish a separate, review-only (not for merge) branch [review/river-crossing-story-audio-2026-12-20](https://github.com/Adzffs/GameEngine/tree/review/river-crossing-story-audio-2026-12-20) at [110fc118](https://github.com/Adzffs/GameEngine/commit/110fc118d413a6cbca7759439a42806764afa664), tree `8d8e9cf23c6c8936a3ea43aceafce0e99c7bb850`. Its sole parent is the native story-tested core `791702e2e71b17a9a201ff93709fe589f7241ff7` (tree `dec427972ced18e8d304850118311054f8cbc08c`), which contains #69's seven-line kill-credit correction.

Reconcile only the five outstanding audio paths from [#64 head e1c05ac](https://github.com/Adzffs/GameEngine/commit/e1c05acddd4694043018136521f080553e2b4aa8). The SDL loader and playback test preimages exactly matched #50, the two new paths were absent, and the audio evidence file is a strict append of the existing content. The other three #64 blobs already match the parent and are not replaced. GitHub compare confirms only these five paths (+92/-1); each published blob was read back and matched.

| Path | New blob |
|---|---|
| src/Audio/SdlAudioPlayer.cpp | d0939b46002d244e334f785636fe24e05611a89e |
| src/Audio/AudioPcmPeak.h | fcfdfabf482614b8089e3c0558c923548a57186b |
| tests/AudioPlaybackTests.cpp | b4b40111c4476acbd323c486030533c503d56972 |
| tests/AudioPcmPeakTests.cpp | 6cd2f9adef3ff938ba29e4921449bc076b4e3043 |
| docs/embervale/06-development/AUDIO_FEEDBACK_IDENTITY_2026-12-14.md | de7641a07eed061233ec769bebe45ba259315b06 |

The new tree is a source reconciliation, **not** a native Git merge, new acceptance receipt, or production release. Native git ls-remote failed DNS on this run. The historical [story receipt](https://github.com/Adzffs/GameEngine/pull/70#issuecomment-7864183185) applies to the exact parent and older story probe; retain it unchanged. The prior #64 standalone peak test remains evidence for those exact helper/test blobs only. No new production compilation or playback was executed.

For a fresh integration sweep, fetch the new review branch and detach at the exact SHA, then from the #61 tooling checkout:

```sh
git clone --branch review/river-crossing-story-audio-2026-12-20 https://github.com/Adzffs/GameEngine.git embervale-review-story-audio
git -C embervale-review-story-audio checkout --detach 110fc118d413a6cbca7759439a42806764afa664
python tools/run_headless_review.py ../embervale-review-story-audio ../embervale-headless-evidence-story-audio 110fc118d413a6cbca7759439a42806764afa664 8d8e9cf23c6c8936a3ea43aceafce0e99c7bb850 --jobs 2
```

On a freshly configured and built SDL client, require the three audio tests AudioFeedbackTests, AudioPlaybackTests and AudioGraphicsTests in the inventory before executing them and the full suite. Run the standalone peak test as specified in the audio evidence file. Preserve the actual inventory, logs and skips, and distinguish physical-device listening from dummy-driver playback. Do not assume these tests pass on the new tree.

The latest #59 larger-batch probe (blob `ac4094d5c00decc5fcac0b96159f7bec7b576355`, commit `157aeb1337b43e67a187e5eef5475f1889041d7c`) remains a separate opt-in test on the original `791702e2` core. It is not yet natively verified. Do not retarget the exact-pin #70 acceptance runner or mix its results with the new review tree. Run the [paired 24-tonic experiment](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7875553337) on its documented pins first. #59's persistence codec and codec test differ from the combined parent; do not wholesale replace them with sibling blobs. #51 remains excluded as proposed lore.

Reviewed master `756d207d`, both roadmap versions, all 19 open PR file inventories and heads, both open issues, and recent #51/#59/#61/#64/#69/#70 discussions. All 19 reported mergeable against their own recorded bases at review; that does not establish a combined merge or test result. Decision: consolidate compatible source without opening a duplicate audio PR or changing #69's base, while leaving the ongoing balance experiment independent. Next: native fresh integration sweep, paired funding results and continuous starter-to-story journey; Windows, human pacing, actual audio and release gates stay open. No master, CI, paid assets, public announcements, canon or deployment changes.


### 20 December — require the PCM regression in the successor review receipt

Part of #52 / QA-002 / ART-004. [#71](https://github.com/Adzffs/GameEngine/pull/71) is now mergeable against its review-only base and registers AudioPcmPeakTests as headless/audio. Its exact successor source is commit `d4072b822878dde4d821a2cd5544a793324289b9`, tree `232748e995dd7af16bc1e6cc04f4910adf54329b`. The existing headless runner only required AudioFeedbackTests; a future missing PCM registration could therefore be silently omitted from a successful inventory. Add repeatable `--require-test NAME` and persist the complete sorted required set in the receipt. Additional names are unioned with the baseline, not substituted for it. Missing names stop before execution; disabled/skipped/failing tests remain nonpassing through the existing JUnit gate. Historical commands retain their baseline requirements.

From the #61 tooling checkout, use a fresh clone and a new evidence directory:

```sh
git clone --branch test/river-crossing-integrated-audio-peak-registration https://github.com/Adzffs/GameEngine.git embervale-review-pcm
git -C embervale-review-pcm checkout --detach d4072b822878dde4d821a2cd5544a793324289b9
python tools/run_headless_review.py ../embervale-review-pcm ../embervale-headless-evidence-pcm d4072b822878dde4d821a2cd5544a793324289b9 232748e995dd7af16bc1e6cc04f4910adf54329b --jobs 2 --require-test AudioPcmPeakTests
```

Require AudioPcmPeakTests in the receipt's required_tests, a blank missing_required list, and a passing named JUnit case before accepting this headless evidence. This does not establish SDL, Windows, human playthrough or production balance acceptance. Native fixture suite ran 25/25 with Git/CMake/CTest on Linux in normal Python (including missing, disabled, and repeated CLI extra names); the two exact modified file blob hashes match those published in [runner](https://github.com/Adzffs/GameEngine/commit/46ba7ae423627f4dd40fa9906ed8a70464b6bb26) and [tests](https://github.com/Adzffs/GameEngine/commit/24f0690548f0115ef03667c0b38f8e89b93f5e5a). The optimized repeat did not complete in the available execution window. Fresh native GitHub checkout still fails DNS, so full production build/test and new larger-batch Warden replays are pending. Reviewed master 756d207d, both roadmaps, all 20 open PR path inventories, #52/#53 and #51/#59/#61/#70/#71 discussions; no new Warden batch results. Preserve #51 proposed lore, #59 and #70 historical pins and #71 review delta. No runtime, CI, master or release changes.


### 20 December — retain real Python discovery evidence

Part of #52 / QA-002. On Python 3.13.5, an empty discovery returns nonzero, but a suite consisting solely of skipped tests returns zero. Older Python versions can also return zero for empty discovery. The headless acceptance runner now invokes the same unittest discovery pattern using a fresh interpreter and a counting TextTestResult. A passing Python step requires at least one actually successful test method as well as wasSuccessful(); legitimate mixed skips remain visible and do not alone fail the gate. A separate python-tests.json records discovered, run, successful, skipped, failures, errors, expected failures and unexpected successes. It is retained in the receipt when available; a zero exit without the evidence is refused. Skip counts may include subtests or class fixtures, so they are not subtracted from testsRun. This is an execution floor, not proof of complete Python test inventory or a sandbox against hostile test code.

[Runner](https://github.com/Adzffs/GameEngine/commit/b9a994675826371a3152fd7cbbba8011765e8702) and [regression additions](https://github.com/Adzffs/GameEngine/commit/2c44ca80db109d9e3f533447f5c8560ca01d4839) extend the existing #61 branch. Native disposable Git/CMake/CTest fixtures using the exact published runner blob 178200bcaa1c85bfdbc100a3d644248ba563bb78 passed five cases under normal and five under optimized Python: empty discovery, entirely skipped, mixed success/skip, ordinary failure with counts, and inherited optimization with an assertion failure. The fixture suite was a locally reconstructed focused subset; the complete published suite and actual game build were not executed here. The runner and test file replacements were read back. Native GitHub checkout still fails DNS. #59 larger-batch Warden evidence and #71 combined production regression remain outstanding; no roadmap gate closed. Master, runtime gameplay, CI and #51 proposed lore remain unchanged.


### 20 December — proposed story-clue footprint screen (not canon)

Part of #52, roadmap order 4 / W1–W2 (GAME-005, ART-002). The six locations in [#51's proposal](https://github.com/Adzffs/GameEngine/pull/51) are **review pins only**, not accepted lore, props, or quest changes. The proposal branch, tooling branch and [combined successor](https://github.com/Adzffs/GameEngine/commit/d4072b822878dde4d821a2cd5544a793324289b9) share exactly the same River Crossing map blob `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`. Use the existing geography plan and [read-only map](../../../content/worlds/river-crossing.blockout.json) before considering any decorative draft.

Run from the #61 checkout:

```sh
node tools/audit_story_clues.js content/worlds/river-crossing.blockout.json
node tests/test_story_clue_geography.js
```

The script checks each proposal pin, its centred 3×3 inspection square, and possible single-tile grass offsets within Manhattan distance two. It reserves authored entities, the player spawn, the full built workshop footprint and cardinal access to NPCs, resources and stations. Dirt/stone is a deliberately conservative road/yard warning, not a collision or route classification. No object is placed or moved.

| Pin | Exact terrain | Dirt/stone tiles in 3×3 | Reserved tiles in 3×3 | Review disposition |
|---|---|---:|---:|---|
| A (36,28) | Grass | 6 | 3 | Single-tile or wall-side visual only; keep Elia and bank access clear. |
| B (43,40) | Grass | 0 | 0 | First disposable landing cue candidate; water begins at x=45 on this row. No new crossing. |
| C (47,63) | Dirt | 9 | 0 | On the three-tile south approach: use surface wear or inspect single-tile grass offsets (47,61)/(47,65); do not block the causeway. |
| D (20,54) | Grass | 3 | 0 | Keep managed-woodland clutter off the nearby work path. |
| E (72,55) | Dirt | 9 | 0 | No eligible grass offset within two tiles; prefer surface soot or inspect an existing facade, not freestanding yard clutter. |
| F (82,73) | Dirt | 3 | 0 | Inspect off-trail grass at (81,73)/(83,73); avoid inducing an encounter just to read a clue. |

All six exact pins are free of the static reservations used by this screen. A centred 3×3 prop at A would overlap three protected tiles. C and E are entirely dirt/stone within the inspection square. These are design findings, not a proposal to change the coordinates or approve a particular artwork footprint.

The [NPC catalogue](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/src/NPC/NpcDefinitionDatabase.cpp) specifies Ashfang/Stoneback/Warden detection radii 4/3/5; [Distance.h](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/src/World/Distance.h) uses Manhattan distance. At F the static Ashfang anchor is 11 tiles away, giving seven tiles of clearance beyond its idle detection radius. The conservative screen includes each authored wander square; it does not simulate pursuit, line of sight, timing or a live player route. Detection values are pinned design inputs and must be reviewed against the catalogue if it changes. Do not use the result as a guarantee of safety.

Verification: 11 isolated JavaScript checks on the exact fetched map and the same function bodies published in [audit](https://github.com/Adzffs/GameEngine/commit/6705a3858d9b96b7ec80e438094313733b643146) and [tests](https://github.com/Adzffs/GameEngine/commit/4f6d3ebc1270f27775c81395af900c20c99bd07c). Checks include authored reservations and terrain, an approaching hostile, a new service conflict, map-edge clipping, duplicate/invalid pins and missing hazard rejection. Both files read back exactly. Native Node CLI and production Studio walkthrough remain unexecuted here; git ls-remote still fails DNS. Use a disposable no-save Studio draft only if the proposal is approved. Keep collision unchanged, run the existing geography audit and runtime validator, then observe return-to-bank recognition, crossing distinction and unintended aggro during uncoached navigation.

Reviewed master 756d207d, both roadmaps, all 20 open PR path inventories (including #51), #52/#53 and recent #59/#61/#71 evidence. Decision: add independent, read-only feasibility evidence to #61 rather than alter Burger's proposal or generate art during the pending integrated build. No new lore, assets, map, economy, quest, CI, master or release changes. The P0 combined native sweep, continuous starter-to-story replay and larger-batch Warden results remain outstanding. No roadmap task is closed by this screen.


### 20 December — native successor evidence and full SDL review command

Part of #52 / QA-002 / QA-003 / GAME-005 / ART-004 / REL-002. Supersedes the *pending native headless* statements above for the exact successor only. The contributor's [native #71 receipt](https://github.com/Adzffs/GameEngine/pull/71#issuecomment-7883798971) records commit `d4072b822878dde4d821a2cd5544a793324289b9`, tree `232748e995dd7af16bc1e6cc04f4910adf54329b`, with the earlier #61 runner `0a0845a`: 110/110 headless tests, 25 required names, 92/92 Python checks, 159 Markdown files / 2,323 links. The registered PCM test passed 65,536 encoding and six buffer checks. Five focused SDL checks (including the unavailable-driver test separately) passed on SDL 3.4.20. This is contributor-reported native evidence, not a rerun by this author; it does not cover the full SDL inventory, the newer Python-counting runner, Windows or listening on a physical device.

The [continuous starter-to-Fangs diagnostic](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7883762502) on the same core reached Heart active/0 on both normal tutorial routes without an interim reload: Torren 2,594 ticks / 25.94 nominal minutes; Nessa 3,166 / 31.66. Both were repeated with identical stage logs and private endpoint save/reload checks. This scratch-only continuation is not yet a committed replay or part of #70's exact historical acceptance. Nessa's supply-preparation interval was 676 ticks versus 193 for Torren (483 of the 572 total extra ticks). The result supports *measuring* Fangs plus the Heart handoff as a first-session endpoint, not silently changing #52's intended scope. Continuous Warden completion, larger-batch Warden experiments, human pacing and tutorial readability remain open; do not add disconnected timings to these totals.

**Decision:** prioritize the full automated SDL sweep before additional feature work. Extend the existing #61 runner with opt-in `--sdl-dir` rather than create another competing script or change CI. In client mode enable both SDL build options, remove the headless label restriction from discovery and execution, require 13 additional exact client/graphics names, and preserve the same inventory/JUnit identity and skip gates. Record the requested SDL config directory, test scope and dummy-driver environment; default headless mode remains unchanged. The SDL config path is not a cryptographic dependency pin. CTest's [JSON inventory and JUnit documentation](https://cmake.org/cmake/help/latest/manual/ctest.1.html) supports this approach. The [SDL migration guide](https://wiki.libsdl.org/SDL3/README-migration) explains legacy driver names as fallbacks: clear inherited renamed variables, set the legacy dummy variables, and preserve the existing per-test legacy AudioUnavailableTests override. This is deliberately a software/dummy test run, not a real-device claim.

From the updated #61 tools checkout, with a preinstalled SDL3 3.4.20 CMake package and Ninja on PATH (replace the example config path):

```sh
CMAKE_GENERATOR=Ninja python tools/run_headless_review.py ../embervale-review-pcm ../embervale-sdl-evidence-pcm d4072b822878dde4d821a2cd5544a793324289b9 232748e995dd7af16bc1e6cc04f4910adf54329b --jobs 2 --sdl-dir /absolute/path/to/SDL3/cmake --require-test AudioPcmPeakTests --require-test WorldArtPackagingIntegration
```

Use a clean detached checkout and create-only evidence directory. The packaging test is conditional on the Ninja generator; the extra required name prevents silently omitting it in this review. Preserve the build cache, exact dependency/compiler versions, full inventory, XML, Python counts and logs. If a registered test skips, report that scope as failed/incomplete instead of weakening the gate. This command is not a replacement for a separate native Windows Release extraction and recovery check.

Verification here: the exact [runner blob](https://github.com/Adzffs/GameEngine/commit/4c7e3b81b819d7f3960ec1f137240c0b4afd862c) `147fb8573f3a33f90ac8d5c3c1bde8bbfeb71760` was reconstructed locally and matched using git hash-object; Python syntax passed. Five focused native disposable Git/CMake/CTest fixture methods passed (four new methods from [test commit](https://github.com/Adzffs/GameEngine/commit/bf2440780c9bb8ee8d91f503c3b86746cf384b05), plus the existing headless success case): all labels and inherited-driver override, missing client registration, disabled registration, invalid SDL path, unchanged headless mode. Fixtures use fake package config and no SDL library. The full published fixture suite and actual production SDL command have not run here. Both updated blobs read back, all 13 names checked against pinned production CMake source. Native git ls-remote still fails DNS.

Reviewed master `756d207d`, #50 roadmap `aad4cfaa`, all 20 open PR path inventories and #52/#53, #51/#59/#61/#71 discussions. #61 reported not mergeable at review; do not merge or interpret this runner update as resolving mergeability. #51 remains separate proposed lore. No gameplay, map, canon, CI, spending, master or release changes. Next: obtain the full client receipt, reconcile conflicting sibling changes, integrate the continuous replay under review, and measure the Warden larger-batch route. Keep all roadmap and release gates open.


### 20 December — require the complete client presentation inventory

Part of #52 / QA-003 / GAME-005 / ART-003 / QA-005. Review of the pinned [successor CMake registrations](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/CMakeLists.txt) found that the full SDL gate explicitly required 13 names but could accept an inventory missing any of 18 other client/graphics checks. Checking reported JUnit names against the registered inventory alone cannot reveal a test never registered.

The [runner change](https://github.com/Adzffs/GameEngine/commit/0deb5c4ad2dff2f75c8e10d8c66fcf3c5ecbf8ac) now requires 31 client-specific names in addition to the 24 unchanged baseline headless requirements and explicitly requested extra names. The additional 18 cover:

- Player save presentation, usability, animation, woodcutting, mining, world art, melee, monsters, combat feedback, camera, retaliation, quest and crafting presentation (14 named graphics checks).
- All three character capture groups (cardinal, diagonal, actions); the production preview target requires SDL >= 3.4 with content tools and the client enabled.
- PublishedWorldClientLaunchTests, covering the published-world client handoff.

A missing preview target is now a failed full-client inventory rather than a silently narrower sweep. The previous full SDL command above still applies, including the explicit AudioPcmPeakTests and WorldArtPackagingIntegration requirements; the packaging check is Ninja-dependent. Use the pinned SDL 3.4.20 package or a compatible version meeting the preview requirement. Default headless mode, CI and historical receipts are unchanged. Correction to the earlier driver explanation: the pinned CMake unavailable-driver test uses SDL_AUDIODRIVER, the same key used for the runner's dummy audio default; the per-test environment replaces that default. The runner clears inherited alternate spellings.

Verification: all 18 added names matched the pinned CMake registrations, including the three generated group names, and the resulting set contains 31 distinct names. Four independently reconstructed native CMake/CTest 3.31.6 fixtures passed: complete inventory and JUnit, missing diagonal group, missing published-world launch, and disabled save graphics (CTest returned zero, but JUnit showed nonpassing). These were isolated fixtures, not execution of the complete published runner. Three corresponding [new regression methods](https://github.com/Adzffs/GameEngine/commit/fda44e042278e09942bb24e8f1433cc4f126247f) are committed but not yet run against the exact full runner. Both published files matched readback. Fresh git ls-remote still fails DNS; no new production headless/SDL results, Windows or human acceptance claimed.

Reviewed master 756d207d, both roadmaps, #50 status/backlog, all 20 open PR path inventories, #52/#53 and recent #51/#59/#61/#64/#70/#71 discussions. #61 was mergeable before this increment and GitHub reported non-mergeable immediately after the two writes; recheck before integration. Existing continuous replay and larger-batch Warden evidence remain the priority gameplay work, #51 proposed lore remains untouched. No runtime, master, CI, canon, economy or release changes; no gate closed.


### 20 December — isolate build and CTest concurrency for full SDL acceptance

Part of #52, roadmap order 1 / QA-002, QA-003, REL-002. The [new native Linux SDL receipt](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7890779468) on successor `d4072b822878dde4d821a2cd5544a793324289b9`, tree `232748e995dd7af16bc1e6cc04f4910adf54329b`, ran with SDL 3.4.20, build parallelism 8 and CTest parallelism 3. 141/142 passed, all 57 required names passed, but StarterJourneyReplayCliTests timed out at 90.02 s. **Correction:** the required-name inventory was complete; the timed-out starter test was itself required, so the complete required set was not passing. An isolated retry passed in 51.24 s on the same binaries. Python passed 92/92 and documentation checked 159 pages/2,323 links. All three character capture groups passed at the stock limit (146.78, 129.57, 71.46 s). Preserve the original failed full receipt and separate retry; do not combine them into a 142/142 pass or infer a proven timeout cause.

The [runner update](https://github.com/Adzffs/GameEngine/commit/66b53c3b6a2cd594c5a636938c132e40f6e7dad0) separates `--jobs` (build) from `--test-jobs` (CTest; default 1). Both must be positive and are recorded in the receipt; inherited CTEST_PARALLEL_LEVEL is removed from subprocess environments without mutating the parent. The CTest command explicitly supplies --parallel; see the [CTest CLI reference](https://cmake.org/cmake/help/latest/manual/ctest.1.html#run-tests). This makes the intended concurrency reproducible and reduces competing tests by default, not a guarantee against external CPU contention. No timeout, expected-name, skip or pass/fail rule changes. No automatic retry.

Use a new evidence directory with the preceding full SDL command and explicit `--test-jobs 1`. Keep the same source/dependency pins and required names; keep the earlier failed receipt intact. A clean single-run pass is still needed. If a serial full run times out, investigate that test and retain its logs rather than increase timeouts solely to obtain green status.

Verification: native CMake/CTest 3.31.6 disposable four-test fixture used an exclusive-directory contention probe. Inherited CTEST_PARALLEL_LEVEL=8 with the previous invocation failed (3/4 tests failed); removing the variable and passing --parallel 1 passed all 4; explicit --parallel 2 reproduced contention (1/4 failed). This demonstrates the scheduling control on a synthetic fixture, not the cause of the production timeout. [Three regression methods](https://github.com/Adzffs/GameEngine/commit/dc25cb363d2c51ae554246ec90e232f009b00063) cover inherited environment/serial defaults, explicit CLI parallelism, and nonpositive test-job rejection. They have not been executed against the complete runner in this environment. Both published code/test files matched readback. Fresh native git ls-remote still fails DNS; production compile and full SDL rerun not performed here.

Reviewed master 756d207d, both roadmap versions, #52/#53, 21 open PR changed-file inventories and recent #51/#59/#61/#72 discussions. Continue on the existing #61 tooling branch; #72's replay files and Burger's #51 lore remain untouched. The next P0 actions are an uninterrupted full client sweep, committed continuous replay and pinned integration reconciliation. No runtime, CI, economy, master, canon, spending or release gate changes.
