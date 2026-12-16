# Testing, validation and evidence

**2D reference for the 3D client.** Run the [reference commands](../02-roadmap/LOW_POLY_3D.md#reproduce-the-baseline) before comparing presentation paths. The checker verifies recorded images, district reachability and optionally a fresh headless replay. [Native GPU and client checks](../02-roadmap/RELEASE_GATES.md#low-poly-3d-client) need separate evidence.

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
