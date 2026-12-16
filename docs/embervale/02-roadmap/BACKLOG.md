# Implementation backlog

**16 December · [Low-poly 3D migration](LOW_POLY_3D.md)** · [R4 client work](#low-poly-3d-client) · [R6 release work](#low-poly-3d-release)

The [district review](../06-development/visual-review-2026-12-16/README.md) supplies the 2D comparison. The 17 additions below retain the original planning IDs. Sprite-specific work stays recorded for the fallback. Direct new production art to the 3D pilot.

**16 December 2026** · [Work order](MASTER_ROADMAP.md#16-current-executable-work-order) · [Current evidence](../01-current-state/CURRENT_STATUS.md) · [Machine-readable records](BACKLOG.json)

## How to use this backlog

Each row has a stable planning ID, priority, status, dependencies and acceptance criterion. The JSON also holds evidence, notes and issue references. **Complete** covers the stated scope published on the default branch. **In progress** includes partial implementations and outstanding acceptance. **Planned** includes deferred work such as ART-005. These labels do not measure percentage complete.

P0 protects integrity or a prerequisite. P1 is required for the named milestone. P2 is a subsequent improvement. P3 is longer-term work. GAME-005 and QA-003 can collect acceptance evidence while the features they assess remain open.

## Current progress

| Work | Current bounded result | Remaining acceptance |
|---|---|---|
| Low-poly 3D | QA-006 has the [2D reference](../01-current-state/EVIDENCE_LEDGER.md#low-poly-migration-baseline). ENG-009 and ENG-011 have a [native preview](../06-development/preview-3d-2026-12-16/README.md). | [Live 3D banking, gathering and combat](../06-development/game-3d-2026-12-16/README.md) run in temporary play. Compare tick traces, import the rig and review the moving client. |
| Player integrity | ENG-003, ENG-004 and GAME-009 cover failed-primary preservation, inventory overflow and crafting escrow. [S1–S2 fixes](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md) add exclusive local sessions and recovery copies on the character branch. | [S3 and J1–J3](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md) need final package checks, a full starter replay and device review. |
| Windows verification | [Previous save safety build](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#windows-verification) passed 132 Windows CTest checks including 103 headless. Python ran 81 with two skips. | [Earlier builds](../01-current-state/EVIDENCE_LEDGER.md) retain their own results. Real hardware and fresh-player checks remain open. |
| Player actions | REL-004 complete: original melee/equipment plus current Mining/audio are combined | ART-005 quality remains deferred; human/device acceptance stays open |
| Ownership/architecture/export | Published bounded foundation and deterministic export | General regions/catalogue authoring remain separate |
| Runtime content | Schema-1-4 input, geography/position checks and selected fixed publication manifests | General region/asset packages and content/save migrations |
| Studio | Shared edits/history, guarded drafts, recovery, overlays, version publishing and selected-version play/rollback | In-place replacement, broader accessibility/platform acceptance and tools |
| Art | Nine published batches, 3,063 frames/32 textures, walking/chopping/mining/melee and visible equipment, validated frames/PNG streams and resource budgets | Remaining cast/tiers/buildings, general importer, audible/device review and visible acceptance |
| Custom characters | [Eight-way fitted player, F4 editor, saved looks and shared arm motion](../06-development/CHARACTER_APPEARANCE_2026-12-10.md) | In-world review of the new looks and action arcs, user acceptance and longer play sessions |
| Action audio and packaging | 15 original effects, synchronized action edges, controls and one copy owner; current Windows suites pass | Physical-device audible quality, balance and full starter acceptance |
| Player autosave | GAME-010 complete: 60-second saves, 10-second retries, crafting/death and killed-process reload checks | Windows/human notice review and stronger durability remain separate |
| Starter progression | Fresh tutorial plus combat, food, death, persisted recovery and six round trips pass; skipped checkpoints fixed | Uncoached navigation, combat/food/death/recovery and full quest-chain acceptance |
| Starter measurements | Shield 245, sword 376, prepared 454, first kill 677 and actual tutorial return 741 ticks; death/recovery exercise 2370 | Human elapsed time and the 10-15 minute target remain unmeasured |
| Timber exploit | Current two cycles: 60 -> 54 -> 48; regressions pass | Broader economy balance is GAME-004 |

## Next work

Continue QA-006 and ENG-009 alongside the preview camera checks for ENG-011. Then demonstrate GAME-013 before wider production. Follow [the work order](MASTER_ROADMAP.md#16-current-executable-work-order) and retain the [original cases](../06-development/playtest-research-2026-12-10/README.md) as regression tests. A reference image cannot complete an implementation task.

View [R0](#r0) · [R1](#r1) · [R2](#r2) · [R3](#r3) · [R4](#r4) · [R5](#r5) · [R6](#r6) · [R7](#r7) · [R8](#r8) · [R9](#r9) · [R10](#r10)

## Complete work inventory

### R0

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| ENG-002 | P0 | Reproduce baseline builds | In progress | None | Record compiler/CMake/SDL/platform versions, configure/build commands, test discovery and actual headless/client/graphics outcomes. |
| DOC-001 | P1 | Publish documentation and focused cleanup | Complete | None | Add the indexed pack on a dedicated branch/PR, reconcile older docs, list exact removals, validate links and preserve useful existing material. |
| DOC-002 | P1 | Resolve source and documentation drift | In progress | DOC-001 | Correct the ledger; decide the final quest target wording; separate old PR findings from current verified issues; record remaining decisions. |
| STUDIO-001 | P0 | Inventory all placement ownership | Complete | ENG-002 | Trace ground, object, station, NPC, monster, label, quest and initialization ownership with source links. |
| STUDIO-002 | P0 | Audit position and save compatibility | Complete | STUDIO-001 | Cover player creation/loading/death/respawn, recovery piles, spawn catalogue checks, interaction approach tiles and historical saves. |
| STUDIO-003 | P1 | Decide minimal content architecture | Complete | STUDIO-001; STUDIO-002 | Record parser, schema representation, target dependencies, coordinates and preview design ADRs with consequences. |
| STUDIO-004 | P0 | Capture semantic baseline fixtures | Complete | STUDIO-001; STUDIO-002 | Snapshot terrain/occupancy and lifecycle stages; define deterministic behavioural checks without overfitting transient IDs. |
| GAME-001 | P0 | Define a genuine fresh-player profile | In progress | ENG-002 | Specify non-boosted skills/items/tutorial state and disposable saves; distinguish it from current development defaults. |
| GAME-008 | P0 | Reproduce multi-step shop arbitrage | Complete | ENG-002 | Replay the source-derived Log→planks→shield chain; record actual net coins, constraints and stock behaviour; correct/test confirmed loops before balance signoff. |
| DOC-003 | P1 | Keep documentation synchronized | In progress | DOC-001 | Update affected inventory/decisions/user workflows with code changes; check links and archive superseded plans. |
| ENG-003 | P0 | Preserve recovery artifacts when a primary save fails | Complete | None | Malformed, truncated and oversized primaries fail without changing primary/tmp/bak bytes; valid-primary cleanup and missing-primary recovery still pass. |
| ENG-004 | P0 | Reject overflowing and unknown direct inventory additions | Complete | None | Capacity queries and additions agree at INT_MAX; rejected additions and bank withdrawals preserve quantities; unknown IDs cannot enter inventory. |
| ENG-005 | P2 | Define safe integer limits for progression and health | Planned | None | XP/healing and related aggregation reject or saturate before signed overflow; maximum-value save data cannot become negative after ordinary updates; preserve intended balance. |

### R1

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| STUDIO-010 | P1 | Define authored region model | In progress | STUDIO-003; STUDIO-004 | Represent region identity, dimensions, ground, placements, definition references and ground surface without changing current gameplay. |
| STUDIO-011 | P1 | Implement bounded codec and canonical writer | In progress | STUDIO-010 | Round-trip valid fixtures deterministically; reject malformed/oversized/unsupported/duplicate content before allocation or map writes. |
| STUDIO-012 | P1 | Export current world read-only | Complete | STUDIO-011; STUDIO-004 | Export actual 100×100 definitions, pond, overlays, placements and lifecycle metadata; compare complete semantic baseline. |
| STUDIO-014 | P1 | Integrate content validation providers | In progress | STUDIO-010; STUDIO-002 | Use existing rule semantics; establish one canonical definition provider and preserve spawn authority checks. |
| STUDIO-015 | P1 | Maintain stable ID and migration registry | In progress | STUDIO-010 | Map authored IDs to current enums, forbid silent reuse/renumbering, document aliases/removals and test references. |
| STUDIO-050 | P1 | Validate static placement safety | In progress | STUDIO-011; STUDIO-014 | Reject out-of-bounds/overlap/bad-reference/blocked-spawn cases using authoritative occupancy rules and precise diagnostics. |
| STUDIO-051 | P1 | Validate mandatory route and approach access | In progress | STUDIO-050 | Use actual diagonal and interaction semantics to prove required services, spawn and exits reachable; test false-positive traps. |
| STUDIO-053 | P1 | Define map-update position compatibility | In progress | STUDIO-002; STUDIO-015 | Specify and test safe player/respawn/recovery-data handling when geometry changes, preserving unrelated progress. |

### R2

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| STUDIO-013 | P1 | Load content through compatibility adapter | Complete | STUDIO-012; STUDIO-014; STUDIO-050; STUDIO-051; STUDIO-053 | Match baseline terrain/occupancy/lifecycle and save behaviour; make rollback explicit and invalid file failure observable. |
| STUDIO-020 | P1 | Implement shared edit operations | In progress | STUDIO-010; STUDIO-050 | Typed inspect/paint/place/move/remove/validate/diff/save operations produce a candidate and affected references; first release exposes bounded scope. |
| STUDIO-021 | P1 | Guard writes and dry runs | In progress | STUDIO-020; STUDIO-011 | Expected content hash, file locking/recheck and atomic replacement prevent stale writes; dry-run persists nothing. |
| STUDIO-022 | P1 | Provide headless CLI | In progress | STUDIO-020; STUDIO-021 | Document supported syntax, structured diagnostics and exit outcomes; tests operate without SDL. |
| STUDIO-023 | P1 | Add undo and redo | Complete | STUDIO-020 | Reverse complete commands/batches while retaining authored identity; reject incompatible history after external changes. |
| STUDIO-024 | P1 | Produce reproducible previews | In progress | STUDIO-013 | Preview true content, occupancy and selected overlays; share interpretation and version rendering inputs. |
| STUDIO-025 | P1 | Recover separately stored drafts | Complete | STUDIO-021; STUDIO-023 | Recover last valid draft after interruption; distinguish draft/base/published states and handle conflicts without overwriting publication. |
| STUDIO-026 | P1 | Implement validated publication selection | Complete | STUDIO-013; STUDIO-021; STUDIO-050; STUDIO-051 | Bind validation to exact content/validator versions; publish immutable manifest and load its selected version in a fresh session. |
| STUDIO-027 | P1 | Make batch transactions conflict-safe | Planned | STUDIO-020; STUDIO-021 | Validate final candidate atomically; reject partial application, unexpected file changes and unsafe paths. |
| STUDIO-030 | P1 | Build minimal visual editor shell | In progress | STUDIO-022; STUDIO-024 | Open/select/inspect/move/paint with shared commands; preserve camera and coordinate transforms. |
| STUDIO-032 | P1 | Handle file state and recovery visibly | In progress | STUDIO-025; STUDIO-030 | Show dirty state, save/reopen, unsaved work and conflicts; demonstrate undo/redo and recovery. |
| STUDIO-033 | P1 | Provide essential overlays and access | In progress | STUDIO-030; STUDIO-050 | Grid, collision, spawn and approach overlays; keyboard focus, visible selection and text diagnostics. |
| STUDIO-090 | P1 | Publish machine-readable capabilities | Planned | STUDIO-022 | AI can inspect supported command/schema versions, dry-run a scoped change and interpret conflict/validation outcomes. |

### R3

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| STUDIO-031 | P2 | Expand terrain tools | Planned | STUDIO-030; STUDIO-023 | Add bounded brushes, rectangle/fill, erase and selection; batch operations use one reversible command. |
| STUDIO-040 | P1 | Edit current resources and stations | Complete | STUDIO-013; STUDIO-030 | Move/place/remove supported single-tile definitions while preserving approach access and restored base ground. |
| STUDIO-041 | P1 | Edit NPC and monster spawn definitions | In progress | STUDIO-014; STUDIO-015; STUDIO-030 | Edit home/wander/cap/respawn fields allowed by runtime; preserve delayed lifecycle, quest references and authority. |
| STUDIO-042 | P2 | Add placement inspection and dependency views | Planned | STUDIO-040; STUDIO-041 | Search/filter/select/inspect current placements and warn of referenced content before moves/deletions. |
| STUDIO-043 | P1 | Migrate hardcoded placement categories | Planned | STUDIO-040; STUDIO-041; STUDIO-004 | Migrate category by category; retain baseline parity and mapping/creation-order obligations until explicitly changed. |
| STUDIO-052 | P1 | Automate edited-world smoke scenarios | In progress | STUDIO-013; STUDIO-022 | Exercise gathering, crafting, NPC interactions, banking, combat and save/reload on the exact content version; Alpha 0.1 uses its relevant subset. |
| STUDIO-054 | P2 | Measure geography and show diagnostics | Planned | STUDIO-024; STUDIO-051 | Record route distance/time, resource access and validation hotspots using documented, reproducible scenarios. |
| GAME-002 | P1 | Build flat River Crossing geography | In progress | STUDIO-040; GAME-001 | Create a named candidate with distributed routes, safe onboarding, legal crossings and no compulsory central core. |
| GAME-003 | P1 | Place services and NPCs deliberately | In progress | GAME-002; STUDIO-041 | Place current NPC/station roles and monster records along appropriate routes; validate required approaches, actual wander/aggression/leash behaviour and safe escape routes; align lore/location references. |
| GAME-004 | P1 | Tune first resource and upgrade loop | In progress | GAME-001; GAME-008; GAME-003 | Measure gathering, inventory, travel, bank/shop and crafting costs; compare actual fresh-player outcomes with stated targets. |
| GAME-005 | P1 | Run structured starter blockout playtests | In progress | REL-004 | Capture uncoached navigation/task results, confusion and failure points; implement and retest priority fixes. |

### R4

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| STUDIO-060 | P1 | Introduce asset identity and provenance | In progress | STUDIO-015 | Manifest names source/licence/author/path/version and stable IDs; missing references are diagnosed. |
| STUDIO-061 | P1 | Render sprites with cache and fallback | In progress | STUDIO-060 | One tile/tree appear in game and preview with correct pivot/scale/transparency; retain debug primitive mode. |
| STUDIO-062 | P2 | Import and preview sprite metadata | In progress | STUDIO-061; STUDIO-030 | Author animations/variants through validated metadata; verify atlas coordinates and render ordering. |
| STUDIO-063 | P1 | Validate image and atlas resources | Complete | STUDIO-060 | Reject invalid dimensions/rectangles/frames and excessive resource usage; record memory costs. |
| ART-001 | P1 | Choose a small coherent art pilot | In progress | GAME-005; STUDIO-060 | Compare style at real game scale using grass/tree/player/prop examples; record palette and readability decisions. |
| ART-002 | P2 | Produce starter visual kit | In progress | ART-001; STUDIO-061 | Complete only the terrain, cast, resources and props needed by the measured starter slice with provenance. |
| ART-003 | P2 | Improve readable UI and animation | In progress | ART-001; GAME-005 | Confirm selection, hit feedback, names, objectives and UI scale using real tasks and accessibility checks. |
| ART-004 | P2 | Introduce a restrained audio set | In progress | ART-001; REL-004 | Add meaningful feedback and independent volume controls; document audio rights, formats and missing-asset behaviour. |
| GAME-006 | P1 | Deliver starter vertical slice | Planned | GAME-005; ART-002; ART-003; GAME-007 | New tester completes intended gathering/crafting/combat/quest loop; record recovery, pacing and confusion results. |
| GAME-007 | P1 | Reconcile narrative and progression text | In progress | DOC-002; GAME-003 | Current quest text, NPC names, objective targets, rewards and environmental cues agree on the tested journey. |
| QA-003 | P1 | Verify accessibility and usability | In progress | None | Record keyboard, focus, colour-independent state, readable scale and error recovery results with fixes. |
| GAME-009 | P0 | Preserve crafting escrow across saves and failed exits | Complete | ENG-004 | Open cursor/grid saves restore every owned item once without live mutation; capacity failure preserves the old save/items; failed shutdown offers retry or explicit unsaved exit. |
| QA-004 | P1 | Reconcile current review and regression evidence | Complete | ENG-003; ENG-004; GAME-009 | Record exact source/configuration and passed client/headless/Python checks; correct stale expectations while retaining rejection, no-write and isolation assertions. |
| REL-004 | P1 | Reconcile and publish the working animation implementation | Complete | QA-004 | Combine published Mining/shared gathering with local melee/equipment without losing either; publish editable sources, manifests, outputs, previews and report; verify combined gameplay/render/packaging. |
| ART-005 | P2 | Polish and obtain acceptance of character animation | Planned | REL-004 | Compare consistent eight-way fixtures at gameplay scale; improve pose, attachment, weight, timing and transitions; record owner visual acceptance separately from automated correctness. |
| GAME-010 | P1 | Add bounded periodic player autosave | Complete | ENG-003; GAME-009 | Checkpoint only explicitly persistent players at safe intervals/events; keep no-save/fresh playtests temporary, preserve valid data on failure, handle crafting/death and test interruption/reload. |
| ENG-006 | P2 | Extract World and Graphics responsibilities as needed | Planned | None | A concrete feature extracts one tested responsibility behind a stable boundary without changing authority, draw order, public behavior or unrelated subsystems. |
| ART-006 | P1 | Establish the reusable PixelLab character pipeline | In progress | REL-004; STUDIO-060 | Preserve original sources and evidence; settle body scale, proportions and fit revisions; provide editable semantic layers, a portable source-preserving export and one visible layered world-renderer proof. |
| ART-007 | P1 | Author compatible character layers and motion coverage | In progress | ART-006 | Complete declared eight-way body, clothing and a small hair set for required shared motions; record semantic palettes, fit families, hand tracks and equipment occlusion with source masters and visual review. |
| ENG-007 | P1 | Resolve and render bounded character appearance layers | In progress | ART-006; STUDIO-063; REL-004 | Resolve validated compatible cosmetic IDs into a shared-pose layered draw list with correct pivots, equipment authority, bounded cache/resource use and complete fallback; verify real renderer transitions without changing gameplay. |
| GAME-011 | P1 | Persist validated player appearance safely | In progress | ENG-007; ENG-003; GAME-009 | Add bounded stable cosmetic IDs with deterministic defaults and intentional save migration; verify old/new/malformed round trips, failed-write preservation, equipment separation and temporary-session isolation. |
| GAME-012 | P1 | Provide accessible character appearance controls | In progress | GAME-011 | Provide a compatible default and labelled appearance preview with rotate, motion, keyboard focus, Apply and Cancel; mutate live or persistent appearance only after whole-descriptor validation and explicit application. |
| QA-005 | P1 | Accept custom characters across the real player journey | In progress | ART-007; ENG-007; GAME-011; GAME-012 | Record actual visual and runtime evidence for appearance combinations, eight-way movement, equipment/gathering/combat/death, save migration, creator cancellation, missing-asset fallback and measured resource/frame-time impact. |

#### Low-poly 3D client

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| QA-006 | P0 | Freeze the district gameplay baseline | In progress | None | Reproduce the district manifest, story and reload results. Archive input cases for movement, service use and combat with the build identity. |
| ENG-008 | P0 | Separate input and presentation from simulation | In progress | QA-006 | Run the 2D client and headless tests through shared intent and read-only state boundaries. Preserve command order and once-only events during catch-up. |
| ENG-009 | P0 | Prove an optional 3D client on native hardware | In progress | None | Build the old client and headless configuration independently. Draw a depth-tested mesh with a movable camera in a separate target and handle missing GPU support cleanly. |
| ART-008 | P1 | Prove a repeatable low-poly model pipeline | Planned | ENG-009 | Validate and round-trip one tree, modular wall and animated actor with origin, scale, bounds, materials, licences and safe fallback for bad assets. |
| ENG-011 | P0 | Make camera rotation and world picking reliable | In progress | ENG-008, ENG-009 | Four headings and both zoom limits select the expected tile, actor or station through cutaways. UI clicks and stale targets never leak to world actions. |
| GAME-013 | P1 | Walk from spawn to the staffed bank in 3D | In progress | ART-008, ENG-011 | In temporary play use the district spawn, speak to Mara, enter the bank, deposit and withdraw one tool and exit. Match 2D balances, queued commands and final position. |
| WORLD-005 | P1 | Build the low-poly district and interiors | Planned | GAME-013 | Account for the full district map, all doors, service positions, resource states and bridge approaches with matching collision and no false paths. |
| ART-009 | P1 | Rig the traveller and the complete cast | Planned | GAME-013 | Verify the modular traveller, saved looks, six residents, teller and all creature families at near and far zoom with stable foot and attachment placement. |
| ART-010 | P1 | Bind 3D actions and audio to game events | Planned | ART-009 | Record locomotion, tool contact, melee, hit, block, miss, death, recovery and interruptions without duplicate cues or gameplay writes. |
| GAME-014 | P1 | Deliver the complete low-poly interface | Planned | GAME-013 | Cover all current screens and controls including 28 bag slots, five equipment slots, skills, search, shop, crafting, recovery and scaled keyboard input. |
| GAME-015 | P1 | Finish the 3D starter journey | Planned | WORLD-005, ART-010, GAME-014 | Complete all six quests through each reward branch, practice, both bosses, banking and a death and recovery run in the 3D client. |
| ART-011 | P2 | Light the districts for day and night | Planned | WORLD-005 | Review identical views in daylight, dusk and rain with readable routes and cues, a reduced-effects option and unchanged rules. |
| STUDIO-064 | P1 | Preview published district content in 3D | Planned | GAME-013 | Edit, undo, save a copy, validate and preview the same placement IDs and footprints in Studio and the client without touching player slots. |
| QA-007 | P0 | Demonstrate 2D and 3D gameplay parity | Planned | GAME-015, STUDIO-064 | Compare command and event traces, story, economy, recovery and canonical saves. Record a fresh uncoached route with hardware, visual and accessibility findings. |

### R5

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| STUDIO-070 | P2 | Author quests using supported behaviours | Planned | STUDIO-015; STUDIO-026; GAME-006 | One real quest is authored, validated, played and saved/reloaded; prerequisites and rewards remain authoritative. |
| STUDIO-071 | P2 | Author dialogue graphs | Planned | STUDIO-015; STUDIO-026; GAME-007 | One NPC conversation has valid reachable choices, session constraints and quest integration. |
| STUDIO-072 | P2 | Author items, equipment and recipes | Planned | STUDIO-015; STUDIO-026; GAME-004 | One item/recipe works with current requirements, patterns, stations, discovery, saves and economy checks. |
| STUDIO-073 | P2 | Author monsters and loot | Planned | STUDIO-015; STUDIO-026; STUDIO-041 | One encounter preserves spawn/AI/respawn/RNG/reward semantics and passes a bounded playtest. |
| STUDIO-074 | P2 | Support skill, shop and economy analysis | Planned | GAME-008; STUDIO-072 | Deterministic models cover input chains, sources/sinks, travel and anti-arbitrage, with assumptions visible. |
| STUDIO-044 | P3 | Add real multi-tile interaction footprints | Planned | STUDIO-040; STUDIO-051 | Runtime, pathfinding, interaction, selection and editor agree on footprints/approaches; sprite dimensions alone never create collision. |

### R6

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| STUDIO-091 | P3 | Optionally wrap commands in MCP | Planned | STUDIO-090; STUDIO-027 | Expose the same validated operations with explicit workspace scope and capability versions; CLI remains usable independently. |
| STUDIO-092 | P2 | Improve Git-aware review and conflict workflow | Planned | STUDIO-021; STUDIO-027; DOC-003 | Show changed identities and dependencies; resolve Git conflicts through revalidation rather than coordinate-only auto-merging. |
| STUDIO-093 | P1 | Version content packages and migrations | Planned | STUDIO-026; STUDIO-015 | Publish engine/schema/asset/save compatibility matrix, migration tests and reversible package selection. |
| STUDIO-094 | P2 | Profile representative scale and contention | Planned | STUDIO-054; GAME-006 | Measure tick/route/validation/render/memory workloads before selecting chunking; document local simulation limits. |
| QA-001 | P1 | Maintain local regression and content checks | In progress | None | Run meaningful local tests and content checks at the release commit; preserve failure logs and report skipped groups. |
| QA-002 | P2 | Exercise malformed content and failure recovery | In progress | STUDIO-011; STUDIO-021 | Bounded negative/fuzz/fault scenarios demonstrate safe failure and preserved previous content/player data. |
| REL-001 | P1 | Define versioned release metadata | Planned | STUDIO-093 | Tie engine/content/schema/assets/save compatibility and known issues to a reproducible release commit. |
| REL-002 | P1 | Package and verify clean installation | Planned | REL-001; QA-001 | Install/run on supported clean environments, verify dependencies, first launch, save location, update and rollback. |
| REL-003 | P1 | Establish release and maintenance ownership | Planned | REL-001; DOC-003 | Release checklist, issue triage, rollback decision and documentation freshness have named maintainers or explicit unassigned roles. |

#### Low-poly 3D release

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| QA-008 | P1 | Profile and harden the 3D release candidate | Planned | QA-007, ART-011 | Measure cold load, frame percentiles, resource use and device recovery on named hardware at both quality levels and verify a clean install. |
| REL-005 | P0 | Ship an opt-in 3D playtest with rollback | Planned | QA-008 | Run separate clean installs, restore copied profiles and replay on the 2D fallback. Verify manifests, failed loads and independent save locations. |
| REL-006 | P1 | Decide the default client from playtest evidence | Planned | REL-005 | Record owner acceptance, outstanding defects, support matrix and a successful rollback rehearsal before promoting the 3D client. |

### R7

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| ENG-010 | P2 | Separate runtime ground and occupancy when required | Planned | STUDIO-013; STUDIO-004 | Preserve flat-world semantics while enabling a demonstrated new requirement; independent parity and rollback. |
| STUDIO-080 | P3 | Introduce tested surface metadata | Planned | STUDIO-093; STUDIO-015 | Flat maps remain unchanged; surface positions and unsupported values are validated. |
| STUDIO-081 | P3 | Implement explicit surface transitions | Planned | STUDIO-080; ENG-010 | 24×24 fixture proves stairs/cliffs/diagonals and NPC navigation with authoritative transition rules. |
| STUDIO-082 | P3 | Render and select elevated content | Planned | STUDIO-081; STUDIO-061 | Camera, occlusion, draw order and clicks identify correct surface at overlaps. |
| STUDIO-083 | P3 | Support overlapping walkable surfaces | Planned | STUDIO-081; STUDIO-082 | Bridge/floor/tunnel fixture differentiates occupants above/below and rejects unintended cross-layer movement. |
| STUDIO-084 | P3 | Migrate interactions and saves for surfaces | Planned | STUDIO-080; STUDIO-053 | Combat, gathering, shops, respawn, recovery and old saves remain correct across surfaces before rollout. |

### R8

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| WORLD-001 | P3 | Define region identity and transition contract | Planned | STUDIO-015; STUDIO-093 | Explicit exits, destinations, loading ownership and cross-region reference rules are documented and validated. |
| WORLD-002 | P3 | Connect two playable regions | Planned | WORLD-001; GAME-006 | Player travels both ways and retains valid state; broken destination produces defined recovery. |
| WORLD-003 | P3 | Handle regional saves and location-bearing state | Planned | WORLD-001; STUDIO-053 | Reload and recovery work in both regions; map updates cannot silently strand player or saved ground data. |
| WORLD-004 | P3 | Measure world-loading strategy | Planned | WORLD-002; STUDIO-094 | Profile real transition/memory workloads before adding streaming or chunks; record chosen approach. |

### R9

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| NET-001 | P3 | Audit complete command authority | Planned | ENG-002; STUDIO-093 | Inventory every player mutation including direct running toggles; define trust boundaries and authoritative command ownership. |
| NET-002 | P3 | Choose protocol and identity model by ADR | Planned | NET-001; WORLD-001 | Specify bounded messages, sequence rules, snapshots, authentication needs and persistence identity without assuming an untested stack. |
| NET-003 | P3 | Build two-client authoritative prototype | Planned | NET-002 | Two controlled clients observe one authoritative simulation and consistent interaction outcomes. |
| NET-004 | P3 | Test network failure and contention | Planned | NET-003 | Reject invalid/duplicate/stale commands; demonstrate disconnect/reconnect and resource contention behaviour. |
| NET-005 | P3 | Decide hosted-playtest readiness | Planned | NET-004; REL-003 | Record security, recovery, observability, moderation and capacity requirements before public access. |

### R10

| Planning ID | Priority | Work package | Status | Depends on | Acceptance criterion |
|---|---|---|---|---|---|
| FUT-001 | P3 | Prototype a collectible companion | Planned | GAME-006; STUDIO-073 | One acquisition/follow/persistence loop has a clear player purpose and reliable navigation; multiplayer is optional. |
| FUT-002 | P3 | Prototype a repeatable boss | Planned | GAME-006; STUDIO-073 | One readable encounter demonstrates repeat value, recovery and balanced rewards. |
| FUT-003 | P3 | Expand professions and regions selectively | Planned | GAME-006; STUDIO-074 | Each new resource/profession/region has demonstrated useful inputs, sinks and player decisions. |
| FUT-004 | P3 | Scope persistent online operations | Planned | NET-005 | A separately approved hosted scope defines data integrity, support, recovery, moderation and operating responsibilities. |

## Original plan reconciliation

All STUDIO IDs present in the earlier reviewed plan are retained. Their order is updated to put safety and compatibility before editable publication. STUDIO-050/051/053 move to the foundation; STUDIO-090 moves to the first CLI release. STUDIO-004/015/025/026/027 make baseline evidence, identity migration, draft recovery, publication and batch conflict handling explicit. STUDIO-044 separates real multi-tile runtime support from ordinary single-tile placement editing. The former M0–M9 sequence is historical; R0–R10 in the master roadmap is canonical.

The first release retains a bounded GUI and the actual-tree demonstration. Broad brushes, full placement categories and gameplay workspaces arrive through subsequent tasks. Renderer choice, broader schema evolution and embedded-versus-separate Studio packaging remain ADR decisions, not instructions to start all approaches.

## Handling partial work and new findings

Retain an unfinished item as **In progress** until its acceptance criterion is demonstrated. Record a newly discovered risk in the [risk register](../07-decisions/RISKS_AND_QUESTIONS.md) and link the relevant evidence. Preserve the original acceptance scope and record any follow-up explicitly.

For FUT-003, WORLD-002 and WORLD-003 become required dependencies when the selected expansion adds connected regions.

## Task completion record

On completion, add implementation PR, exact commit, tests run and results, user-visible demonstration, compatibility/migration evidence, updated documentation and any residual limitation. If a task is deferred or dropped, record the reason and the features affected. Preserve history so future contributors can understand why a system exists.
