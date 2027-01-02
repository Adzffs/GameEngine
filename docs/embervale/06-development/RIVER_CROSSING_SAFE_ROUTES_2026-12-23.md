# River Crossing hostile-envelope route audit — 23 December 2026

Scope: #52, GAME-002/003/005, STUDIO-051, QA-002; R3 and roadmap W1. Review-only child of #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`. Default master remains `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed 28 open PRs, issues #52/#53, master and consolidated roadmaps, consolidated backlog, and #51's proposed clue locations. #51 is unchanged and not adopted as canon; #81 validates spawn inputs, not route safety.

## Decision

Before placing landmarks or changing collision, extend the existing geography diagnostic to compare ordinary shortest paths with routes that avoid hostile home leash envelopes. The current engine's [MonsterAISystem](../../../src/AI/MonsterAISystem.cpp) limits valid targets by distance to the original spawn; the [definition catalogue](../../../src/NPC/NpcDefinitionDatabase.cpp) supplies Ashfang 7, Stoneback 6, Warden 8, and the [distance helper](../../../src/World/Distance.h) uses Manhattan distance. The passive Mossling is not an automatic aggro hazard. The screen excludes whole leash diamonds even if actual detection would be smaller. It also applies conservative diagonal corner clearance to the excluded tiles. This is a pinned design diagnostic, not a general validator or live AI simulation. Unknown monster definitions fail closed. No new lore, map tiles, collision, NPCs, prices, assets or runtime behavior.

## Evidence

Baseline: 312 tiles in the union of three hostile leash envelopes, including any non-walkable tiles. Targets are all 18 resources, six friendly NPCs and three stations, measured from fresh spawn to a cardinal approach. Routes are optimistic static movement steps, not elapsed time. A null safe route indicates no route under this conservative model; a null ordinary route indicates ordinary disconnection.

| Crossing state | Safe targets | Maximum extra steps among reachable targets |
|---|---:|---:|
| open | 27/27 | 0 |
| northClosed | 27/27 | 0 |
| southClosed | 27/27 | 0 |
| bothClosed | 16/27 | 0 |

The authored and published maps returned identical safety results. Existing five funding checks plus twelve new checks passed by executing the exact JavaScript source and test in an isolated V8 environment with the two exact GitHub JSON inputs and a restricted require shim (not a native Node checkout). The new cases cover crossing redundancy, threatened service, threatened spawn, unknown definition and publication parity. Native Node, integrated runtime AI, actual route selection, pursuit/retreat, player recognition and visual/device acceptance remain unverified. The audit does not guarantee that default click-to-move chooses a safe path. It does not model dynamic collision, NPC movement, retaliation or interactions beyond the static cardinal approach.

## Next steps

Run `node tests/test_river_crossing_geography.js` from a clean candidate and `node tools/audit_river_crossing_geography.js content/worlds/river-crossing.blockout.json` after each proposed terrain/placement edit. Inspect the returned per-target distances and detours, then walk arrival, both crossings, workshop and quarry in a disposable session. Keep the two routes and 27 services reachable, and use existing W1 cues for the visual pass. No backlog or release gate is closed.

## 06:00 QA follow-up — malformed draft geometry

Reviewed default master `756d207d2715360289841c0b59c1b92e35f62670`, #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`, 29 open PR summaries and both open issues. #51 remains proposed lore. The prior #82 audit flattened coordinates before checking bounds; e.g. x=100 could alias x=0 on the next row. Oversized building footprints could also enter huge loops before any rejection. Reject malformed geometry up front: exact string terrain rows, integer ground positions, unique nonempty IDs, 4096 placement and 64 building caps, and bounded interior-door building geometry from [starter import](STARTER_WORLD_IMPORT.md) and [ADR-020](../07-decisions/ADR_020_STATIC_BUILDING_SHELLS.md). No collision/map/content changes. The audit intentionally retains overlapping-position synthetic hazard probes; full placement/footprint validity still belongs to the native validator.

Verification: 35 check invocations (5 funding, 12 safety, 18 malformed geometry) passed in isolated V8 using the exact proposed JS source/tests and fetched authored/published inputs. Entire audit output was byte-identical after JSON serialization to the previous implementation for both maps. Native Git ls-remote failed DNS again; native Node, full runtime importer and in-game behavior remain unverified. QA-002 and W1 remain in progress; no gate closed. Next: run native geography regression and runtime world validation on the consolidated candidate, then apply the visual landmark pass without changing essential route access.

