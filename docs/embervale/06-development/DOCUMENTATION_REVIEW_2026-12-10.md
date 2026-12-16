# Embervale documentation audit

**10 December 2026** · [Handbook](../README.md) · [Current status](../01-current-state/CURRENT_STATUS.md) · [Report index](REPORTS.md) · [Maintenance procedure](DOCUMENTATION_MAINTENANCE.md)

**Main finding.** The project had enough material to explain the current build. The problem was choosing which instructions to trust. Old test counts appeared beside current results, the map generator and playable world shared a name, and different pages recommended different next tasks. The most important corrections concern the map, player saves and release status.

## Review boundary

The review started from [8cae72d on the character branch](https://github.com/Adzffs/GameEngine/commit/8cae72d38ad367ea88ae27d985b9cc79bd4b8859). [Master at 756d207](https://github.com/Adzffs/GameEngine/commit/756d207d2715360289841c0b59c1b92e35f62670) was 11 commits behind, with no additional commits on its side. That makes the character branch the more complete set of tracked documents for this review. Counts describe these snapshots. No release or merge into master is implied.

The inventory covered **152 original Markdown files** across the repository. Each went through structural and navigation checks. The content review concentrated on current claims, contradictions, evidence dates, setup commands, outstanding risks and the distinction between historical results and operating instructions. It also covered the backlog records, 43 JSON files under `docs`, the research CSV, review pages and linked artwork. Test fixtures and editable artwork remain with their owning systems.

| Area at the start | Markdown files | Disposition |
|---|---:|---|
| Repository root and GitHub templates | 7 | Simplify the front page, refresh handoff and change history, ask for launcher and save mode in bug reports. |
| Handbook, guides, decisions and three specialist documents | 60 | Keep one guide per subject. Correct claims and link to current evidence. |
| Dated reports and playtest research | 64 | Preserve the 58 dated records and six research pages. Group them by subject in [Reports](REPORTS.md). |
| Asset documentation | 19 | Retain original sources, production notes, briefs, correction history and export receipts. Include their links in the checker. |
| Authored world and publication guides | 2 | Separate the original generator from the playable world. Keep published versions separate from player saves. |

Two documents were added, this review and the report index. **No existing Markdown file was deleted or renamed.** The revision leaves game code, the character package, world data, art masters and the 102 tasks recorded at that date unchanged. The supporting documentation checker was updated.

## What needed correction

| Finding | Change made | How to use it |
|---|---|---|
| The README mixed ordinary play with developer setup and older build totals. | Shortened the front page and labelled the branch. Consolidated platform results in [current status](../01-current-state/CURRENT_STATUS.md) and the [evidence ledger](../01-current-state/EVIDENCE_LEDGER.md). | Start with the status page for a current result. Compare historical claims only at the same revision and configuration. |
| Six dated records had no incoming Markdown link. The changelog, project notes, contribution entry and three GitHub templates were also outside the path from the root README. | Linked all twelve. The recovered reports cover local River Crossing launch, move preview, terminal session, terrain painting, executable bridge and Windows Studio integration. | Use [the report index](REPORTS.md) to find evidence. GitHub’s own template UI can also surface issue and PR templates. |
| The project overview still scheduled integration and a first sound pass. Some references treated the F4 editor as future work. | Updated the overview, changelog, roadmap, handoff, [character decision](../07-decisions/ADR_021_MODULAR_CHARACTER_APPEARANCE.md) and design references. | Keep actual hardware listening, appearance acceptance and further fit families open. The approved walk has a narrower scope. |
| The readable backlog hid status. The roadmap treated all of R6 as future work. | Displayed existing status beside all 102 tasks. QA-001 and QA-002 already have work in progress. One [work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) now links the priorities to evidence. | The recorded split is 19 complete, 41 in progress and 42 planned. Neither the priority order nor this audit changes individual statuses. |
| Default executable, normal launcher, temporary test and saved launcher could be confused. | Added a [player guide](../05-game/CONTROLS_AND_RECOVERY.md) and a [source launch matrix](GETTING_STARTED.md#5-understand-saves-and-development-boosts). | For the saved Windows package use `Play Embervale.cmd`. A direct executable launch opens development progress. |
| Old descriptions omitted periodic saves or implied universal recovery. | Documented the 60-second checkpoint interval, retry behaviour, separate appearance profile and [two remaining failure paths](playtest-research-2026-12-10/saves-and-launch.md). | An invalid existing primary and a missing primary with damaged recovery data need different tests. Keep a single saved window and back up the closed folder. |
| Instructions called both River Crossing layouts the current map. The import header stopped at schema 3. | Reconciled [world files](../../../content/worlds/README.md), [export](../04-studio/STARTER_WORLD_EXPORT.md), [import](../04-studio/STARTER_WORLD_IMPORT.md), [Studio](../04-studio/VISUAL_WORLD_EDITOR.md) and [regional design](../05-game/RIVER_CROSSING.md). | To preserve the workshop, edit the checked-in schema-4 JSON. Keep generator output in a separate file. |
| Historical timing and economic risks were presented as current on some pages. | Updated the [ledger](../../EconomyLedger.md). The original 451-tick result remains dated. The terminal preparation event now occurs at 454. | Use tick 741 for the scripted tutorial return. Use an observed player visit for human pacing. |
| The documentation check omitted 21 files and never compared task status. | Extended [the checker](../../../tools/check_documentation.py) to cover asset and content guides, Markdown reachability and status parity. | Run from a full checkout after changes. Partial staging overlays cannot prove navigation through missing pages. |

## What to remove, keep or improve

**Removed from active guidance.** Repeated build command blocks, conflicting priority lists, stale test totals presented as current, the resolved integration as an action item, and advice to reproduce the already corrected timber issue from scratch. Earlier test results remain accessible in dated records and the evidence ledger.

**Keep.** No pair of original Markdown files had identical bytes. More importantly, the similar documents serve different uses. Short GitHub issue forms collect first reports. The full [templates](../08-templates/BUG_REPORT.md) support investigation. The [specialist ledger](../../EconomyLedger.md), [character writing](../../StarterCharacters.md) and [persistence guide](../../DevelopmentPlayerPersistence.md) preserve details outside the overview. Earlier garment versions record why a plausible correction failed. Keep original screenshots, negative results and proposal diagrams labelled by purpose.

**Improve when evidence exists.** Use the following gaps to decide what belongs in future updates. The [backlog](../02-roadmap/BACKLOG.md) remains the task inventory.

| Missing evidence or decision | Add it to | What qualifies |
|---|---|---|
| Proof that both player-save failures are resolved | [Save compatibility](../03-engine/SAVE_COMPATIBILITY.md) and a dated regression record | Two independent processes, corrupt and interrupted saves, original file hashes, restart and recovery result. Studio draft recovery is a separate system. |
| A first-time player completing the whole journey and later story | [Playtest report](../08-templates/PLAYTEST_REPORT.md) | Record actual elapsed time, route, assistance, quest acceptance, missing tools, inventory space, reward received and return after reopening. |
| A decision about the introductory fight | [Game design](../05-game/GAME_DESIGN.md) and [economy ledger](../../EconomyLedger.md) | Compare a control with the candidate using player observations, XP, food and repeat rewards. The [600 simulations](playtest-research-2026-12-10/combat.md) alone cannot establish preference. |
| Native display, accessible controls and audio acceptance | [Testing](TESTING.md) and [art and audio](../05-game/ART_AND_AUDIO.md) | Device and scale, route, input method, comparison frames, audible feedback and named unresolved problems. |
| Wider release and upgrade instructions | [Release process](RELEASE_PROCESS.md) | An actual approved release, clean install, upgrade and rollback demonstration including both save files. Keep playtest packages distinct from a public release. |
| Sustainable freshness checks | [Documentation maintenance](DOCUMENTATION_MAINTENANCE.md) | On future branch changes recheck launch options, regenerate the map preview to a separate location, compare version fields and review dated evidence. External link health and factual drift still require independent review. |

## Verification record

- The [documentation checker](../../../tools/check_documentation.py) now scans **154 Markdown files**. All are reachable within three Markdown links from the repository README. The full check covers local targets, supported anchors, fences, JSON examples, status and dependency agreement and the 45 legacy Studio IDs. Every original task record was also compared with the pre-review JSON.
- In disposable copies, the checker rejected a false task status, an unknown status, a missing asset link, a broken heading reference, an isolated page and two isolated pages linking to each other. Corrected copies passed. Partial staging mode skipped navigation as documented.
- All 43 JSON files under `docs` parsed. The combat CSV still contains 600 rows. The seven archived HTML review pages and templates were inspected for static file references. This does not test their interactive behaviour.

- Existing Windows Release client with dummy video and audio passed **128/128** CTest checks. The independent SDL-free configuration passed **100/100**. The 100 headless tests overlap the first set.
- Separate Python discovery ran **81** tests. **79 passed and two skipped** because symbolic links were unavailable. These are separate from the CTest totals.
- The actual world validator accepted the checked-in 100 × 100 map with 31 placements and spawn (5, 28). Rebuilding its SVG to a separate location matched the original bytes. Default export yielded schema 1. The named generator yielded schema 2. The checked-in map is schema 4 and differs in terrain, actor fields and building metadata.
- The character validator checked 33 PNGs across 75 poses. The world-art check covered 3,063 frames in 32 textures. These checks address distinct sets of assets.
- The upgrade replay equipped the shield at tick 245 and sword at 376. It bought food at 454. The extended journey recorded first kill at 677, return at 741 and completion of the separate recovery exercise at 2,370 with one recovery. Three timber cycles changed 100 coins to 94, 88 and 82.
- [Reproduction commands](TESTING.md#3-commands-for-the-current-build) and the [package record](CHARACTER_APPEARANCE_2026-12-10.md) describe the configurations. These reruns used existing builds. No new public package was made.

The review covered repository files on the named branch and its default-branch comparison. It did not re-run every historical build, authenticate every external reference, verify every old screenshot against its original hardware or inspect private third-party material. Native graphics, physical audio, uncoached play and the outstanding gameplay fixes remain separate work.

[Return to the handbook](../README.md)
