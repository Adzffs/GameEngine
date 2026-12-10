# What would count as a better build?

[Research index](README.md) · [Current status](../../01-current-state/CURRENT_STATUS.md) · [Testing strategy](../TESTING.md) · [Release gates](../../02-roadmap/RELEASE_GATES.md)

## V1. What was verified

**Review baseline.** The character branch at [e468b28](https://github.com/Adzffs/GameEngine/commit/e468b288e95141caab94473de2c78086591af01b) and the [character package record](../CHARACTER_APPEARANCE_2026-12-10.md) identify the Windows build. Its archive was `Embervale-Character-Update-Windows.zip`, 4,519,028 bytes, SHA-256 `ed34d1e53df476da8c93be18e2e5c82c92604c6d8cea53ce8999bf36ea2f8433`. No binary was replaced for this research.

| Evidence | Result | Boundary |
|---|---|---|
| Windows Release review | 128 of 128 CTest checks passed. | Existing tests did not cover both save failures or the misleading inventory message. |
| Separate Python checks | 81 run, 79 passed, two skipped because symbolic links were unavailable. | Repeat skipped checks on a capable host. |
| Package | 97 archive entries passed integrity checking. The executable matched the Release build. | Does not verify every install location, driver or device. |
| Character verification | 33 fitted PNGs and 75 poses checked. | A file or geometry check cannot provide visual acceptance. |
| Windows client probes | Software SDL rendering, disposable profiles and linked test drivers. Bank click, interrupted F4 edit, separate launch paths and two save failures reproduced. | The supplied screenshots are software captures. Physical GPU behaviour remains open. |
| Command replays | Short and prepared routes, tool sales and recovery, three bag capacities, 600 timed fights plus six separate longer journey checks. | Controlled commands exclude real navigation, reading, reaction and learning time. |

The passing test counts are the evidence from the reviewed build. The isolated balance variants ran the targeted probes. The full suite was not run against each experimental variant. The [published CSV](mossling-runs.csv) records each timed fight. The [recalculation](combat.md#recalculate-the-main-table) checks the sample and reproduces the summary.

### Regression sequence for the next candidate

1. **Protect progress.** Run the [session and recovery cases](saves-and-launch.md) on copies. Save the original and resulting file hashes. Simulate stale writers, bad files, interrupted renames, retries, changed appearances, world incompatibility and a second restart. Fail the build if the only valid character disappears or an idle session wins.
2. **Exercise beginner choices.** Run the [one-log and prepared routes](starter-journey.md), omitted acceptance, both lost tools, unavailable side reward, capacity 0/1/2, interrupted crafting, withdrawal, death, pile recovery and a real post-combat deposit. Verify objective, inventory, money, quest journal and reload state after each step.
3. **Recheck the introduction.** Repeat the six-case comparison where relevant, keep a control, then use additional seeds. Check XP per session, payouts, deaths, food relevance, repeated kills and return to Mara. Fail on an impossible instruction even when the scripted route can finish.
4. **Run client and package checks.** Rebuild from a clean checkout, repeat headless and SDL tests, extract to an empty folder and compare packaged assets. Check both launch modes and the appearance editor. Retain the [Studio recovery](../EDITOR_RECOVERY_2026-11-20.md), [world publication](../WORLD_PUBLICATION_2026-11-20.md) and [asset validation](../ASSET_RESOURCE_VALIDATION_2026-11-20.md) checks.

## V2. Watch a new player finish a real visit

Use an isolated profile after the save checks pass. Keep the equipment test for art review. Do not substitute its starting gear for a fresh character. For a formative first round, recruit several people unfamiliar with this build, including someone unfamiliar with this kind of RPG. Keep repeat testers separate from first-time players.

**Opening prompt** — “Start a new character in River Crossing. Get something useful for your character, explore beyond the village and return to tell the warden how it went.”

Give no route, hotkey, resource count or expected time. Observe before intervening, following [Games User Research’s usability playtest guidance](https://gamesuserresearch.com/find-usability-issues-in-games-with-playtests/). If someone asks for help, record the obstacle and their expectation before offering the smallest hint needed. Record assisted completion separately. Use fresh players to compare alternative prompts so knowledge of the first version does not decide the second.

| Checkpoint | Record | Follow-up after the task |
|---|---|---|
| Start and meet Mara | Launcher chosen, time to control, time to first conversation, tasks accepted or skipped | Which character will load next time? |
| First log and first upgrade | Objective shown, choice to continue or leave, time to first useful equipped item, unnecessary trips | What counts towards Mara’s task? |
| Workshop and crossings | Wrong turns, repeated map opens, confusion between furnace and table, blocked clicks | Which landmark helped you return? |
| First fight | Click time, first attack, first damage, longest quiet stretch, attempts to use food, kill and actual reward | What happened when an attack dealt zero? Where did your loot go? |
| Bank and return | Deposit result, lost items, quest reward paid, return to live dialogue, time to finish and hints used | What would you do next? |
| Save and reopen | Chosen launcher, appearance, location, quest credit, equipment and money after reopening | Did anything seem missing or unexpected? |

Use anonymous session labels. Keep a row per incident with build, mode, display size, elapsed time, expected result, actual result, assistance, reproduction steps and a retest outcome. Mark a route as independently completed only when the player reaches the relevant goal without coaching. Investigate every lost save, lost reward and forced restart individually, even in a small sample.

**Timing interpretation.** The [design target](../../05-game/GAME_DESIGN.md) of 10–15 minutes to a first deliberate upgrade remains a hypothesis. In simulation the short-route sword is equipped at tick 229 (137.4 seconds). The prepared shield arrives at tick 245 (147 seconds) and sword at tick 376 (225.6 seconds). Player elapsed time includes reading, orientation and decisions. Do not slow resource gathering solely to stretch a scripted route.

### Tests that need hardware or independent judgement

- Run the [layout, appearance and direction checks](interface-and-world.md) on the native GPU. Compare the approved [eight-way walk](../CHARACTER_EIGHT_WAY_WALK_2026-11-26.md) with the action poses on both trouser lengths. Inspect at actual scale, during turns and after a reload. The walk approval does not extend to every hairstyle or new action.
- Listen to all 15 effects on speakers and headphones. Use repeated gathering, multiple simultaneous effects, a fatal event, catch-up ticks, mute and volume changes. Check left and right output, fatigue and whether cues remain clear over one another. Keep [committed-result routing](../../../../src/Audio/AudioFeedbackState.cpp) and the [existing audio verification](../ACTION_AUDIO_2026-11-20.md). Provide a visual equivalent for important outcomes, following [XAG 103](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103). Verify the journey with sound off.
- Run **Tracks in the Ash**, **Shield or Shelter**, **Fangs at the Gate** and **Heart of the Ash** as a separate story pass. Check prerequisites, early crafting, choice of turn-in, full reward bags, reload and repeated completion. The tool recovery experiment verifies one use of the first quest. It does not establish the entire chain.

## V3. Keep the next change reviewable

At this snapshot the [machine-readable backlog](../../02-roadmap/BACKLOG.json) lists **102 tasks**. Of those, **41** are in progress, **19** complete and **42** planned. These are recorded statuses. They are neither a percentage of the game finished nor evidence of 41 people working.

The [Kanban Guide](https://kanbanguides.org/the-kanban-guide/2025.5/pdf/kanban-guide.v2025.5.en.pdf) describes controlling work in progress. For this project, prioritise one safe-save change and one end-to-end starter journey. Resolve dependencies in that order. Keep observations attached to the relevant [roadmap](../../02-roadmap/MASTER_ROADMAP.md) tasks. This report changes no task status.

| Work to review | Existing task context | Evidence required to close the new finding |
|---|---|---|
| S1–S3 · slot safety and launch | QA-002, REL-002, GAME-011. Preserve ENG-003 and GAME-010. | Two-process and interrupted-file tests, first creation, safe recovery and a clean relaunch. Existing completed work addressed failed-primary protection and autosave cadence. |
| J1–J3 and C1 · beginner route | GAME-004, GAME-005, GAME-007 | Both routes, an existing stranded character, truthful capacity outcomes and human timing with economy checks. |
| U1–U4 · UI and appearance | ART-003, ENG-007, GAME-011, GAME-012, QA-003, QA-005 | Input tests, readable rendered frames, no lost draft on interruption and live versus preview comparisons. |
| W1–W2 and audio | ART-002, ART-004, ART-006, ART-007. Keep ART-005 deferred. | Walkable landmarks, recognised silhouettes, fitted poses and an audible review. |
| Local code separation | ENG-006 | Existing command and presentation tests still pass as individual responsibilities move. |

[Graphics.cpp](../../../../src/Graphics/Graphics.cpp) has 7,030 lines and [World.cpp](../../../../src/World/World.cpp) has 5,796 at this revision. Size alone does not justify a rewrite. Extract the shared layout calculation while addressing the bank click. Extend the existing tutorial module to derive advice from committed state as the guide changes. Keep authoritative mutations, payment and random draws in the simulation. Avoid bundling world expansion or a renderer replacement with save fixes.

**Decision for a wider playtest.** Require repeatable evidence of safe progress and truthful rewards, followed by an observed fresh visit and reload. Treat remaining hardware, accessibility, story and art work as explicit open checks. Record the tested build, failures and remaining limitations in the next dated report.

[Back to the findings](README.md)
