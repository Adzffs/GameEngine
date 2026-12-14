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
