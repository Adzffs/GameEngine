# Embervale handbook

**Next game milestone · [Low-poly 3D migration](02-roadmap/LOW_POLY_3D.md)** · [Visual direction](05-game/low-poly-3d/README.md) · [Client design](07-decisions/ADR_022_LOW_POLY_CLIENT.md) · [Implementation backlog](02-roadmap/BACKLOG.md#low-poly-3d-client)

[Run the playable Windows 3D game](06-development/game-3d-2026-12-16/README.md) · [Earlier camera study](06-development/preview-3d-2026-12-16/README.md) · [Reference checks](02-roadmap/LOW_POLY_3D.md#reproduce-the-baseline). Use the 2D client for persistent characters.

**16 December** · [Visual review, research, banking and next art passes](06-development/visual-review-2026-12-16/README.md) · [Current district map](../../content/worlds/river-crossing.districts.svg)

[Phase 4 district life and player animation fix](06-development/DISTRICT_LIFE_2026-12-16.md)

[Phase 2 story route and completion evidence](06-development/RIVER_CROSSING_STORY_2026-12-16.md)

[16 December integrated playtest, findings and game plan](06-development/RIVER_CROSSING_REVIEW_2026-12-16.md)

**11 December 2026** · [Repository](../../README.md) · [Current status](01-current-state/CURRENT_STATUS.md) · [Changelog](../../CHANGELOG.md) · [Documentation review](06-development/DOCUMENTATION_REVIEW_2026-12-10.md)

## Start with the question you have

| I want to… | Read first | Then use |
|---|---|---|
| Play River Crossing | [First visit, controls and saves](05-game/CONTROLS_AND_RECOVERY.md) | [Character editor](06-development/CHARACTER_APPEARANCE_2026-12-10.md) |
| Understand what works | [Current status](01-current-state/CURRENT_STATUS.md) | [Evidence and limitations](01-current-state/EVIDENCE_LEDGER.md) |
| Decide what to fix | [Known playtest issues](06-development/playtest-research-2026-12-10/README.md) | [Work order](02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) · [Task status](02-roadmap/BACKLOG.md) |
| Change the map | [Visual editor](04-studio/VISUAL_WORLD_EDITOR.md) | [District map](../../content/worlds/river-crossing.districts.svg) · [Design](05-game/RIVER_CROSSING.md) |
| Add art or equipment | [Character workflow](05-game/CUSTOM_CHARACTER_WORKFLOW.md) | [Shared motion](05-game/ANIMATION_GUIDE.md) · [Held items](06-development/CHARACTER_HELD_ITEMS_2026-11-26.md) |
| Build, test or package | [Getting started](06-development/GETTING_STARTED.md) | [Tests](06-development/TESTING.md) · [Release process](06-development/RELEASE_PROCESS.md) |
| Find an earlier result | [Dated reports by subject](06-development/REPORTS.md) | [Development history](01-current-state/DEVELOPMENT_HISTORY.md) |

## Suggested reading paths

**First visit** — The [new launcher](06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md) is under review. Choose Slot 01 for an earlier River Crossing save. The previous Windows ZIP still uses `Play Embervale.cmd` and `Recover Embervale.cmd`. Back up the whole saves folder with the game closed. [Controls and recovery](05-game/CONTROLS_AND_RECOVERY.md) · [Earlier package checks](06-development/PLAYER_SAVE_SAFETY_2026-12-11.md)

**Returning to development** — Check the branch and current status, pick a backlog item and read its acceptance criterion. Consult dated evidence for the exact build in question. The roadmap owns work order. Tutorial research and design proposals do not mark tasks complete.

## Complete document catalogue

### Project orientation

[Project overview](00-overview/PROJECT_OVERVIEW.md) · [Product requirements](00-overview/PRODUCT_REQUIREMENTS.md) · [Glossary](00-overview/GLOSSARY.md)

### What has been built

[Current implementation](01-current-state/CURRENT_STATUS.md) · [Evidence ledger](01-current-state/EVIDENCE_LEDGER.md) · [Repository guide](01-current-state/REPOSITORY_GUIDE.md) · [Original systems inventory](01-current-state/IMPLEMENTED_SYSTEMS.md) · [History](01-current-state/DEVELOPMENT_HISTORY.md)

### What happens next

[Master roadmap](02-roadmap/MASTER_ROADMAP.md) · [Backlog](02-roadmap/BACKLOG.md) · [Machine-readable backlog](02-roadmap/BACKLOG.json) · [Release gates](02-roadmap/RELEASE_GATES.md)

### How the runtime and data fit together

[Architecture](03-engine/ARCHITECTURE.md) · [Content model](03-engine/CONTENT_MODEL.md) · [Save compatibility](03-engine/SAVE_COMPATIBILITY.md) · [Compiled starter baseline](03-engine/STARTER_WORLD_BASELINE.md)

### Tools for people and AI

| Workflow | Guides |
|---|---|
| Plan and edit | [Studio design](04-studio/STUDIO_DESIGN.md) · [Editor workflows](04-studio/EDITOR_WORKFLOWS.md) · [Visual editor](04-studio/VISUAL_WORLD_EDITOR.md) · [CLI and AI contract](04-studio/CLI_AND_AI_CONTRACT.md) |
| Undo, save and recover | [History](04-studio/BOUNDED_UNDO_REDO.md) · [Guarded drafts](04-studio/GUARDED_DRAFT_REVISIONS.md) · [Editor recovery](04-studio/EDITOR_RECOVERY.md) |
| Exchange and publish | [Export](04-studio/STARTER_WORLD_EXPORT.md) · [Import](04-studio/STARTER_WORLD_IMPORT.md) · [Publication](04-studio/WORLD_PUBLICATION.md) · [Version folders](../../content/published/README.md) |

### The player experience

| Subject | Guides |
|---|---|
| Game and region | [Game design](05-game/GAME_DESIGN.md) · [River Crossing](05-game/RIVER_CROSSING.md) · [World files](../../content/worlds/README.md) · [Content catalogue](05-game/CONTENT_CATALOGUE.md) |
| Progress and recovery | [Controls](05-game/CONTROLS_AND_RECOVERY.md) · [Fresh character](05-game/FRESH_PLAYER_PROFILE.md) · [First-session research](06-development/playtest-research-2026-12-10/starter-journey.md) |
| Art production | [Art and audio](05-game/ART_AND_AUDIO.md) · [Asset resource limits](05-game/ASSET_RESOURCE_LIMITS.md) · [Animation](05-game/ANIMATION_GUIDE.md) |
| Character production | [Design](05-game/CUSTOM_CHARACTERS.md) · [Workflow](05-game/CUSTOM_CHARACTER_WORKFLOW.md) · [Pilot and revisions](../../assets/embervale/custom-character-pilot/README.md) |

### Repeatable development

[Setup](06-development/GETTING_STARTED.md) · [Contribution process](06-development/CONTRIBUTING.md) · [Tests](06-development/TESTING.md) · [Release process](06-development/RELEASE_PROCESS.md) · [Security and reliability](06-development/SECURITY_AND_RELIABILITY.md) · [Documentation maintenance](06-development/DOCUMENTATION_MAINTENANCE.md) · [Original cleanup](06-development/REPOSITORY_CLEANUP.md) · [Development reports](06-development/REPORTS.md)

### Decisions and unresolved work

[Decision register](07-decisions/DECISIONS.md) · [Risk register](07-decisions/RISKS_AND_QUESTIONS.md)

[016 · Export](07-decisions/ADR_016_READ_ONLY_WORLD_EXPORT.md) · [017 · Import](07-decisions/ADR_017_BOUNDED_STARTER_WORLD_IMPORT.md) · [018 · Placement](07-decisions/ADR_018_BOUNDED_OBJECT_PLACEMENT.md) · [019 · Spawn settings](07-decisions/ADR_019_BOUNDED_SPAWN_SETTINGS.md) · [020 · Buildings](07-decisions/ADR_020_STATIC_BUILDING_SHELLS.md) · [021 · Appearance](07-decisions/ADR_021_MODULAR_CHARACTER_APPEARANCE.md)

### Reusable work records

[Feature spec](08-templates/FEATURE_SPEC.md) · [Bug report](08-templates/BUG_REPORT.md) · [Playtest report](08-templates/PLAYTEST_REPORT.md) · [Decision template](08-templates/ADR_TEMPLATE.md) · [Content change](08-templates/CONTENT_CHANGE_CHECKLIST.md) · [Work session](08-templates/WORK_SESSION.md)

GitHub forms · [Bug](../../.github/ISSUE_TEMPLATE/bug_report.md) · [Feature](../../.github/ISSUE_TEMPLATE/feature_request.md) · [Pull request](../../.github/PULL_REQUEST_TEMPLATE.md)

## Existing specialist references

[Player persistence](../DevelopmentPlayerPersistence.md) · [Starter cast and voices](../StarterCharacters.md) · [Economy ledger](../EconomyLedger.md)

## Visual planning reference

Use the [authored overview](../../content/worlds/river-crossing.overview.svg) to inspect the playable layout. The [planning image](assets/river-crossing-proposed.png), [vector drawing](assets/river-crossing-proposed.svg) and [plotting script](assets/render_river_crossing.py) preserve the earlier proposal.

## Keeping this useful

Update the owning guide when behaviour changes. Add new evidence to the [report index](06-development/REPORTS.md) and follow [documentation maintenance](06-development/DOCUMENTATION_MAINTENANCE.md) for checks.
