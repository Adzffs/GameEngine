# Embervale master roadmap

**16 December 2026** · [Low-poly 3D migration](LOW_POLY_3D.md) · [Current build](../01-current-state/CURRENT_STATUS.md) · [Work order](#16-current-executable-work-order) · [Backlog](BACKLOG.md) · [Release gates](RELEASE_GATES.md)

Use this roadmap for sequencing. The backlog records the status and acceptance criterion of each task. The [reports](../06-development/REPORTS.md) record what was tested at a particular revision. The original Studio plan IDs remain traceable in the backlog.

## 1. The destination

Move Embervale to **low-poly 3D** while preserving the existing game and editing workflows. The first playable goal is a walk from spawn to Mara and the staffed bank in a separate 3D client. River Crossing stays a balanced, distributed settlement with gathering, crafting and combat. The current 2D client remains playable as a reference and fallback. The [seven concept views](../05-game/low-poly-3d/README.md) guide style. They do not set new gameplay rules.

Longer-term work includes richer assets and content, multiple regions, elevation, repeatable encounters, companions and multiplayer research. Each is a separately scoped investment. None is a prerequisite for proving that the current game can support an enjoyable starter experience.

## 2. Current starting point and immediate priorities

The [character build](../06-development/CHARACTER_APPEARANCE_2026-12-10.md) supports saved looks, a separate temporary equipment test and an approved eight-way walk. The map editor, integrated actions, autosave, fixed world publication and first sound pass have working implementations. The [current status page](../01-current-state/CURRENT_STATUS.md) lists the limits of each.

**Start with evidence and a working camera.** The [16 December district build](../06-development/visual-review-2026-12-16/README.md) is the current comparison. Record the existing input and save behaviour while trying an isolated native 3D client. Reuse the C++ simulation where tests confirm equal outcomes. [ADR-022](../07-decisions/ADR_022_LOW_POLY_CLIENT.md) explains the proposed separation and the decision still needed on rendering technology.

## 3. Roadmap at a glance

R0–R4 are partially implemented. Studio can edit, validate, recover and publish a bounded starter map. River Crossing and the character build still need end-to-end acceptance. In R6, QA-001 and QA-002 are already in progress. R5 and R7–R10 contain planned tasks only. See [current task progress](BACKLOG.md#current-progress).

| Milestone | Outcome | Primary dependencies | Release or proof |
|---|---|---|---|
| **R0 — Recover and record the baseline** | Reproducible builds, current evidence, complete placement/save inventory | Existing repository | Baseline verification record |
| **R1 — Safe authored-content foundation** | Versioned content model, read-only export, validators, IDs and equivalence fixtures | R0 | Unchanged development world represented as content |
| **R2 — First complete editing slice** | CLI, minimal GUI, safe edits, recovery, preview and game loading | R1 | **Studio Alpha 0.1** |
| **R3 — Flat starter area and placement tools** | Full current placement categories and a playable River Crossing blockout | R2 | **Studio Alpha 0.2 / starter blockout** |
| **R4 — Low-poly 3D and starter vertical slice** | Camera, picking, model pipeline, complete district, all player actions, Studio preview and journey comparison | R3 reference map and current 2D evidence | **Walk to the bank**, then six-quest parity |
| **R5 — Gameplay authoring workspaces** | Items, recipes, dialogue, quests, enemies, loot and economy tools, delivered separately | R2 foundation; R3/R4 feedback | Incremental Studio feature releases |
| **R6 — Reliable beta and distribution** | Native performance, compatibility, optional 3D package and rehearsed recovery | R4 and relevant R5 tools | **Opt-in playtest**, then a default-client decision |
| **R7 — Elevation experiment** | Tested surfaces, transitions, targeting and save compatibility | R3 plus relevant R6 compatibility gates | Isolated elevation preview |
| **R8 — Multiple regions and world expansion** | Explicit transitions, regional ownership and measured loading strategy | R4 plus relevant R6 gates | Two connected playable regions |
| **R9 — Multiplayer feasibility and foundation** | Proven network authority and persistence prototype | R0 authority audit; R6 reliability; R8 identity decisions | Small multiplayer technical prototype |
| **R10 — Long-term game expansion** | Companions, bosses, progression breadth and optional persistent-world operations | Depends on each feature, not every earlier milestone | Feature-specific releases |

The milestone numbers organise the work; they are not a rule that every optional project must finish in sequence. Elevation and multiplayer can remain deferred while the flat game improves. Companion or boss prototypes can run locally before multiplayer exists. R5 editors should be built when the game has repeated authoring needs, rather than all at once.

## 4. Workstreams

| Workstream | Near-term focus | Later focus | Decision rule |
|---|---|---|---|
| Engine | Separate simulation, view samples and input decisions | Native 3D client, camera and selection | Preserve committed commands and save bytes across both clients |
| Studio | Retain shared map operations and add validated 3D preview | Specialised content workspaces | One source of truth for placement and collision |
| Game | Play the same route to the bank, then the full journey | More encounters, regions and repeatable content | Compare outcomes before expanding content |
| Presentation | Prove a rig, a tree and a doorway at gameplay scale | Cohesive cast, terrain, menus, lighting, weather and sound | Review in motion on real hardware before mass production |
| Delivery | Reproducible builds, evidence and clear docs | Versioned releases, packaging, support and operations | Completion requires reproducible evidence |

## 5. R0 — Recover and record the baseline

**Goal:** Know what currently works, how to reproduce it and which assumptions a content migration must preserve.

### Deliverables

- Build the current headless configuration and the supported Windows SDL3 client configuration. Record commit, operating system, compiler, CMake, SDL version, configuration, discovered tests and results.
- Trace all terrain, resources, workstations, NPCs, monster spawns, labels, quests and saved-position dependencies. Inventory source ownership and delayed creation stages.
- Record baseline world state before player creation, after player registration and after representative gameplay actions. Identify invariants rather than blindly freezing every incidental runtime value.
- Reproduce the suspected multi-step economy cycle under exact shop/crafting rules and record starting balance, inputs, outputs and net coins. Fix and regression-test a confirmed loop before balance signoff.
- Define a fresh-player test profile alongside the development profile. Record starting items, skills, tutorial state and persistence isolation.
- Reconcile the older documentation PR and existing economy/character documentation with current source. Apply the narrowly evidenced repository cleanup.

### Exit gate

A contributor can reproduce the selected baseline and distinguish any outstanding failure from an untested assumption. Placement sources and save dependencies are accounted for, and the evidence record gives a trustworthy starting point. If one platform is blocked, record the blocker and constrain subsequent claims; do not label a cross-platform release complete.

**Work packages:** ENG-002, GAME-001, GAME-008, DOC-001, DOC-002, STUDIO-001–004.

## 6. R1 — Safe authored-content foundation

**Goal:** Describe the existing world as external content while preserving the current runtime behaviour.

**Current slice:** [Starter-world import](../04-studio/STARTER_WORLD_IMPORT.md) implements the existing 100×100 registry, geography validation and runtime compatibility path. This is a bounded starter-region contract, not arbitrary region/definition authoring.

### Work order

1. Record decisions for the minimal SDL-free model, parser dependency, canonical representation, stable IDs and dependency boundaries.
2. Define coordinates, region dimensions, ground-layer semantics, authored placements, references and resource limits. Keep the actual 100×100 map distinct from illustrative fixtures.
3. Implement schema validation, canonical serialisation and stable ID mappings. Reject unsupported versions, duplicate IDs, invalid dimensions and bad references before constructing a runtime map.
4. Build a **read-only exporter** from the current definitions. Include the constructor-seeded pond, ordered terrain overlays and separate authored placement information.
5. Add semantic baseline comparisons and migration fixtures. Compare the pre-player and post-player lifecycle stages, including delayed NPCs and advanced monsters.
6. Integrate the existing content rules. Resolve canonical spawn-catalogue ownership so externally authored placements can be validated without bypassing spawn authority.

The runtime currently uses tile values for both ground and object occupancy. Export the underlying ground separately and reproduce blocking through an adapter. A resource tile marked TREE is not evidence that its base ground is a tree; ore nodes use the same occupied tile marker. Changing that internal representation is a separate decision.

### Exit gate

An exported baseline is deterministic, validated and complete. Its semantics can be compared with the existing world. Stable authored IDs are separate from runtime creation IDs, and no legacy enum is silently renumbered. Required approach tiles, spawn access and save-position compatibility checks are designed before any map can be published.

**Work packages:** STUDIO-010–012, STUDIO-014–015, STUDIO-050–051, STUDIO-053.

## 7. R2 — First complete editing slice: Studio Alpha 0.1

**Historical implementation notes:** The [20 November review](../06-development/PROJECT_REVIEW_2026-11-20.md) supersedes the unexecuted-test notes below; manual acceptance remains open.

**19 November 2026 reconciliation:** PRs #18–#22 are merged through master
`2e3da94`. The bounded starter editor now supports move/paint, shared history,
guarded sibling saves, dirty-state warnings, save/reopen, temporary game launch,
and collision/spawn/reachability/approach overlays. These complete useful slices
of STUDIO-020–024, STUDIO-030, STUDIO-032 and STUDIO-033, not the whole R2 gate.
**20 November follow-up:** Private accepted-edit crash recovery is implemented and verified. Fixed version manifests and fresh-session selection/rollback are also implemented. In-place replacement,
structured capabilities/diagnostics and broader accessibility remain open.
See the [master acceptance record](../06-development/MASTER_ACCEPTANCE_2026-11-19.md).
Resource/station creation and removal (STUDIO-040) are now implemented with
schema-2 allocation reservations, shared history, guarded save/reopen and a
visible game gathering acceptance. See [placement verification](../06-development/STUDIO_PLACEMENT_VERIFICATION_2026-11-19.md)
and [ADR-018](../07-decisions/ADR_018_BOUNDED_OBJECT_PLACEMENT.md).

The [home movement](../06-development/STUDIO_SPAWN_MOVE_REVIEW_2026-11-19.md) and [spawn settings](../06-development/STUDIO_SPAWN_SETTINGS_2026-11-19.md) work covers existing actors and bounded monster settings. Named villagers stay stationary. The [editor](../04-studio/VISUAL_WORLD_EDITOR.md) retains schema 4 on newer drafts.

GAME-001 provides a [fresh profile](../05-game/FRESH_PLAYER_PROFILE.md) with level-1 skills, bronze tools and no developer gear. Studio defaults to temporary play. An explicit existing save resumes prior progress. GAME-002 and GAME-003 provide the [authored world](../../../content/worlds/README.md) with two crossings, 18 resources, three stations and ten actor homes. The [original blockout](../06-development/RIVER_CROSSING_BLOCKOUT_2026-11-19.md) predates the workshop. Playtest evidence is still needed for navigation and pacing.

The [timber correction](../06-development/STARTER_ECONOMY_2026-11-19.md) removed the confirmed repeatable profit. The first sword and shield together need two normal logs, three copper and three tin. A bought shield costs twenty coins. The [economy ledger](../../EconomyLedger.md) separates historical and current replay timings. The [starter guide findings](../06-development/playtest-research-2026-12-10/starter-journey.md) cover missing tools, capacity failures and the difference between quest credit and recipe needs.

**Goal:** Make one real content change safely from end to end.

### Deliverables

- A feature-gated runtime loader whose unedited import matches the baseline. An explicitly selected rollback mode remains available during migration; a broken content file must not silently look like a successful load.
- Typed commands for inspection, a small paint edit, moving an existing resource, validation, diff, saving and undo/redo. Place/remove operations share the model but need not expose every entity category in the first GUI.
- A CLI with structured diagnostics, stable exit outcomes, explicit file/region targets, base hash checks and documented capabilities. Basic AI usability arrives here.
- Transactional writes with conflict detection, a lock/recheck strategy, recoverable drafts and a clear Draft → Validated → Published workflow. Validation evidence is tied to exact content and validator versions.
- A preview using shared presentation information. Exact renderer/backend selection is recorded in an ADR; authoritative validation remains headless.
- A minimal visual editor with open, inspect, select, move, small paint, undo/redo, dirty state, errors, save/reopen, pan/zoom and keyboard-accessible controls.
- A reproducible playtest launch for the exact edited content and a disposable player profile.

### Demonstration

Move the existing normal tree to a legal tile. The old tile restores its authored ground, the new tile blocks movement correctly, gathering works from an allowed approach, the preview agrees with the game, undo restores the original state and a supported saved player still loads safely. Repeat the same edit through the CLI and compare the result.

### Exit gate

All [Alpha 0.1 gates](RELEASE_GATES.md) pass. Conflict, invalid placement, interrupted save and malformed-content cases preserve the last valid publication. The GUI and CLI use the same command semantics.

**Work packages:** STUDIO-013, STUDIO-020–027, STUDIO-030, STUDIO-032–033, STUDIO-090, relevant STUDIO-052.

## 8. R3 — Placement tools and the flat River Crossing blockout

**Goal:** Use the tools to improve the actual game geography.

### Studio work

Complete current single-tile resource and station placement; named NPC and enemy spawn editing; search/filter; inspectors; selection; basic batch operations; and overlays for occupancy, approach tiles, spawn bounds and required routes. Migrate hardcoded placement categories incrementally while preserving creation order and delayed lifecycle conditions. Larger footprints are a separate runtime feature, not something the editor can make true by drawing a larger sprite.

### Game work

Build a flat River Crossing candidate from the [geography plan](../05-game/RIVER_CROSSING.md). Use the existing terrain vocabulary and explicit legal crossings. Distribute services across connected settlement edges and paths. Keep encounter risk readable, preserve a safe onboarding route and allow optional detours.

Place the existing NPC roles, gatherable tiers and stations deliberately. Proposed counts and coordinates are blockout hypotheses; revise them after observing travel, congestion, visibility and task completion. Avoid filling the whole 100×100 region just because space exists.

### Exit gate

A fresh-player playthrough can reach essential NPCs and services, gather, process materials, equip an improvement, encounter appropriate danger and return safely. Required routes remain validated. The design has no compulsory central service core. The old development fixture remains available for engine regression tests even after a new geography becomes the preferred playtest region.

**Work packages:** STUDIO-031, STUDIO-040–043, STUDIO-052, STUDIO-054; GAME-002–005.

## 9. R4 — Asset pipeline and starter vertical slice

**16 December direction.** The [low-poly client plan](LOW_POLY_3D.md) now leads this milestone. Reference capture has begun. Implementation, visual acceptance, native performance and promotion are open. Use the [R4 task rows](BACKLOG.md#low-poly-3d-client) for dependencies and the [seven views](../05-game/low-poly-3d/README.md) for art direction.

Begin with the existing flat district. Prove one model, actor rig, material set, camera and doorway, then complete the temporary bank journey. Expand to all authored homes, activities, screens and recovery flows only after this works. Preserve the 2D rendering tests. Direct new art production to the 3D pilot. Sprite progress below describes the retained baseline.

Add readable combat and interaction feedback, basic audio with independent volume controls, clear visual state without colour-only signalling and UI text that matches current objectives. Maintain provenance and licence metadata for every external asset. Generated concepts are references until cleaned up and validated as runtime assets.

Run a fresh-player vertical slice: learn movement and interaction, gather material, process it, make or obtain a meaningful upgrade, use banking/shop services, complete an early quest and investigate the region's next threat. Record route time, confusion, deaths, resource waits, food consumption and upgrade acquisition. The earlier 10–15 minute first-upgrade objective is a design target to test, not a measured fact.

**Exit gate:** A new tester can complete the intended loop without developer coaching. Content and presentation failures are triaged; the team has evidence to choose the next improvements. It is acceptable to revise the map or pacing instead of adding more content.

GAME-007 now implements the bounded narrative/quest continuity pass: names and reward rules agree with source, the next quest follows the tutorial, and full details identify both reward contacts. Builds and compiled content validation passed; [implementation and deferred acceptance](../06-development/QUEST_CONTINUITY_2026-11-19.md). Eight bounded LibreSprite batches now render grass/paths, normal tree/stump, player/Mara/furnace, water/banks/stone/copper/tin and bank/table sprites, plus a modular building kit and the first workshop. Contextual variation adds coherent grass patches, maintained/worn/overgrown paths, shallow/deep water, stone conditions, clustered wildflowers, reeds, grass clumps and leaf litter under real trees. Building conditions include new, weathered and repaired surfaces, plus terracotta/slate kit materials; the workshop uses localized repairs. Directional wall caps/windows and corners now form a coherent room, with interior front cutaways. The shared cache covers 1,175 frames across 30 PNGs, with editable masters and reproducible default exports. Client/launcher builds and actual software-renderer captures passed. Bank/shop building assemblies, remaining cast/tiers, audio and general importing remain open. See the [wall-orientation record](../06-development/WALL_ORIENTATION_2026-11-19.md). The 20 November follow-up adds eight-way walking, woodcutting and mining, bronze/iron/steel tool visuals, interruption handling and reward feedback from committed world events. [Woodcutting implementation](../06-development/WOODCUTTING_ANIMATION_2026-11-20.md) and [latest mining record and local checks](../06-development/MINING_ANIMATION_2026-11-20.md). Broader R4 playthrough and presentation acceptance are still required.

### Custom characters

The [original improvement register](../06-development/CUSTOM_CHARACTER_REVIEW_2026-11-22.md) and [shoulder correction](../06-development/SHOULDER_CREST_2026-11-23.md) document earlier fit problems. The [current editor](../06-development/CHARACTER_APPEARANCE_2026-12-10.md) implements one human fit family, the F4 controls and a separate appearance profile. The [walk approval](../06-development/CHARACTER_EIGHT_WAY_WALK_2026-11-26.md) covers both trouser lengths at 60% scale. Keep the original character fallback, editable art and gameplay authority.

Use the [character design](../05-game/CUSTOM_CHARACTERS.md) for the wider acceptance matrix. Compare live and preview timings, near and far hands, shoulder and hem coverage, interrupted edits and return visits before expanding the equipment catalogue. ART-005 remains deferred.

**Work packages** include the [low-poly client tasks](BACKLOG.md#low-poly-3d-client). Preserve original references STUDIO-060–063, ART-001–007, ENG-007, GAME-006–007, GAME-011–012 and QA-005.

## 10. R5 — Gameplay authoring workspaces

**Goal:** Make repeated content creation efficient after the shared foundation is useful.

| Workspace | First useful result | Required checks |
|---|---|---|
| Items and equipment | Author one real item using current supported behaviours | IDs, requirements, stats, stack rules, save compatibility |
| Recipes | Author one real recipe and demonstrate it at the correct station | Inputs/outputs, discovery, patterns, duration, skill rules and economy |
| Dialogue | Author one conversation tied to a current NPC | Reachable choices, session authority, localisation-ready text references |
| Quests | Author one complete quest through existing supported objective types | Prerequisites, objective references, rewards, progress and persistence |
| Enemies and loot | Author one encounter definition and reward table | Spawn identity, combat limits, leash, respawn, RNG and reward integrity |
| Skills, shops and economy | Compare or tune one meaningful progression loop | Prices, sinks, throughput, travel cost and buy-craft-sell checks |

Each workspace is a focused release. Its definition format should reuse the existing validators and authoritative behaviour; it should not become an unrestricted scripting engine. Build the editor around real current needs, and record unsupported behaviours explicitly.

**Exit gate:** Each shipped workspace can produce one real game definition, with tests, documentation and a safe migration path. A workspace not needed by the current game can remain planned while other releases proceed.

**Work packages:** STUDIO-070–074; optional STUDIO-044 only when multi-tile runtime interaction is deliberately implemented.

## 11. R6 — Reliable beta and distribution

Run the [3D release tasks](BACKLOG.md#low-poly-3d-release) and [additional acceptance checks](RELEASE_GATES.md#low-poly-3d-client) for this client. Keep the last tested 2D package available. Switching the default and retiring the old client require separate decisions.

**Goal:** Make the tool/game combination dependable enough for regular use outside its author's machine.

Establish a compatibility matrix for engine versions, authored schema versions, assets and player saves. Produce deterministic content manifests and repeatable distribution packages. Test installation, first launch, normal save/reload, missing assets, invalid content, update and rollback. Record known issues rather than masking them with a fallback.

Measure larger-map and heavy-content workloads before choosing chunking or caching changes. Profile tick work, pathfinding, validation, preview and texture memory. Add operational diagnostics that distinguish source content problems from runtime failures. Keep player data out of issue attachments unless deliberately sanitised.

Finish Git conflict handling, documentation checks and scoped automation. An optional MCP wrapper may expose the existing command surface; it should not introduce a second implementation or unrestricted filesystem access. Version capabilities so an AI can identify supported commands.

**Exit gate:** The chosen beta scope has reproducible builds, release evidence, compatibility tests, user workflows and rollback. The release commit has recorded local build and regression results for the chosen platforms.

**Work packages:** STUDIO-091–094; REL-001–003; QA-001–003.

## 12. R7 — Elevation experiment

**Goal.** Prove higher and lower ground without destabilising the flat game. This simulation change remains independent of 3D rendering. R4 may show relief on scenery while retaining the ground contract.

Use an isolated 24×24 test map. Introduce explicit surface identity and transitions, then test stairs/ramps, cliff blocking, diagonal corners, NPC movement, interaction and combat reach, camera selection, rendering order, respawn and save/reload. Add overlapping walkable surfaces only after basic transitions work.

Artwork that looks raised does not create elevation. A bridge drawn above water is not enough to allow a character on the bridge and another below it. Those cases need explicit positions, navigation and interaction rules.

**Exit gate:** The isolated fixture and all flat-map regression tests pass. Only then consider applying elevation to River Crossing. Keep the flat starter region viable if the experiment is postponed.

**Work packages:** STUDIO-080–084; ENG-010 where an occupancy refactor becomes necessary.

## 13. R8 — Multiple regions and world expansion

**Goal:** Connect two real playable regions with explicit identity and transition rules.

Define boundary exits, destination entry points, loading responsibilities, content references and player position ownership. Validate that exits are reciprocal where intended and that invalid destinations fail predictably. Decide how NPCs, projectiles if later introduced, drops, recovery piles and quests behave across boundaries. Measure memory and transition behaviour before adopting streaming or chunking.

**Exit gate:** A player can travel between two regions, save and reload on either side, recover safely from a removed/blocked destination and retain valid progression. A two-region implementation is not yet evidence of a large persistent online world.

**Work packages:** WORLD-001–004. Elevation is optional unless the particular region design requires it.

## 14. R9 — Multiplayer feasibility and foundation

**Goal:** Determine whether and how the current architecture can support a small authoritative multiplayer prototype.

Audit every player mutation and input path, including direct client-side changes. Design commands, sequence/identity rules, validation, snapshots, tick ownership and error handling. Prototype a dedicated runtime with two clients using a controlled local test environment. Test invalid commands, duplicate/reordered messages, disconnect/reconnect, contention and player-state persistence.

Choose protocol, transport, persistence backend and identity/security requirements through ADRs after a concrete prototype requirement exists. Do not infer production readiness from the existing command queue or fixed tick.

**Exit gate:** Two clients observe consistent authoritative results, and a documented failure experiment demonstrates recovery. Broader internet hosting, moderation, operations and capacity are separately scoped.

**Work packages:** NET-001–005.

## 15. R10 — Long-term game expansion

| Direction | Small first experiment | Evidence needed before expansion |
|---|---|---|
| Collectible companions | One companion with acquisition, following and persistence | Clear role, reliable navigation, fair progression and readable UI |
| Repeatable bosses | One encounter with a learnable mechanic and reward loop | Combat readability, recovery, repeat value and reward balance |
| Additional professions and recipes | One profession or branch that uses existing resources meaningfully | Useful inputs/sinks and an enjoyable loop |
| Larger regions and dungeons | One distinct region with a specific player purpose | Route, content and performance evidence |
| Persistent online world | A bounded hosted playtest after R9 | Authority, data integrity, operations, moderation and recovery procedures |

These are aspirations, not promised release dates. Keep features that reinforce the proven game loop; reconsider those that only enlarge maintenance cost.

## 16. Current executable work order

**16 December · [3D renderer and camera running on Windows](../06-development/preview-3d-2026-12-16/README.md).** The native experiment covers part of orders 1 and 2. Next, record the comparison inputs and replace the temporary traveller with a shared game session. Check the imported rig, stale selections and high-DPI input before taking the bank route through gameplay.

**Low-poly 3D is the active direction.** The [delivery plan](LOW_POLY_3D.md) owns the route, scope and checklists. Track status in the [backlog](BACKLOG.md#low-poly-3d-client). Earlier 2D art suggestions are reference material. Resolve shared bugs and fallback regressions as needed.

| Order | Outcome | Evidence required to continue |
|---|---|---|
| 1 · QA-006 and ENG-009 | Reproducible 2D comparison and a separate renderer experiment | Record the map and story check, input traces, hardware, shader packaging and a controllable camera with depth. |
| 2 · ENG-008, ART-008 and ENG-011 | Share commands, load the first rigged assets and select the right target | Verify a wall, tree, actor and entrance from four camera headings. Demonstrate no headless dependency on graphics. |
| 3 · GAME-013 | Temporary play from spawn to the bank | Talk to Mara, enter, deposit, filter, withdraw, leave and repeat. Compare with the 2D route and review in motion. |
| 4 · District production | Complete cast, animations, lighting, accessible UI, services, Studio preview and story | Meet the [full feature matrix](LOW_POLY_3D.md#district-and-feature-coverage) and QA-007 checks. Preserve 2D authoring and game behaviour. |
| 5 · QA-008, REL-005 and REL-006 | A reversible 3D release | Native performance, clean installation, isolated progress, rollback and explicit acceptance before any default change. |

### Continuing player and release checks

Keep the following cross-project checks during migration. Their order applies to release safety and player testing.

Use the [district baseline](../01-current-state/EVIDENCE_LEDGER.md#low-poly-migration-baseline) for current results and the [earlier integrated review](../06-development/RIVER_CROSSING_REVIEW_2026-12-16.md) for background. The timings below are from earlier revisions.

The [research IDs](../06-development/playtest-research-2026-12-10/README.md) track playtest findings. The [save safety build](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md) addresses S1 and S2 for local sessions. S3 and J1–J3 now have [source changes and focused tests](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md). Rebuild the pinned source, verify the ZIP and repeat both routes before judging pacing.

| Order | Work | Evidence needed to proceed |
|---|---|---|
| 1 · Protect progress | S1–S3 · QA-002, REL-002, GAME-011 | Keep [ownership and recovery checks](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#windows-verification) green. Verify both launchers from a fresh extraction, saved appearance after relaunch, recovery to a separate slot and an unchanged developer save. |
| 2 · Make the first visit recoverable | J1–J3 · GAME-004, GAME-005, GAME-007 | [Quest acceptance, missing tools and capacity tests](../06-development/playtest-research-2026-12-10/starter-journey.md) agree with the journal, bag, bank and committed rewards on both routes. |
| 3 · Test pacing and input | C1, U1–U4 · GAME-004, QA-003, ART-003, GAME-012 | [Compare the first fight](../06-development/playtest-research-2026-12-10/combat.md) with a control, including XP, food and repeat rewards. Reproduce and retest clicks, text scale and interrupted drafts. |
| 4 · Observe a complete journey | W1–W2 · GAME-005, ART-002, ART-004, QA-005 | [Observe the route](../06-development/playtest-research-2026-12-10/validation.md) from a new character through reload. Record landmark recognition, appearance, remaining quests, GPU rendering and sound on a real device. |

The first deliberate upgrade target of 10–15 minutes remains a hypothesis. In the prepared replay, tick 454 marks food purchase. The tutorial return to Mara is tick 741. See the [timed stages](../06-development/STARTER_COMBAT_RECOVERY_2026-11-20.md). Keep REL-004 complete and the owner-deferred ART-005 separate.

## 17. Scheduling and scope control

No calendar dates or total completion percentage are promised in this roadmap. Contributor availability, baseline recovery and implementation unknowns have not been measured. After R0, estimate the next two or three work packages using observed delivery time and technical uncertainty. Keep later milestones as outcome-based planning.

Use one active implementation slice per contributor, with clear file ownership for parallel work. Limit work in progress. At each milestone review, inspect the demo, evidence, unresolved risks and player feedback; decide whether to continue, narrow, revise or defer the next investment.

## 18. How the roadmap evolves

Update a task status only with evidence. Preserve IDs when moving a task between milestones, record the reason and update dependencies. Archive obsolete decisions rather than silently losing them. When a release is complete, link the exact tag/commit, validation record, known issues and user documentation.

Use [current status](../01-current-state/CURRENT_STATUS.md) to check the build and [section 16](#16-current-executable-work-order) to select work.
