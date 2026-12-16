# Development reports by subject

**16 December · [3D gameplay](game-3d-2026-12-16/README.md)** · Live session, bank journey, gathering, combat and native test captures.

**16 December · [3D renderer and camera](preview-3d-2026-12-16/README.md)** · Native preview, nine viewpoints, controls, build commands and test evidence.

**16 December · 3D planning.** [Source and baseline evidence](../01-current-state/EVIDENCE_LEDGER.md#low-poly-migration-baseline) · [Concept studies and prompts](../05-game/low-poly-3d/README.md) · [Architecture proposal](../07-decisions/ADR_022_LOW_POLY_CLIENT.md) · [First playable target](../02-roadmap/LOW_POLY_3D.md)

**16 December · [River Crossing visual review](visual-review-2026-12-16/README.md)** covers terrain, district navigation, the staffed bank, resident idle animation, HUD, matched captures and acceptance work.

[Handbook](../README.md) · [Current build](../01-current-state/CURRENT_STATUS.md) · [Evidence ledger](../01-current-state/EVIDENCE_LEDGER.md) · [Development history](../01-current-state/DEVELOPMENT_HISTORY.md)

Each report describes a particular build or experiment. Follow its source pin for reproduction. Use the current guides for instructions.

## December reviews

| Record | What to look for |
|---|---|
| [Character launcher and starter journey](./RIVER_CROSSING_LAUNCHER_2026-12-11.md) | Slot selection, recovery, Mara’s quest counters, tool protection, reward capacity and pending Windows checks |
| [Player save safety and integration review](./PLAYER_SAVE_SAFETY_2026-12-11.md) | Single-session ownership, interruption tests, Windows recovery launcher and the archive of the earlier art draft |
| [Documentation audit](DOCUMENTATION_REVIEW_2026-12-10.md) | Corrections, consolidation, checks and work still missing |
| [River Crossing playtest](playtest-research-2026-12-10/README.md) | [Saves](playtest-research-2026-12-10/saves-and-launch.md) · [Quest and inventory issues](playtest-research-2026-12-10/starter-journey.md) · [Combat study](playtest-research-2026-12-10/combat.md) · [Raw results](playtest-research-2026-12-10/mossling-runs.csv) · [UI and world](playtest-research-2026-12-10/interface-and-world.md) · [Test plan](playtest-research-2026-12-10/validation.md) |

[Appearance and clothing](#appearance-and-clothing) · [Starter journey and economy](#starter-journey-and-economy) · [Player data, testing and integration](#player-data-testing-and-integration) · [World art, animation and audio](#world-art-animation-and-audio) · [Studio and world formats](#studio-and-world-formats)

## Appearance and clothing

The F4 guide describes the playable character. The older fit reports preserve each correction and its limits.

| Date | Evidence |
|---|---|
| 2026-12-10 | [Character appearance and shared actions](CHARACTER_APPEARANCE_2026-12-10.md) |
| 2026-11-26 | [Held items on the fitted character](CHARACTER_HELD_ITEMS_2026-11-26.md) |
| 2026-11-26 | [Eight-way custom character walk in River Crossing](CHARACTER_EIGHT_WAY_WALK_2026-11-26.md) |
| 2026-11-26 | [East-to-north walk beside Mara](CHARACTER_NORTH_WALK_2026-11-26.md) |
| 2026-11-26 | [East-to-west walk beside Mara](CHARACTER_WEST_WALK_2026-11-26.md) |
| 2026-11-25 | [East-facing character walk in River Crossing](CHARACTER_EAST_WALK_2026-11-25.md) |
| 2026-11-25 | [Custom character fit in River Crossing](CHARACTER_FIT_2026-11-25.md) |
| 2026-11-23 | [Top shoulder ridge correction](SHOULDER_CREST_2026-11-23.md) |
| 2026-11-22 | [Garment alignment correction](GARMENT_ALIGNMENT_2026-11-22.md) |
| 2026-11-22 | [Shoulder and leg coverage correction](GARMENT_COVERAGE_2026-11-22.md) |
| 2026-11-22 | [Trouser fit correction](TROUSER_FIT_2026-11-22.md) |
| 2026-11-22 | [Tunic fit correction: v2](TUNIC_FIT_2026-11-22.md) |
| 2026-11-22 | [Custom character pilot review and improvements](CUSTOM_CHARACTER_REVIEW_2026-11-22.md) |

## Starter journey and economy

Compare scripted routes with the December playtest. Use [Getting started](GETTING_STARTED.md) for current launch commands.

| Date | Evidence |
|---|---|
| 2026-11-20 | [Starter combat, food and recovery verification](STARTER_COMBAT_RECOVERY_2026-11-20.md) |
| 2026-11-19 | [Starter quest and dialogue continuity](QUEST_CONTINUITY_2026-11-19.md) |
| 2026-11-19 | [Starter upgrade journey](STARTER_UPGRADE_JOURNEY_2026-11-19.md) |
| 2026-11-19 | [Starter economy correction](STARTER_ECONOMY_2026-11-19.md) |
| 2026-11-19 | [Fresh-player profile implementation record](FRESH_PLAYER_PROFILE_2026-11-19.md) |
| 2026-11-19 | [River Crossing blockout implementation](RIVER_CROSSING_BLOCKOUT_2026-11-19.md) |
| 2026-11-19 | [Local River Crossing launch correction](LOCAL_RIVER_LAUNCH_2026-11-19.md) |

## Player data, testing and integration

The integration and Windows reports supersede the earlier handoffs for those builds. The [save investigation](playtest-research-2026-12-10/saves-and-launch.md) adds two outstanding cases.

| Date | Evidence |
|---|---|
| 2026-11-20 | [Periodic player autosave](PLAYER_AUTOSAVE_2026-11-20.md) |
| 2026-11-20 | [Windows usability verification](WINDOWS_USABILITY_2026-11-20.md) |
| 2026-11-20 | [Recovered player action integration](PLAYER_ACTION_INTEGRATION_2026-11-20.md) |
| 2026-11-20 | [River Crossing usability review and recovery handoff](USABILITY_REVIEW_2026-11-20.md) |
| 2026-11-20 | [Animation integration, starter checks and sound handoff](INTEGRATION_HANDOFF_2026-11-20.md) |
| 2026-11-20 | [Full project and roadmap review](PROJECT_REVIEW_2026-11-20.md) |
| 2026-11-19 | [Master acceptance](MASTER_ACCEPTANCE_2026-11-19.md) |
| 2026-11-18 | [Baseline and starter-world export verification](BASELINE_VERIFICATION_2026-11-18.md) |

## World art, animation and audio

Use these records to compare specific captures, resource budgets and timing. See the [animation guide](../05-game/ANIMATION_GUIDE.md) for the shared process.

| Date | Evidence |
|---|---|
| 2026-11-20 | [Action audio and runtime asset packaging](ACTION_AUDIO_2026-11-20.md) |
| 2026-11-20 | [Player animation research and polish findings](ANIMATION_RESEARCH_2026-11-20.md) |
| 2026-11-20 | [Sprite resource validation and measured memory costs](ASSET_RESOURCE_VALIDATION_2026-11-20.md) |
| 2026-11-20 | [Melee attack animations and visible equipment](MELEE_RENDERING_2026-11-20.md) |
| 2026-11-20 | [Mining animation and ore feedback](MINING_ANIMATION_2026-11-20.md) |
| 2026-11-20 | [Eight-way default character animation](PLAYER_EIGHT_WAY_2026-11-20.md) |
| 2026-11-20 | [Woodcutting animation and gathering feedback](WOODCUTTING_ANIMATION_2026-11-20.md) |
| 2026-11-19 | [Player walk-cycle continuity correction](WALK_CYCLE_CONTINUITY_2026-11-19.md) |
| 2026-11-19 | [Correct wall orientation inside the workshop](WALL_ORIENTATION_2026-11-19.md) |
| 2026-11-19 | [Landscape variation, leaf litter and building condition](WORLD_VARIATION_2026-11-19.md) |
| 2026-11-19 | [First workshop and modular building kit](BUILDING_RENDERING_2026-11-19.md) |
| 2026-11-19 | [Bank chest and crafting table in River Crossing](SERVICE_RENDERING_2026-11-19.md) |
| 2026-11-19 | [River banks, stone floors and mining sprites](ENVIRONMENT_RENDERING_2026-11-19.md) |
| 2026-11-19 | [Player, Mara, furnace and first walk cycle](CAST_RENDERING_2026-11-19.md) |
| 2026-11-19 | [First forest kit in the game](FOREST_RENDERING_2026-11-19.md) |

## Studio and world formats

The early experiments explain how the editing tools evolved. Use the [visual editor guide](../04-studio/VISUAL_WORLD_EDITOR.md) for current controls.

| Date | Evidence |
|---|---|
| 2026-11-20 | [Fixed world publication and selected-version launch](WORLD_PUBLICATION_2026-11-20.md) |
| 2026-11-20 | [Editor recovery and interrupted draft writes](EDITOR_RECOVERY_2026-11-20.md) |
| 2026-11-19 | [Studio Windows integration verification](STUDIO_WINDOWS_INTEGRATION_VERIFICATION_2026-11-19.md) |
| 2026-11-19 | [Studio spawn settings implementation](STUDIO_SPAWN_SETTINGS_2026-11-19.md) |
| 2026-11-19 | [NPC/enemy home movement — implementation record](STUDIO_SPAWN_MOVE_REVIEW_2026-11-19.md) |
| 2026-11-19 | [Resource/station placement verification](STUDIO_PLACEMENT_VERIFICATION_2026-11-19.md) |
| 2026-11-18 | [Bounded draft-save evidence](GUARDED_DRAFT_VERIFICATION_2026-11-18.md) |
| 2026-11-18 | [Starter-world runtime import verification](RUNTIME_IMPORT_VERIFICATION_2026-11-18.md) |
| 2026-11-18 | [Studio viewport navigation verification](STUDIO_VIEWPORT_NAVIGATION_VERIFICATION_2026-11-18.md) |
| 2026-11-18 | [Bounded starter-world terrain paint](STUDIO_TERRAIN_PAINT_EXPERIMENT_2026-11-18.md) |
| 2026-11-18 | [Terminal editor bridge](STUDIO_SESSION_VERIFICATION_2026-11-18.md) |
| 2026-11-18 | [Studio real-executable bridge regression gate](STUDIO_REAL_BRIDGE_INTEGRATION_GATE_2026-11-18.md) |
| 2026-11-18 | [First move-preview slice](STUDIO_MOVE_PREVIEW_2026-11-18.md) |
| 2026-11-18 | [First placement-history slice](STUDIO_HISTORY_VERIFICATION_2026-11-18.md) |
| 2026-11-18 | [Authoritative world-editor terrain view](STUDIO_AUTHORITATIVE_TERRAIN_VIEW_2026-11-18.md) |
