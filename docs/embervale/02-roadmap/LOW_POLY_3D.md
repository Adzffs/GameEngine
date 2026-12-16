# Embervale · Moving River Crossing to low-poly 3D

**16 December 2026 · Renderer and camera preview running · Phase 1 in progress**

[Master work order](MASTER_ROADMAP.md#16-current-executable-work-order) · [17 migration tasks](BACKLOG.md#low-poly-3d-client) · [Architecture proposal](../07-decisions/ADR_022_LOW_POLY_CLIENT.md) · [All seven concepts](../05-game/low-poly-3d/README.md) · [Release checks](RELEASE_GATES.md#low-poly-3d-client)

![Proposed low-poly village with the blue bank, orange forge and bridge](../05-game/low-poly-3d/01-River-Crossing.png)

**First playable goal.** Start a temporary character, turn the camera, speak to Mara, walk through the bank door, deposit one tool, retrieve it and leave. Show this working on the authored district map before commissioning the full village. The image above is a design reference. The playable [16 December baseline](https://github.com/Adzffs/GameEngine/commit/fe7fc6f764d4b94b66fbc9e1ef41e0adb8191ad4) still uses the 2D renderer.

## What carries over

| Area | Keep and verify | Build or adapt for 3D |
|---|---|---|
| Simulation | C++20 core, 600 ms ticks, command order, seeded streams, movement, pathfinding, interaction reach, AI, skills, quests, economy, rewards and combat | A read-only view of state after each tick. Smooth motion between samples. Convert input into the same commands. |
| World | [District snapshot](../../../content/worlds/river-crossing.districts.json), schema 4, 100 × 100 ground cells, placement IDs, spawn order, entrances, collision and service distribution | Terrain meshes, blended material edges, curved shores, water, buildings, bridge decks, props, cutaway roofs and clickable shapes. Preserve path corner tests. |
| Actors and sound | Appearance IDs, equipment rules, event identities, action timing and the 15 existing effects | Modular rig, clothing and hair, tool sockets, NPCs and creatures, blends, contact cues, footsteps and ambience. Preserve original sprite sources and fallback tests. |
| Player experience | Click-to-move, right-click actions, area map, guide, settings, controls and every existing panel action | Orbit, zoom, recenter, occlusion, projected labels, readable HUD, scalable text, keyboard focus, accessible menus and new icons. |
| Progress | Version 14 player data, compatible readers, separate appearance profiles, local slots, recovery, autosave and temporary mode | Independent test folders, safe copy and relaunch checks. Store camera and graphics preferences apart from progression. |
| Studio and distribution | Existing map and CLI operations, validator, drafts, undo, publication receipts, launch options and headless build | Shared model manifest, a read-only 3D preview first, graphics quality controls, validated asset packaging and a separately selectable 3D client. |

## Sequence and playable checkpoints

Work belongs to the existing R4 starter and R6 release milestones. Start the two investigations in phase 0 together. Later phases depend on evidence. No date or percentage assumes a working renderer.

| Phase | Work and planning IDs | What we must be able to demonstrate |
|---|---|---|
| 0 · Establish the comparison | QA-006 and ENG-009 | Archive the 2D route and trace data. Separately load a lit mesh on a native GPU, resize the window, orbit the camera and recover cleanly on an unsupported system. Benchmark before choosing a backend. |
| 1 · Make the world interactive | ENG-008, ART-008, ENG-011 | Drive one simulation from either presentation. Load a tree, wall and rig. Select the correct tile, marker, NPC and door from four headings. No click passes through a menu. |
| 2 · First playable build | GAME-013 | Complete the bank journey below. Review the moving camera, player scale and entrance visibility in game. Stop here to revise the visual direction if the player or destination is hard to read. |
| 3 · Convert the district | WORLD-005, ART-009, STUDIO-064, GAME-014 | Explore every district, enter all buildings, recognise the cast, use the interface and preview an edited map. Environment, characters, UI and Studio can progress together. |
| 4 · Finish gameplay and atmosphere | ART-010, GAME-015, ART-011 | Complete the six quests, both reward decisions and a recovery route with correctly timed actions. Review daylight, rain and night on the same camera path. |
| 5 · Compare the complete clients | QA-007 and QA-008 | Demonstrate equal outcomes, uncoached play, accessible controls and measured frame times on named devices. Resolve save, input and visibility regressions before distributing the build. |
| 6 · Roll out and retain a fallback | REL-005 then REL-006 | Offer an opt-in 3D package first. Rehearse rollback with copied progress. Make 3D the default only after the [release evidence](RELEASE_GATES.md#low-poly-3d-client) and owner review. |

## First implementation brief

**[Build and test the Windows preview](../06-development/preview-3d-2026-12-16/README.md).** The separate target in step 2 now runs. The camera, selection and cutaways in steps 3–4 work on a local traveller and procedural models. Keep the numbered brief as the acceptance sequence. Step 1 still needs paired input traces. Step 3 needs live game commands.

1. Pin the reference in a clean checkout. Run the [baseline check](#reproduce-the-baseline). Record a deterministic input sequence for a successful service visit, a blocked destination and an interrupted action. Capture submitted command, resolved target, result, tick, state and emitted events. Never commit a real player save.
2. Add a default-off CMake option `GAMEENGINE_BUILD_3D` and isolated `Embervale3DPreview` target. Start with coloured ground, boxes on actual footprints and one authored model. Read a validated snapshot. Prove depth, resize, camera, selection and graceful failure with no graphics dependency in the core.
3. Extract the input decisions and presentation data needed for that route incrementally. Keep the 2D adapter working at each step. Add a temporary-only client path after the renderer experiment succeeds. No persistent writes in this proof.
4. Import a small coherent set. Use one walkable lane, a short bank facade and cutaway interior, two NPCs, a simple traveller rig and a desk. Render only the nearby scenery in detail. Use proxies for distant objects and keep the complete map authoritative.
5. Capture the following test from both clients. Compare resolved actions and game state, then show a short real-time video or a build for visual review. Record failures next to the evidence for GAME-013.

| Step | Expected result |
|---|---|
| Spawn at (5,28), orbit, zoom and recenter | Camera moves independently. Player coordinates and queued commands stay unchanged. |
| Approach Mara at (14,25), open dialogue and close it | The same NPC responds. Clicking a dialogue option cannot start a walk. |
| Walk east, pass Elia at (35,27), enter at (33,25) | Elia keeps her own dialogue. Exterior occlusion clears as the player enters. A click through a solid wall cannot grant bank access. |
| From (33,22), select the teller or desk at (33,21) | Both pick one station. Deposit one starter axe, filter and withdraw it. A rapid Escape cannot cancel a queued transfer. |
| Close, leave and revisit | Bank balances and bag quantities match their starting values. The roof returns, the exit stays clear and temporary play leaves no save behind. |

## District and feature coverage

The [map](../../../content/worlds/river-crossing.districts.svg) governs geography. The art compresses distances for composition. Preserve useful walks between services and keep banking inside the countinghouse. The counter and clerk share one target. The forge yard keeps its furnace at (67,49) and workbench at (71,49). The close grouping of shops, a street service window and new shortcuts in the concepts do not move gameplay objects.

| Route | What to carry across | Check before moving on |
|---|---|---|
| West gate, town, river and watch | All six named residents, 11 building shells and interiors, both crossings, bridge approaches, warden, shops and service signs | Test all 238 placement approaches, all doors, minimap travel and exits. Rotate behind a roof, tree, sign and wall. No selectable objects disappear behind decoration. |
| Logging trail | 214 trees across normal, oak and willow, depleted forms, wildlife and gathering audio | Check access, skill requirements, full bag, cancellation, reward, regrowth and one contact cue. |
| Quarry, craft yard and depot | 11 copper, tin, iron and coal nodes, depleted rocks, furnace, table, tools, recipes, equipment and trade | Gather, process, craft and equip. Compare XP, item consumption, coins, banking, failed trades and partially filled crafting grids. |
| Practice and frontier | Practice Mossling, ordinary Mossling, Stoneback, Ashfang and Cinder Warden. Four authored monster homes plus the practice encounter | Exercise food, aggro, styles, hits, blocks, misses, loot, fatal tick, respawn, protected pile and one-time reclaim. Verify kill credit. |
| Quests and return journey | Guide, quest log, offers, prerequisites, reward capacity, choices, bank return and Mara acknowledgement | All six complete in each scripted route. A pre-existing deposit cannot skip the bank step. Revisit after reload. |
| Entry and interruption | Launcher, three slots, temporary play, recovery, F4, help, shop, crafting, audio, settings, save notices and shutdown | Exercise keyboard, pointer, text input, resize, high DPI, visible focus, errors and safe cancellation. Lost focus cannot issue an extra world action. |

## Where to draw the line

- **Terrain.** Shape visible rock faces and terrain beyond the playable boundary. Start with one walkable surface. Use ground-following visuals only where they agree with the same tile, reach and picking rules. Steep usable ramps, underpasses, upper floors and layered bridges go through the isolated [R7 experiment](MASTER_ROADMAP.md#12-r7--elevation-experiment) and surface migration checks first.
- **Menus.** Retain [28 inventory slots](../../../src/Inventory/Inventory.h) and [five equipment slots](../../../src/Equipment/EquipmentSlotType.h). The menu illustration has 20 bag cells and decorative extra sockets. Use a 7 × 4 or 4 × 7 layout, and map only head, body, legs, weapon and shield. Preserve all [five skills](../../../src/Skills/SkillType.h), actual levels and game-owned XP. Four shortcuts cannot remove access to the other actions.
- **Game scope.** The first port targets the complete existing single-player journey. Multiplayer, new regions, new equipment rules and economy changes have separate backlog entries. No rebalancing to hide a discrepancy between clients.
- **Assets.** Retain the working 2D build, tests and masters. Limit new 2D work to fallback defects, shared fixes and reference evidence. Keep the direction of the seven concepts separate from approval of final models, performance or a release.

## Reproduce the baseline

From the repository root, substitute the build directory containing the existing tools. The first command needs Python and the repository only. The second adds the live deterministic story comparison. The final command checks the current client in software.

```powershell
python tools/check_3d_baseline.py
python tools/check_3d_baseline.py --report build/EmbervaleEconomyReport.exe
python -m unittest discover -s tests -p test_3d_baseline.py
cmake -E env SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy ctest --test-dir build --output-on-failure
```

The [read-only comparison](../../../tools/check_3d_baseline.py) checks the [district map and 21 recorded PNGs](../06-development/visual-review-2026-12-16/after/verification.json), static navigation and, with the report executable, the [entire reference replay](../06-development/visual-review-2026-12-16/replay.json). The reference contains five story routes and seven save round trips. A changed result needs investigation. Keep this dated reference intact and version deliberate new baselines separately. Do not compare 3D pixels with 2D pixels.

[Evidence and limitations](../01-current-state/EVIDENCE_LEDGER.md#low-poly-migration-baseline) · [R4 client backlog](BACKLOG.md#low-poly-3d-client) · [R6 release backlog](BACKLOG.md#low-poly-3d-release) · [Risks](../07-decisions/RISKS_AND_QUESTIONS.md#low-poly-migration-risks)