## 08:00 environmental identity draft — visible terrain rather than new lore

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`, 29 open PR summaries, both issues, both roadmap/backlog versions, and #51. The latter remains unapproved lore. This is a sibling authoring draft, not a replacement for the current canonical or published world.

[Landmark draft](../../../content/worlds/river-crossing.landmark-draft.json) advances the snapshot revision from 1 to 2. It reuses the existing stone ground material to distinguish the northern causeway from the dirt southern causeway and to visually mark the outdoor workshop frontage. The environmental reading is a more maintained northern crossing and a hard-wearing working yard, not established historical canon.

| Area | Inclusive coordinates | Change |
|---|---|---|
| North causeway and approaches | x=44..58, y=29..31 | 45 dirt tiles to stone |
| Workshop frontage | x=66..75, y=52..54 | 30 dirt tiles to stone |
| South crossing, all other terrain, placements and buildings | unchanged | none |

Both materials are walkable in [Tile.cpp](../../../src/World/Tile/Tile.cpp). No new asset, collision, elevation, prop, NPC, resource, quest, save schema, published manifest or default launcher changes. This is the first small reversible W1 presentation experiment; not a claim of improved player recognition. Do not overwrite the canonical map or share a persistent save with a different world revision.

Open the sibling JSON in Studio, or from a compatible built checkout run:

```powershell
.\build-client\GameEngine.exe --world content\worlds\river-crossing.landmark-draft.json --profile fresh --no-save
```

Generate a disposable overview using the existing renderer (choose an unused output path):

```sh
python tools/render_world_overview.py content/worlds/river-crossing.landmark-draft.json river-crossing-landmark-review.svg --title "River Crossing landmark draft"
```

Evidence: 7 new checks plus the prior 35 reported check cases passed using exact fetched JS and map inputs in isolated V8. Entire static audit matches both canonical and published inputs, including 9,273/9,273 walkable/reachable tiles, safe service counts 27/27/27/16, funding distances and Mossling placement probes. All 75 changes are dirt-to-stone within the two rectangles, and nonvisual fields are identical except revision. Native Git ls-remote again failed DNS; native Node checkout, importer, actual rendering, recognition and live navigation are not verified. The new sibling is not published. GAME-002/003/005, W1, ART-002 and QA-002 remain open. Next: compare actual visuals at game scale and record whether a fresh player can tell crossings apart; if not, add distinctive existing-kit props only after checking sightlines and approaches. No release gate closed.

## 10:00 geography follow-up — connect the working and records frontages

Reviewed default master `756d207d2715360289841c0b59c1b92e35f62670`, #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`, 29 open PR summaries, both open issues, master and consolidated roadmaps/backlogs, and #51's proposed clue locations. #51 remains separate and unapproved. The existing [W1 research](playtest-research-2026-12-10/interface-and-world.md#w1-make-the-existing-route-readable) specifically calls for a clear bank approach and a connected workshop door, yard and station approaches. The revision-2 draft paved the frontage but left a grass gap between it and the door and two stations. Address these immediate visual connectors using the existing stone tile, not new props or story clues.

| Inclusive coordinates | Additional changes | Purpose |
|---|---:|---|
| x=32..34, y=28; (33,27) | 4 | Bank apron meets the dirt north road at (33,29). |
| x=68..70, y=49 | 3 | Workshop doorway apron south of the existing door (69,48). |
| x=68..73, y=50..51 | 12 | Connect the station ground and cardinal approach tiles (68,51) and (73,51) to the existing frontage. |

The review-only sibling advances to revision 3: 19 new grass/dirt-to-stone tiles, 94 total changes versus canonical, with all prior crossing changes preserved. This improves the intended visual connection, not movement speed or collision. The bank and station objects retain their exact IDs/positions; water, buildings, actor homes, resources, region identity, quests, canonical and published worlds remain unchanged. The narrow door apron widens into the yard rather than paving the whole district. No new historical interpretation is implied.

Verification: 47 actual check invocations passed in isolated V8 using the exact proposed JS and fetched JSON (5 funding, 12 safety, 18 malformed geometry, 12 landmark). Static audit equality to canonical and published maps includes 9,273 reachable tiles and safe service counts 27/27/27/16. The map JSON was parsed and all nonvisual fields compared; the two new paved connections and exact allowed change counts are checked. Native Git ls-remote still fails DNS; native Node is present but full checkout, importer, live route choice and rendering remain unverified. No release gate closed. GAME-002/003, ART-002, W1, QA-002 remain open. Next: compare actual player-scale screenshots of bank approach and workshop door/yard; check both station interactions and return to the north road from a disposable fresh session. Do not add collision, replace the canonical world, or adopt proposed lore before review.

