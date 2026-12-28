# Risk register and open questions

**11 December 2026** · [Current status](../01-current-state/CURRENT_STATUS.md) · [Work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order)

## Open playtest findings

These are review references, independent of the numbered backlog. “Open” means the fix or acceptance evidence is outstanding.

| Finding | Risk and evidence | Retest before closure |
|---|---|---|
| [S1–S2 · Player data](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md) | The Windows candidate blocks competing owners and preserves a usable interrupted copy. Older builds can still bypass the lock. | Retain process and interrupt tests. Verify native dialogs, storage exhaustion, POSIX ownership and recovery on target filesystems. |
| [S3 · Launch selection](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md) | The previous ZIP starts a development character on direct launch. The source candidate unifies the two entry points. | Verify a clean extraction, saved and temporary modes, busy-slot retry and relaunch with the expected character and appearance. |
| [J1–J3 · Starter journey](../06-development/playtest-research-2026-12-10/starter-journey.md) | The candidate separates material needs and quest credit, guards the last usable tools and reports actual delivery. An already stranded player may have spent the side reward. A bag can still fill during combat. | Repeat both routes, including late acceptance, spent rewards, 0–2 free slots and a reload. Check that no replacement or lost loot can be claimed twice. |
| [C1 · First fight](../06-development/playtest-research-2026-12-10/combat.md) | Prolonged zero-damage streaks. Faster alternatives can change food use, XP and reward frequency. | Compare candidate and control with players and measure repeat cycles. |
| [U1–U4 · UI and appearance](../06-development/playtest-research-2026-12-10/interface-and-world.md) | Blocked clicks, clipped labels, interrupted drafts and preview discrepancies. | Repeat captured interactions at different scales. Compare preview to real poses and verify explicit Apply. |
| [W1–W2 · World clarity](../06-development/playtest-research-2026-12-10/interface-and-world.md#w1-make-the-existing-route-readable) | Landmarks and placeholder silhouettes may be hard to read. | Observe routes and recognition on actual hardware. Preserve the [prior fit corrections](../06-development/CUSTOM_CHARACTER_REVIEW_2026-11-22.md). |

## 20 November review disposition

The [earlier review](../06-development/PROJECT_REVIEW_2026-11-20.md) addressed failed existing-primary loads, crafting escrow and inventory overflow. The [later integration](../06-development/PLAYER_ACTION_INTEGRATION_2026-11-20.md) completed REL-004. Those fixes do not cover all December cases.

## 1. Immediate findings

| ID | Finding | Evidence and effect | Next action |
|---|---|---|---|
| RISK-002 | Development defaults are boosted | A no-argument launch creates a biased progression test | Use the [fresh profile](../05-game/FRESH_PLAYER_PROFILE.md) and record the exact launch mode. Continue human acceptance under GAME-005. |
| RISK-003 | Ground and occupied tiles are mixed | Resource/station creation overwrites tile markers; moving a resource can lose base ground if exported naïvely | Export and runtime import preserve base ground; retain this contract in shared move/delete operations |
| RISK-004 | Spawn catalogue and lifecycle are authoritative | External coordinates cannot bypass canonical equality checks; delayed actors and creation order affect behaviour | Selected per-world spawns and staged creation now preserve this boundary; broaden providers only with definition-specific tests |
| RISK-005 | Saved coordinates can become invalid | The imported starter path now handles player, death-spawn and recovery accessibility; broader region/version migrations remain open | STUDIO-053: retain tested position handling when widening content scope |
| RISK-006 | Current map writes require validated bounds | External content expands input surface before unchecked tile access | Implemented bounded parser and runtime validator reject unsafe starter input; retain limits for future extensions |
| RISK-007 | Baseline narrative/economy drift; bounded current correction delivered | Ledger and canonical Cinder Warden objectives/reward wording now agree with source | [Current continuity](../06-development/QUEST_CONTINUITY_2026-11-19.md); full quest-chain/visible acceptance remains deferred |
| RISK-008 | Earlier local editor files and ignore rules | Tracked machine settings could interfere with another checkout | Addressed by the [initial cleanup](../06-development/REPOSITORY_CLEANUP.md). Check new build paths as tools evolve. |
| RISK-009 | Timber arbitrage reproduced and corrected | Old cycle gained 21 coins; current whole cycle loses 6 | [Production before/after evidence](../06-development/STARTER_ECONOMY_2026-11-19.md). The [December replay](../../EconomyLedger.md) confirmed the loss of six coins per cycle. Broader balance remains open |

These statements are grounded in the [evidence ledger](../01-current-state/EVIDENCE_LEDGER.md) and pinned source references there. Earlier documentation cleanup addresses RISK-008 and factual parts of RISK-007. The runtime-import slice adds bounded handling for RISK-003–006; wider authoring and migration remain scoped work.

## 2. Design and delivery risks

| ID | Risk | Trigger to watch | Mitigation / owner role |
|---|---|---|---|
| RISK-011 | AI or concurrent tools overwrite newer edits | Mismatched base hash, external file change during save | Shared guarded transactions; Studio maintainer |
| RISK-012 | Canonical sorting changes runtime initialization | Imported IDs or actor timing differ despite visually identical map | Separate serialisation order from lifecycle mapping; engine maintainer |
| RISK-013 | Invalid drafts become runtime content | Draft saved without gameplay validation is selected for play | Separate draft/publication paths and exact validation proof; tool maintainer |
| RISK-014 | Preview diverges from game rules | Image looks passable but pathfinding rejects route | Shared semantic data and integration checks; engine/tool maintainers |
| RISK-015 | Editor scope consumes game development | Many panels, no end-to-end playable content change | Freeze Alpha 0.1 and ship real demonstrations; project owner |
| RISK-016 | Settlement recreates a central hub | Every errand requires the same crossing/service cluster | Observe route usage and distribute necessary functions; game designer |
| RISK-017 | Art production outpaces pipeline | Large atlas exists before pivots/frames/provenance are validated | Small real-scale art pilot; presentation maintainer |
| RISK-018 | Elevation corrupts flat assumptions | Coordinate, selection or save code assumes x/y alone | Isolated fixture and explicit surface contract; engine maintainer |
| RISK-019 | Performance work is speculative | Architecture grows without reproducible slow workload | Profile current/map-scale scenarios first; engine maintainer |
| RISK-020 | Documentation becomes a second outdated system | Feature changes without status/source updates | Update docs in same PR; regular evidence refresh; change author |
| RISK-021 | Release package lacks usable setup/recovery | Works only on author machine or changes save location | Clean-environment install/update/rollback checks; release maintainer |
| RISK-022 | Online scope exceeds proven authority | Client-local mutations or unbounded commands reach server | R9 command audit and failure prototype; networking maintainer |

Owner roles describe responsibilities; they do not assert that additional team members exist. The project owner can assign or combine them.

### 27 December 2026 — public title and discoverability (RISK-023)

Open; applies to REL-001/003 and future public website, storefront and community identities, not to GAME-006 local development.

- Confirmed independent product: [Embervale on Steam](https://store.steampowered.com/app/2364430/Embervale/), app 2364430, developer/publisher Embervale.TV, released 12 June 2025. It is a fantasy RPG with MMO features; this is not the Adzffs/GameEngine project.
- The exact public-facing title and overlapping product category create a credible discovery/confusion risk even without a registered mark. A subtitle alone is not assumed to resolve it.
- This is a preliminary public listing check, not a finding of infringement, trademark registration, ownership or legal availability. The [UK IPO search guidance](https://www.gov.uk/search-for-trademark) and [pre-application guidance](https://www.gov.uk/how-to-register-a-trade-mark/before-you-apply) describe further checks; the register itself and other target territories have not been cleared.

**Disposition:** retain Embervale as the internal working name and retain all world, map, quest, asset, code, save and repository identifiers. Continue the selected River Crossing acceptance pin unchanged. Before committing to a public product title, domain, storefront art, public community name or trademark application:

1. Record exact and similar title searches in the UK IPO register and relevant intended markets, including relevant game/software/entertainment goods and services; record search terms, results, dates and limitations.
2. Check storefronts, ordinary web search, potential domains and community handle collisions for shortlisted names; do not purchase or reserve anything.
3. Present the project owner with keep/qualify/rename options and migration cost; seek qualified advice if rights remain uncertain. No public branding decision or spending without explicit owner approval.
4. Record the approved public name separately from durable internal IDs and save compatibility. Update release metadata and website/community plans only after that decision.

Review: 27 December 22:00 UTC, master `756d207`, PR #74 head `0a9eed3`, both roadmap/backlog versions, open issue #52/#53, 29 open PRs and all 28 other changed-file inventories. #51 remains proposed lore; #50 already changes this register as an ancestor, no independent sibling edit identified. Native checkout failed DNS again. This is a documentation-only risk entry; no tests, release gates, trademark searches, registrations, public announcements, payments or canon changes are claimed. QA-002 remains in progress; REL-001/002/003 and GAME-006 remain planned.

## 3. Open questions by decision point

### Before extending the current starter contract

- Which additional schema or encoding features justify widening the current bounded ASCII JSON contract?
- How will future edit commands allocate lifecycle/order keys for new placements while preserving the explicit baseline stages and durable IDs?
- Which references need durable placement identity versus a reusable definition ID?
- Which further save/content compatibility fixtures are needed before supporting new region identities or placement types?

### Before the first editor release

- What is the minimal GUI packaging that preserves a clean headless dependency boundary?
- Which preview backend can be reproduced locally while sharing presentation semantics?
- What lock/recheck and replace guarantees are supported on each target filesystem?
- What exact fields are included in content hashes, manifests and validation provenance?
- Accepted-edit recovery is now defined in [the recovery guide](../04-studio/EDITOR_RECOVERY.md). What broader policy is needed for invalid unfinished drafts and recovery groups whose source paths move?

### Before starter balance signoff

- What is the genuine new-player starting state?
- What does runtime reproduction show for GAME-008, and which correction preserves useful shop/crafting roles?
- Does the proposed region require more resource copies, or would shorter routes/respawn pacing solve the observed issue?
- Which NPC/objective name is canonical for the elite quest?
- Does first-upgrade pacing feel good when travel, inventory pressure, mistakes and recovery are included?

### Before expansion

- Does a particular gameplay objective justify elevation or can flat geography deliver it?
- Which second region proves useful transitions and references with the smallest implementation?
- Which command paths still mutate locally and need an authority boundary before networking?
- Who owns release recovery, asset rights and ongoing maintenance as external contributors arrive?

## 4. How to close an item

Attach implementation or decision evidence, verification outcome and any residual limitation. “Documented” closes a documentation task; it does not close an unresolved runtime risk. If a risk is accepted, record the scope and reason. If deferred, identify the milestone it blocks. Keep closed items with their resolution rather than deleting the history.