## 14:00 art review — matched native renderer capture plan

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`, 29 open PR summaries, both outstanding issues, both roadmap/backlog versions and #51 (unapproved lore). #80's funding work remains separate. Existing [contextual variation](WORLD_VARIATION_2026-11-19.md) already implements grass, flowers, reeds, leaf litter, worn paths and building condition. Do not duplicate it or add unreviewed props before observing the actual landmark draft. The W1/W2 research calls for cues that work at normal game scale, not just an overview.

Added [capture planner](../../../tools/plan_river_crossing_captures.js) and [focused checks](../../../tests/test_river_crossing_capture_plan.js). The planner produces 24 argument-vector commands (12 matched pairs) for the existing `EmbervaleRenderPreview` executable, using precisely the same focus, zoom and depletion flags for both maps. It checks schema, extent, unchanged non-terrain fields, row symbols and static focus legality for these fixtures. It is a narrow terrain-only comparison, not a native importer or general snapshot validator. It writes no files; its JSON identifies both inputs by SHA-256 and explicitly says planned-not-rendered. The caller creates a new output folder and executes the commands; no existing capture directory is accepted by the planner.

| Scene | Focus | Review criterion |
|---|---|---|
| Arrival | 5,28 | First route and guide are visible at normal scale |
| Bank / detail | 33,29 | Apron, chest, clear approach; compare at 1 and 1.5 zoom |
| North and south crossings | 51,30 / 51,63 | Surface contrast and continuous bank edges |
| Workshop yard / interior | 69,51 / 69,47 | Connected door and station yard; inspect roof cutaway and repairs |
| Woodland / depleted | 23,59 | Existing clustered vegetation and leaf litter, including stump state |
| Mossling clearing | 27,65 | Visible creature, clear ground and retreat |
| Quarry / depleted | 87,57 | Distinct rough ground, ore and rubble |

From the pinned candidate checkout (PowerShell example; choose a previously unused output directory and retain the JSON separately):

```powershell
node tests/test_river_crossing_capture_plan.js
cmake --build build-client --target EmbervaleRenderPreview
$plan = node tools/plan_river_crossing_captures.js build-client/EmbervaleRenderPreview.exe river-crossing-art-review | ConvertFrom-Json
if ($LASTEXITCODE -ne 0 -or $plan.status -ne 'planned-not-rendered') { throw 'Capture plan failed' }
New-Item -ItemType Directory -Path $plan.output -ErrorAction Stop | Out-Null
Push-Location $plan.cwd
try {
    foreach ($job in $plan.commands) {
        $exe = $job.argv[0]
        $arguments = @($job.argv | Select-Object -Skip 1)
        & $exe @arguments
        if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $job.argv[2] -PathType Leaf)) {
            throw "Capture failed: $($job.scene) / $($job.variant)"
        }
    }
} finally { Pop-Location }
```

Keep the exact executable/build commit and assets with the eventual evidence; the generated plan is not a capture receipt. Review pairs at normal size first. Inspect the detail pairs for edge seams, roof/cutaway, clutter and station silhouettes. If crossing or bank cues are still unclear, make a narrowly scoped presentation change and repeat the same fixtures. Static screenshots cannot prove navigation, targeting, GPU performance or recognition by a fresh player.

Evidence: twelve focused check invocations passed in isolated V8 using the exact published script's exported planner, exact test source and both fetched snapshots (baseline blob `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`; draft blob `8f10150f74bc19f543e64a4483efcf6db0b2aa3a`). All 24 planned output names are unique; all pairs share options; malformed rows, changed geometry and blocked focus probes reject. Both committed source files were read back and matched. Native Git ls-remote again failed DNS. Native Node CLI, actual PNGs, SDL importer, live interactions and visual acceptance were not run. No production art, layout, runtime or lore changes in this follow-up. W1/W2, ART-002/004, GAME-002/003/005 and QA-005 remain open; no release gate closed.


## 16:00 tooling follow-up — bounded capture execution and receipts

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 base `a5f297d0751d503e7dda5f58c3bab3384737661a`, #82 at `d3b0c8e194729091bd8907ef6879f30e161dad25`, 29 open PR summaries, both open issues, default and candidate roadmap/backlog, and #51 (unapproved lore). #80 and #81 remain independent. Roadmap order 1 native recovery is still blocked here by the unavailable checkout; improve the already scoped W1 review workflow without introducing additional draft PRs or changing authored terrain.

The [capture runner](../../../tools/run_river_crossing_captures.js) replaces the manual 24-command loop as an optional review workflow. It invokes the existing planner locally (never executes a supplied saved plan), creates a new output directory exclusively, runs each renderer with a two-minute process timeout and no shell, checks the expected output path and 1280x720 PNG header/footer, and emits a JSON inventory with SHA-256 of the executable, both maps and each image only after all 24 jobs succeed. Inputs are checked before and after collection; files are rechecked at the end. Failures retain the partial directory and emit no success inventory. Run against a trusted, stable local build and asset checkout; hashes do not attest to build provenance or immutable assets. The PNG checks are intentionally shallow, not full decoding, CRC validation or visual acceptance. A receipt does not establish player recognition, performance or gameplay.

From the review checkout, with a built renderer and a new output directory, run:

```powershell
node tests/test_river_crossing_capture_run.js
node tools/run_river_crossing_captures.js build-client/EmbervaleRenderPreview.exe river-crossing-art-review-2 > river-crossing-art-review-2.receipt.json
if ($LASTEXITCODE -ne 0) { throw 'Capture collection failed; retain partial output but do not use the receipt' }
```

Keep the receipt outside the capture directory. Record the exact checkout, build and assets separately and inspect the paired images; do not promote the draft automatically.

Verification: 12 focused fixtures passed under native Node v22.16.0 in a temporary directory using an injected fake renderer and synthetic PNG header/footer data. The two tested source blob hashes were matched to GitHub before publication. Covered success inventory, existing directory, stale/changed map, wrong output path, nonzero status, timeout, missing output, bad header/size, wrong dimensions, unexpected files and changed earlier image. Git ls-remote again failed DNS. Full checkout, actual planner/runner CLI integration, renderer execution, real PNG decoding, and visual/runtime acceptance remain unverified. GAME-002/005, W1/W2, ART-002 and QA-005 remain open; no gate closed. No changes to CI, production maps, runtime, art, or lore.


## 24 December 10:00 geography follow-up — distinguish safe shortest paths from risky ties

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 `8891d0faab330dbd3f71a659ac29331c892a207b`, #82 `942c98813d030056349a8a38fd945827738d7ec1`, 29 open PR summaries, both open issues, both roadmap/backlog versions and #51 at `a0972bfa236cb1cf664f4149e08208695cc910c1` (unapproved lore). #81's content checks do not touch these files; the #74 geography source and test blobs are unchanged from the #82 base pin. The earlier equal-distance result establishes existence of a safe route, not that ordinary click-to-move will choose it.

The existing read-only audit now adds `shortestRisk` per service and crossing scenario. Scan the ordinary BFS layers in discovery order and propagate possible envelope contact across every legal predecessor at distance minus one. Treat diagonal flank contact as risky under the same conservative corner rule used by the safe search. Classifications: `all-safe` (all ordinary shortest paths meet this screen), `mixed` (safe and risky shortest paths coexist), `none-safe` (no safe path of ordinary shortest length, even if a longer safe path exists), `unreachable` (no ordinary route). This is a graph diagnostic, not a claim about engine path ordering or live aggro.

| Crossing state | All-safe | Mixed | None-safe | Unreachable |
|---|---:|---:|---:|---:|
| Open | 25 | 2 | 0 | 0 |
| North closed | 25 | 2 | 0 | 0 |
| South closed | 27 | 0 | 0 | 0 |
| Both closed | 16 | 0 | 0 | 11 |

The two mixed targets are `resource.coal_rock.001` and `resource.iron_rock.001`; a safe route of equal shortest length exists. The northern crossing-only scenario has no mixed service targets. This suggests prioritising actual route-choice and retreat probes for those two quarry nodes, not blocking the south crossing or relocating monsters on static evidence alone.

Verification: the complete existing geography test script plus eight new risk assertions executed in isolated V8 with exact fetched authored, published and landmark JSON inputs (the script reports 55 checks). All passed, and removing the new field yields exactly the previous serialized audit for all three maps. Native Git ls-remote failed DNS in this run; native Node checkout, actual C++ route selection, importer, renderer, dynamic occupancy and encounter safety remain unverified. No world, asset, lore, runtime, CI or release changes. GAME-002/003/005, STUDIO-051, W1 and QA-002 remain open. Next: compare actual movement paths to the two named resources and back to the workshop under both crossing choices on a disposable fresh session; use the existing paired renderer plan for readability. No gate closed.


## 25 December 08:00 — optional story viewing routes

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 `a2d60128774880b88661ae1237e8d89ff5604ee7`, #81 `ceecfb169aae9550d74b1b6c64c141d2db1da2b7`, #82 `927cd2958a688850d8e14846de1cb4fe491696f9`, 29 open PRs, both open issues, default and candidate roadmaps/backlogs and [#51 at a0972bf](https://github.com/Adzffs/GameEngine/commit/a0972bfa236cb1cf664f4149e08208695cc910c1). The existing #51 brief checks point clearance but not approach connectivity. Extend the separate #82 read-only design audit to cover its exact B/C/F **viewing** positions (not decoration footprints); no dependency on adopting the proposed history, quests or props. Issue #52 requires optional exploration without forced combat; the native acceptance of #74/#81 remains higher priority but fresh checkout again fails DNS.

| Crossing state | B (42,40) | C (47,63) | F (82,71) |
|---|---|---|---|
| open | 37/37 (all-safe) | 42/42 (all-safe) | 77/77 (all-safe) |
| northClosed | 37/37 (all-safe) | 42/42 (all-safe) | 77/77 (all-safe) |
| southClosed | 37/37 (all-safe) | 42/42 (all-safe) | 90/90 (all-safe) |
| bothClosed | 37/37 (all-safe) | 42/42 (all-safe) | unreachable |

Cells show ordinary/screened shortest movement steps and the existing shortest-path risk classification from player spawn. These are graph distances, not ticks, actual click-to-move choices or live combat predictions. In the static undirected model a route can be reversed; this does not certify live retreat or safety after hostility, dynamic occupancy, or a change of view/decoration location. No service totals are changed. Both-closed is diagnostic only. Use these exact three targets for subsequent uncoached optional clue navigation and retreat observations; if any mixed paths occur, observe actual route choice rather than assuming a safe shortest path is selected. Do not install decorations or change dialogue until the proposed environmental pass is reviewed.

Verification: 64 actual check invocations passed in isolated V8 using the exact fetched test source with the new checks, original tool and all three exact snapshots (canonical/published blob `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`; review draft `8f10150f74bc19f543e64a4483efcf6db0b2aa3a`). Full old serialized audit preserved for all three after removing only the new `clueViews` fields; all three new reports identical. Nine added checks include the three crossing states, isolated eastern view, moved hostile, blocked viewing tile, unsafe spawn and unchanged service accounting. Native Git DNS failed; native Node checkout, production importer, live route choice, prop visibility and actual gameplay remain unverified. No paid assets, canon, map, runtime, save, CI or release changes. GAME-002/003/005/007, W1, STUDIO-051 and QA-002 remain open; no release gate closed.

## 25 December 10:00 — local quarry and workshop legs

Reviewed default master `756d207d2715360289841c0b59c1b92e35f62670`, #74 `a2d6012`, #81 `ceecfb1`, #82 `338e44b`, #51 `a0972bf`, #79 `081dc99`, #80 `1bc8d8a`, 29 open PR titles, two open issues and the master/candidate roadmap and backlog. Checked seven relevant changed-file inventories; #74 contains the earlier geography tool/test, #82 owns the incremental audit; no other inspected PR modifies these paths. The priority remains native integration and save safety; Git ls-remote again failed DNS, so advance a non-runtime geography diagnostic on the existing review branch.

The spawn-centred screen cannot answer the repeated ore-to-workshop movement question. Add a multi-source breadth-first search from every legal cardinal furnace approach, once for ordinary and once for conservative screened connectivity in each crossing scenario. No runtime pathfinding, map or catalogue changes.

| Local leg (either direction in the static graph) | Ordinary / screened movement steps |
|---|---:|
| Authored copper 000010 – furnace | 18 / 18 |
| Authored tin 000011 – furnace | 21 / 21 |
| Coal 001 – furnace | 25 / 25 |
| Copper 001 – furnace | 14 / 14 |
| Iron 001 – furnace | 21 / 21 |
| Tin 001 – furnace | 17 / 17 |
| Furnace – crafting table | 3 / 3 |

All four crossing scenarios and all three exact snapshots agree. Both crossings closed isolates the eastern workshop from spawn but does not break these local legs. Equal minima establish existence, not that every shortest path avoids the envelope; independent best approach pairs are not additive as a continuous journey, and do not include gathering time, occupancy, runtime route selection or attacks. Do not infer economy changes or actual elapsed ticks. The earlier mixed spawn-to-quarry paths remain unchanged.

Verification: 76 actual check invocations executed successfully in isolated V8, including 12 new checks for exact leg distances, four closure states, independent unsafe western spawn, an entirely threatened furnace and a furnace with all approaches blocked. All three complete reports identical; removing only workshopLegs reproduces the old full reports exactly. Native Git checkout, Node CLI, production importer, runtime routing, rendering, Windows and uncoached acceptance remain unverified. GAME-002/003/004/005, STUDIO-051/054, QA-002 remain open. Next: on a pinned disposable native session capture actual approach tiles and movement ticks for copper/tin to furnace and furnace to crafting table, then coal/iron return routes; compare observed path and danger rather than treating these optimistic minima as acceptance. No spending, runtime, map, lore, save, CI or release change. No gate closed.

## 28 December 10:00 — classify repeated workshop route ties

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 `99fd601`, #81 `771e7c3`, #82 `4debfee`, #51 `a0972bf`, 29 open PR summaries and changed-file inventories, two open issues, and default/candidate roadmap and backlog. #61 and #74 contain the earlier geography audit; #82 owns the incremental route work. #51 remains unapproved lore. Native Git ls-remote again failed DNS. Higher-priority integrated native acceptance and save recovery remain pending.

Reuse the existing shortest-path risk propagation for the multi-source furnace search. A risky source approach is marked at distance zero; a risky shortest predecessor or diagonal flank propagates risk. This distinguishes all-safe, mixed, none-safe and unreachable local legs without changing the map or runtime. All seven canonical local legs are all-safe under the conservative static screen in each of four crossing scenarios (28/28 classifications); this also holds in the published and landmark snapshots. Existing spawn-to-quarry mixed classifications are unchanged. Synthetic moved-hostile probes distinguish mixed ties, unsafe starts and blocked approaches. No new lore or placements are adopted.

Verification: 82 actual check invocations passed in isolated V8 using fetched exact source and three world inputs, including six new checks. All three full reports match; deleting only the new local shortestRisk fields reproduces the previous report exactly for each map. Native Node CLI, live path selection, combat, actual approach tiles, rendering and integrated game acceptance remain unverified. Static minima are not journey timings and cannot guarantee safe live retreat. GAME-002/003/004/005, W1, STUDIO-051/054 and QA-002 remain open. Next: run the native geography test and observe actual ore-to-furnace and furnace-to-table paths in a disposable integrated session. No runtime, map, art, canon, save, CI, spending or release changes.


## 29 December 08:00 — optional narrative stop detours

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 `0fdd9ed1bf73c2479ea2621643157d98cd336eb1`, #82 `1050dbd3171383cc569278698c8faae2495185ad`, #51 `a0972bfa236cb1cf664f4149e08208695cc910c1`, both roadmap/backlog versions, 29 open PR inventories and two open issues. Higher-priority native integration remains blocked by Git DNS. #51 remains proposed lore; #82 owns this read-only diagnostic, not runtime geography or canon.

A safe view from spawn does not establish whether the cue interrupts a useful working route. Add `clueLegs` to each existing crossing scenario: compare the screened direct minimum between legal cardinal approaches with the screened minimum via the exact proposal view. Both halves meet at that same vertex, so the via distance is a valid graph bound rather than a sum of incompatible independent service approaches. Missing endpoints or disconnected paths return null; a blocked optional stop does not invalidate the direct service path. The chosen service pairs are illustrative design probes, not a mandatory quest order or a claim about actual player behavior.

| Cue and illustrative leg | Direct / via, open | Extra, north closed | Extra, south closed | Extra, both closed |
|---|---:|---:|---:|---:|
| B old landing: bank → Nessa | 22 / 37 | 15 | 15 | 15 |
| C repair verge: Nessa → furnace | 51 / 51 | 0 | 32 | unreachable |
| F quarry boundary: copper 001 → furnace | 14 / 30 | 16 | 16 | 16 |

All distances are movement steps in the existing conservative static graph, not elapsed ticks, click-to-move choices, detection predictions or required detours. The three exact maps agree. C can fit an ordinary shortest screened working route when the southern crossing is open; it is the best first passive environmental cue to observe. B and F should remain optional exploration and not required journal objectives. In particular, F is a local eastern route even with both crossings closed, which does not imply reachability from the western spawn. Do not infer that players will actually choose the C viewing tile or see any cue; no props are installed.

Verification: 92 actual check invocations passed in isolated V8 using the fetched exact source, augmented test module and canonical/published map blob `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508` and landmark draft blob `8f10150f74bc19f543e64a4483efcf6db0b2aa3a`. Ten new checks cover the open/closure distances, disconnected routes, nonnegative detours, wet/hostile views, missing exact copper endpoint and independence from an unsafe spawn. Removing only the new clueLegs fields reproduces the previous full reports on all three maps. Native Git ls-remote failed DNS; Node CLI, actual engine route selection, visual recognition, importer and uncoached play remain unverified. GAME-002/003/005/007, W1/W2, STUDIO-051 and QA-002 remain open. Next: native acceptance first; then observe whether an uncoached player naturally passes the C view on the southern working route, compare B/F as optional stops, and retain the no-clue control. No runtime, map, canon, save, CI, spending or release changes.


## 29 December 10:00 — distinguish optional shortest visits from unavoidable ones

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #74 `0fdd9ed1bf73c2479ea2621643157d98cd336eb1`, #82 `44eadbd774ea08caa1937dcd52872c507e8a55ae`, #51 `a0972bfa236cb1cf664f4149e08208695cc910c1`, both roadmap/backlog versions, 29 open PR inventories and two issues. #74/#61 contain earlier geography work; #82 owns this incremental diagnostic. #51 remains proposed lore. Native Git checkout again failed DNS, so integrated gameplay and Windows recovery remain first priority.

The zero-detour result for C does not establish that every equally short route passes its exact view. For each screened leg, calculate a third minimum, `withoutViewSteps`, using the existing breadth-first search with that one destination/source vertex excluded from visits. Do not change diagonal flank clearance: a view is not a wall. Classify `shortestVisit` as all, some, none or unreachable by comparing direct, via and avoiding minima. This is a static exact-tile diagnostic, not a visibility cone, route likelihood or live movement prediction.

| Crossing state | B | C | F |
|---|---|---|---|
| Open | none | some (51 via / 51 avoiding) | none |
| North closed | none | some (51 / 51) | none |
| South closed | none | none (91 via / 59 avoiding) | none |
| Both closed | none | unreachable | none |

All three exact snapshots agree. The repair verge is a reasonable first passive storytelling candidate, but a shortest route can miss it at no extra cost; observe natural camera-scale recognition rather than treating the cue as guaranteed or forcing a detour. Do not relocate or install props on this evidence alone.

Verification: 100 check invocations passed in isolated V8, including eight new checks for mixed visit ties, off-shortest and disconnected cases, blocked/hostile views, missing endpoints and a synthetic unavoidable sole approach. Removing only the two new fields reproduces the previous complete reports for all three exact snapshots. Native Node CLI, importer, actual route choice, player-scale visibility and integrated gameplay remain unverified. GAME-002/003/005/007, W1/W2, STUDIO-051 and QA-002 remain open; no gate closed. Next: native verification, then paired C cue/no-cue observation at real game scale with unconstrained route choice. No map, runtime, canon, save, CI, spending or release changes.


## 30 December 10:00 — expose individual service approaches

Reviewed default branch master, roadmap/backlog on master and #82, 34 open PR summaries and their changed-file inventories, two open issues, recent default history, #51 proposed lore and #88 map/minimap work. #61/#74 contain earlier geography tests; continue #82 only. Git ls-remote again failed DNS; full native baseline and Windows recovery remain P0.

The best safe route to a service does not mean every interaction tile is safe. Extend each spawn-centred target with cardinal approach coordinates and independent ordinary/screened distances (null means unreachable in that graph). Reuse existing BFS results; no new searches or changes to traversal. This supports recording the actual approach tile during a future playtest rather than comparing only a service-wide minimum. [The Level Design Book: Wayfinding](https://book.leveldesignbook.com/process/blockout/wayfinding) motivates checking navigation choices, not forcing a single critical path.

| Crossing state | Legal service approaches | Ordinary reachable | Screened reachable |
|---|---:|---:|---:|
| Open | 108 | 108 | 108 |
| North closed | 108 | 108 | 108 |
| South closed | 108 | 108 | 108 |
| Both closed | 108 | 64 | 64 |

All three exact snapshot inputs agree (canonical and published blob 7b6bb74b8fed3b92117cd38a50b89ec84d0aa508; landmark draft 8f10150f74bc19f543e64a4483efcf6db0b2aa3a). A synthetic hostile home at (21,25) leaves the guide's best route all-safe (8 steps), but its east approach (15,25) has ordinary distance 10 and no screened route. Three other approaches remain screened reachable. This demonstrates why the added detail matters without asserting the synthetic placement is a valid production map.

Verification: 323 actual check invocations passed executing the complete fetched test module with the changed source and exact JSON inputs in isolated V8 (custom require shim; not native Node CLI). Removing only approaches reproduces the previous complete reports on all three maps. No runtime, world, lore, save, CI or release changes. Static terrain, cardinal approaches, conservative leash and diagonal clearance only; no prediction of controller approach selection, detection, occupancy or timing. GAME-002/003/005/006, STUDIO-051 and QA-002 remain open. Next: native acceptance first, then record actual approach coordinates on both crossings and compare with these per-tile distances; do not add forced detours or adopt #51 canon on this evidence.


## 31 December 10:00 — classify shortest-path risk at individual approaches

Scope: #52, GAME-002/003/005/006, STUDIO-051 and QA-002. Inspected master `756d207d2715360289841c0b59c1b92e35f62670`, default and #88 roadmap/backlog, eight recent default commits, 35 open PR summaries, both open issues, and Burger's #51 proposal. Targeted changed-file inventories for #51/#61/#74/#80/#81/#82/#88/#89 confirm that #82 owns this incremental diagnostic; #61 and #74 contain earlier versions and #51 is not approved canon. Continue this existing review-only branch rather than adding a competing PR. Native Git lookup failed DNS; integrated baseline and Windows recovery remain first priority.

Each legal cardinal service approach now has its own `shortestRisk` classification, using the already computed ordinary and screened distances and risky-shortest-path propagation. No additional searches, path selection rules or map edits. Equal distances alone cannot distinguish an entirely screened set of shortest paths from mixed ties. A service-wide classification can also conceal risk at a longer, nonminimal approach.

| Crossing state | All-safe | Mixed | None-safe | Unreachable |
|---|---:|---:|---:|---:|
| Open | 101 | 7 | 0 | 0 |
| North closed | 101 | 7 | 0 | 0 |
| South closed | 108 | 0 | 0 | 0 |
| Both closed | 64 | 0 | 0 | 44 |

In both open and north-closed scenarios, mixed approaches belong to coal 001 (94,69; 95,68; 95,70; 96,69) and iron 001 (90,68; 91,69; 92,68). The fourth iron approach is all-safe. This is a conservative leash and diagonal-flank screen, not evidence of a live attack, route selection, or a need to move resources. Record actual interaction tiles and chosen routes during native play; do not force a specific route from the static result.

Verification: 323 baseline check invocations passed on the previous source; augmented test against previous source stopped at the first missing individual classification; 547 check invocations passed on the modified source (224 additional). Used isolated V8 and an explicit require shim for the complete fetched test module and three JSON snapshots (canonical/published blob 7b6bb74b8fed3b92117cd38a50b89ec84d0aa508; landmark blob 8f10150f74bc19f543e64a4483efcf6db0b2aa3a). All three reports match, and removing only the new approach risk fields reproduces each previous complete report exactly. Native Node CLI, runtime importer, actual routing, renderer, Windows and uncoached gameplay not exercised. No runtime/map/lore/save/CI/spending/deployment changes or gate promotion. Next: frozen native acceptance, then record approach/path selections at the quarry and verify observed risk and retreat; GAME-006 remains planned.


## 1 January 2027 10:00 — screen individual return routes to the bank

GAME-002/003/005/006, STUDIO-051, QA-002; issue #52. Master 756d207d2715360289841c0b59c1b92e35f62670, eight recent default commits, both default and #88 roadmap/backlog versions, 35 open PR summaries and two open issues inspected. #88 now reports mergeable but remains draft; its native acceptance is still unverified. Reviewed #51 (unapproved Burger worldbuilding), #61/#74/#80/#81/#82/#88/#89 path inventories. #82 owns this diagnostic; do not overwrite #88's older shared ancestor or introduce another competing PR. Direct Burger dot conversation lookup unavailable.

The existing spawn-based safety screen cannot establish a safe return to storage from the actual tile chosen at a service. Add a reverse multi-source search from all bank approaches to the static undirected movement graph, with the same diagonal and hostile-leash rules. Report each originating legal interaction tile, its ordinary and screened minimum and whether all/some/no shortest routes are screened. Exclude the bank itself. No change to the authored maps, movement, combat, bank behavior or lore.

| Crossing state | All-safe | Mixed | None-safe | Unreachable |
|---|---:|---:|---:|---:|
| Open | 104 | 0 | 0 | 0 |
| North closed | 97 | 7 | 0 | 0 |
| South closed | 104 | 0 | 0 | 0 |
| Both closed | 60 | 0 | 0 | 44 |

Across 26 non-bank services, all 104 legal approaches have a screened return with either crossing open. North closure leaves seven mixed shortest return approaches; both closures disconnect 44. From the four furnace approaches, open return minima are 42–45 steps versus 55–57 with north closed. From the four coal 001 approaches, open minima are 65–68 versus 81–84 with north closed, all four mixed in the latter case. Do not equate graph steps with elapsed time or conclude that a controller will choose the screened path. A synthetic blocked bank produces no return routes; a synthetic hostile enveloping every bank approach eliminates screened returns without erasing ordinary connectivity. Independent bank routes remain possible even when the spawn itself is threatened.

Verification: complete original module 547 checks; augmented test against the old tool fails on the absent bankReturn field; complete modified module 770 checks (223 additional), exact fetched canonical/published/landmark JSON and source executed in isolated V8 with a require shim. Removing only bankReturn reproduces the entire previous report on all three snapshots. Native Git and archive HTTP DNS failed in this run; native Node CLI, runtime importer, renderer, actual retreat or bank interaction, Windows and uncoached play remain unverified. No claim of native acceptance, live monster avoidance or a release gate pass.

Next: frozen native acceptance remains P0; during both progression routes capture actual bank departure and return approach coordinates and selected crossing, record combat/occupancy interruptions separately, and compare against these static bounds. GAME-006 remains planned, ENG-002 and QA-002 in progress. Keep #51 proposed lore and #82's experimental terrain separate from runtime; no spending, CI, deployment, master merge or public announcements.


## 2 January 2027 10:00 — join a service visit at the actual interaction tile

GAME-002/003/005/006, STUDIO-051, QA-002; issue #52. Reviewed master 756d207d2715360289841c0b59c1b92e35f62670, both default and #88 roadmap/backlog, eight recent default commits, 35 open PR summaries, two open issues, #51 proposed lore and #74/#81/#82/#88 changed-file inventories. #88 head fafa8c6930b0a00ba895ec9529d9ef01523b534e remains draft; #82 owns the geography diagnostic. Native Git lookup still fails DNS and SDL3 is absent. Integrated acceptance remains P0.

The independently optimal spawn-to-service and service-to-bank legs may end/start on different cardinal interaction tiles. Their sum is an optimistic lower bound, not necessarily a realizable visit without extra movement. Join both existing distance maps on the same service approach, then minimize over those joined totals; retain the independent bound, gap and per-tile totals for ordinary and screened graphs. No additional searches or changes to the authored world. The visit assumes no repositioning during the interaction, excludes the bank itself and does not include action time, route selection, dynamic occupancy, combat, or detours to other objectives.

| Crossings | Screened complete service visits | Positive screened gap |
|---|---:|---:|
| Open | 26 | 8 |
| North closed | 26 | 1 |
| South closed | 26 | 1 |
| Both closed | 15 | 1 |

The guide (Mara) has a 25-step independent screened bound but needs at least 27 movement steps through one actual approach, in every crossing state. With both crossings open, seven other services have a one-step gap, including copper 001 (134 independent / 135 joined) and coal 001 (154 / 155). These are static movement steps, not elapsed ticks or measured player journeys. Do not change geography based on these small gaps alone.

Verification: original test module 770 actual check invocations; augmented module against original source fails at missing serviceBankVisits; modified module 1510 checks (740 additional), exact fetched JS and canonical/published/landmark JSON in isolated V8 with a require shim. Removing only serviceBankVisits reproduces each previous complete report; all three updated safeRoutes reports agree. Map blobs 7b6bb74b8fed3b92117cd38a50b89ec84d0aa508, 7b6bb74b8fed3b92117cd38a50b89ec84d0aa508, 8f10150f74bc19f543e64a4483efcf6db0b2aa3a. Negative checks cover unsafe spawn, blocked bank and threatened bank. Native Node CLI, importer, actual movement and bank interaction, renderer, Windows and uncoached play remain unverified. No roadmap gate advances. Next: native acceptance, then record actual approach coordinates on both earned routes and measure full journey elapsed time independently of these bounds. No changes to map, runtime, lore, save, CI, spending or deployment.
