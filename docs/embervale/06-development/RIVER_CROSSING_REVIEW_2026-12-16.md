# Embervale | River Crossing review and game plan

## Phase 1 follow-up · 16 December

Windows Debug verification passed 139/139 client checks and 109/109 standalone headless checks. The extracted game executable matched the build. Default, recovery and temporary startup probes passed with simulated video and audio.

The practice guidance ticket below is implemented. The guide checks the live owner and target binding before recommending the Practice Mossling. A V above the creature distinguishes it from a selected ordinary monster. With four blocked neighbours the guide suggests a passive Mossling. Opening a tile restores the practice cue. A capacity warning takes priority.

The lesson regression covers a blocked clearing, one reopened tile, a rejected one-free-slot attack, partial damage, player death and respawn with the remaining budget. The journey replay covers partial reload and skip. The launcher test writes three distinct outfits and coin stacks before reopening any, rejects a competing writer for each and exercises damaged-save recovery in a disposable folder. Hardware display, audio and a manual three-slot playthrough remain open.

### First-fight results

[All 600 outcomes](playtest-research-2026-12-10/first-fights-integrated.csv) · [Replay tool](../../../src/Tools/EconomyReportMain.cpp)

Each pair uses the same combat seed, route and style with a freshly prepared character. Each row below contains 50 fights per target. Seconds span the first resolved player attack through defeat at 0.6 seconds per tick. P90 uses nearest rank.

| Route | Style | Practice median / P90 | Ordinary median / P90 | Practice within 20–40 s |
|---|---|---:|---:|---:|
| Sword | Accurate | 28.8 / 40.8 | 127.2 / 151.2 | 43/50 |
| Sword | Aggressive | 27.6 / 36.0 | 80.4 / 105.6 | 39/50 |
| Sword | Defensive | 36.0 / 48.0 | 156.0 / 206.4 | 31/50 |
| Prepared | Accurate | 28.8 / 36.0 | 128.4 / 168.0 | 48/50 |
| Prepared | Aggressive | 30.0 / 38.4 | 81.6 / 103.2 | 40/50 |
| Prepared | Defensive | 38.4 / 48.0 | 154.8 / 204.0 | 29/50 |

Practice median was 31.2 seconds (P90 43.2), versus 120.0 (P90 177.6) for ordinary enemies. Longest consecutive zero-damage streaks were 7 and 23. Median damage received was 1 and 5 respectively. Of the practice fights, 63 left the player unhurt. Keep healing optional. Both groups delivered loot and advanced to banking with no remaining practice target. The ordinary control was a first kill of the shared creature, not a repeat-drop test.

Aggregate Attack plus Defence XP per minute of measured fighting was 80.6 for practice and 42.6 for ordinary. The lesson awards fewer total XP per fight but pays faster, which makes single-use enforcement important. Keep the current balance for the next observed playtest. Check defensive pacing and repeated ordinary kills after banking before adjusting global enemy stats.

Reproduce in a Release build with content tools enabled. The original six-row comparison remains available.

```powershell
./build-release/EmbervaleEconomyReport.exe --sample-first-fights 1337 50 --world content/worlds/river-crossing.blockout.json
```

The Phase 1 ZIP has SHA-256 `860671c82aa8c9212013080857707706c61aee30b82c14d1e7b76560b8c93080`. The previous hashes, open ticket and proposed sampling work below describe the baseline before this update.

## Original integration review

16 December 2026 · Windows playtest candidate · [Primary milestone #52](https://github.com/Adzffs/GameEngine/issues/52) · [First fight #53](https://github.com/Adzffs/GameEngine/issues/53)

**Recommendation: keep this build available for private testing. Make the next milestone a complete trip from a fresh character to the Cinder Warden and back to town.** The automated journey currently proves the starter loop through banking, Mara, deliberate death and recovery. It does not demonstrate that an unaided player can find, finish and enjoy the story. Treat the 30–60 minute target as a question to measure.

## Which version to use

| Revision | Meaning |
|---|---|
| `756d207` | GitHub master at review time. Save version 13. Older project description and character pilot. |
| `2721ae2` and `c359c9b` | Native integration and regression tests for the launcher, saves, guidance, recovery, presentation and engine fixes. |
| `f7b1599` | Playable Practice Mossling, encounter replays and six route/style comparisons. |
| `8cfabb9` | Runtime reviewed here. Adds the original local commits `d4b54f7` and `e246c5c` with conflicts resolved. Save version 14. |

This runtime is 110 commits ahead of the reviewed master, with 293 changed paths. It contains the reviewed heads of #50, #54–60 and #62–64. The lore proposal #51 and review tool #61 remain independent. Do not merge the synthetic December 15 snapshot or apply the eleven component changes a second time. Review master against this branch, including merge resolutions, before choosing a release commit. Check current heads again before closing any PR.

**Keep an untouched copy of each previous saves folder.** Version 14 adds remaining tutorial encounter health. The decoder accepts versions 1–14. This does not guarantee that old builds understand new saves. Close both games, back up the whole folder, then copy it into an empty candidate folder only if you want to try migration. Keep .save, .look, temporary files, backups and recovery copies together. Roll back by reopening the original build with its original untouched folder. Do not share one writable save folder between versions.

## Findings in priority order

### 1. Protect characters before wider distribution

**Release gate.** The launcher, exclusive ownership, recovery, autosave and appearance paths have automated coverage. They still need a single end-to-end packaged Windows session. A startup check only proves the process reached startup. For each of three disposable slots, set a visibly different look, move, bank an item, exit, relaunch and confirm the same world, location, quantities, quest step and appearance. While slot one is busy, attempt to open it in another window. Verify that temporary play cannot change the original. Interrupt a disposable write, recover to a separate copy and compare both inventories. Repeat using a copy of an old profile. Do not test interruptions on real progress.

**Resolved in the integration.** Inventory already checked capacity upstream. The original local slot primitive could still overflow when used directly. The merge now checks at the slot and propagates failure. Preserve exact-limit and rejected-bank-withdrawal assertions, including unchanged revision. The migration merge keeps both the older versions 4–12 preservation checks and newer earned quest unlock checks.

Sources: [codec](../../../src/Persistence/PlayerSaveTextCodec.cpp), [slot arithmetic](../../../src/Inventory/InventorySlot.cpp), [migration cases](../../../tests/PlayerSaveTextCodecTests.cpp), [bank transactions](../../../tests/InventoryTransactionTests.cpp).

### 2. Make the first fight reliable and legible

**Confirmed guidance mismatch in a fallback case.** World attempts four neighbouring tiles around the passive spawn. If they are occupied, blocked or unreachable, the regular enemy remains valid. The tutorial still recommends a gold-ringed Practice Mossling. The regular selected enemy also gets a gold ring. Show the practice instruction only when a bound target exists. Give the practice target a distinct cue that does not rely on colour alone. Test a blocked clearing, selecting an ordinary enemy and a partially completed reload. Avoid repeating expensive reachability scans on every tick when an edited map has no usable neighbour.

**Reward edge case.** The voluntary attack check reserves no inventory space. The death reward code checks capacity again and can record NO_SPACE. The checkpoint advances on a kill even if delivery failed. Current guidance correctly says to bank another item. Decide whether a guaranteed first reward should instead be claimable once at the bank. Before changing the rule, reproduce a bag filling between admission and defeat, then check reload and repeated claims. Do not grant a second reward on retry.

Sources: [world tick, tutorial and rewards](../../../src/World/World.cpp), [guide](../../../src/Tutorial/StarterJourney.cpp), [renderer](../../../src/Graphics/Graphics.cpp), [combat evidence](playtest-research-2026-12-10/combat.md).

### 3. Give the player a reason to cross the river again

The 100 × 100 map has a clear economic structure. From spawn (5,28), Mara (14,25) and the bank (33,27) are west of the river. Normal trees include (8,55) and the passive clearing is at (27,68). The table (73,50), furnace (68,50) and ore around (84–95,58–69) pull players east. The first wood-to-table trip from (8,55) already spans 65 horizontal tiles before detours. A new player can spend more time finding the next station than using it.

Keep the services spread out. Make the west approach readable from Mara with a recognisable bank sign, timber path and view toward the crossing. Use a different surface, ore carts and furnace smoke to signal the eastern workshop. Keep an uninterrupted return path from the clearing to the bank. Show a warning and a safe turn-back point before the southeast threats at (84,82), (91,80) and (93,92). Prototype on a separate map revision. Compare walking ticks, wrong turns, repeated crossings and requests for help against the existing map before replacing any placement.

**The second shield is intentional in the current code.** The prepared player crafts before the story quest. Shield or Shelter requires a new craft after acceptance, and the guide already explains this. Test whether players see that message before spending timber. Make the purpose of the extra shield clear in Torren’s dialogue and preview both turn-in choices. Keep the original equipped shield safe. Do not retroactively award quest progress without a design decision.

| Story step | What to prove with a fresh character |
|---|---|
| Gathering Basics and Mining Basics | Accept before gathering. Distinguish one log for equipment from ten credited logs. Show missing tools and prevent a stranded character. |
| Tracks in the Ash | Find Sera at (80,24) from Mara, return and see the next quest unlock after reload. |
| Shield or Shelter | Accept at Torren, craft once, then test Torren and Nessa in independent runs. Check the reward, inventory and next unlock. |
| Fangs at the Gate | Verify the three qualifying kills, return to Sera and test a full bag before collecting food. |
| Heart of the Ash | Reach and defeat the Cinder Warden, choose Mara or Brann, receive the selected reward once and reload with the conclusion intact. |

The existing replay returns to Mara and exercises death recovery. Extend it through the four story steps. Two shield turn-ins × two final turn-ins give four useful end-to-end cases. Add a fifth run that dies on the way, recovers and resumes. The four story quests already exist. The next work is connecting and validating them.

Sources: [authored map](../../../content/worlds/river-crossing.blockout.json), [quest definitions](../../../src/Quest/QuestDefinitionDatabase.cpp), [credit rules](../../../src/Quest/QuestSystem.cpp), [replay](../../../src/Tools/StarterJourneyReplay.cpp).

### 4. Separate combat pacing from travel and learning

The 16 December prepared replay reached food purchase at tick 454, first victory at 540, the bank at 585 and Mara at 604. At 600 ms per tick, that is 6 minutes 2.4 seconds to Mara. The later deliberate death exercise ends at 2,065 ticks. Do not count the deliberately idle death sequence as normal playtime. The earlier tick 741 is historical. These numbers exclude human reading, exploration and mistakes.

| Loadout | Accurate | Aggressive | Defensive |
|---|---:|---:|---:|
| Sword only | 26.4 s | 21.6 s | 26.4 s |
| Prepared | 24.0 s | 21.6 s | 40.8 s |

These are six individual outcomes using combat seed 1337, measured from first resolved player attack through defeat. Each delivered loot and dealt 10 damage. Attack/Defence XP was 40/0, 50/0 and 20/20 respectively. This is insufficient evidence to change global stats. Run seeds 1337–1386 for each route/style combination and a matched ordinary-enemy control. Report median, 90th percentile, longest zero-damage streak, damage received, XP per minute and repeat drops. Test death during the lesson and an ordinary kill while practice is active. Require one checkpoint, no refill and no duplicate delivery. A healthy player should never have to eat to progress.

### 5. Engine, editor and release readiness

| Area | Keep | Next decision and evidence |
|---|---|---|
| Simulation | Separate commands, tick processing and rendering. | Extract practice lifecycle from World after tests record event order. Keep reward resolution before target removal and checkpoint advancement before save. |
| Rendering and controls | Shared sprite cache and tab geometry. | Check actual text, mouse targeting, bank access and F4 interruption at 100%, 125% and 150% display scaling. Capture a busy scene during melee and a narrow dialogue. |
| Audio | Effects tied to committed events. | Listen on hardware for rapid gathering, repeated impacts, mute/unmute and overlap. A dummy driver does not validate audio quality. |
| Progression | Integer bounds and atomic inventory operations. | Compare time to first food, starter equipment and first meaningful purchase. Check selling, death and bank recovery with one tool, no coins and a full bag. |
| World authoring | Draft recovery, validation and fixed publication. | Edit a disposable copy, interrupt and restore it, publish a second version, reopen the first and verify existing character positions. Keep the shipped map until the comparison passes. |
| Distribution | Dedicated packaging and asset validation. | Verify on a second Windows machine without developer tools. Record build type, source SHA, ZIP hash, launch and rollback results. The current Debug package is for playtesting. |
| Long-term scope | Local RPG simulation and map tooling. | Defer multiple regions, elevation, networking and broad asset expansion until the starter loop is repeatable. A local command queue alone provides no multiplayer readiness evidence. |

## Delivery plan

Work in this order. A checkpoint is complete when the evidence exists. The ordering is a proposal, not a calendar commitment.

| Checkpoint | Deliverable | Acceptance decision |
|---|---|---|
| A · Safe Windows candidate | A reproducible build with a rollback copy and a three-slot manual checklist. | Pass the save, relaunch, second-window, recovery and old-profile scenarios above. Stop distribution for any lost item, overwritten profile or duplicated reward. |
| B · First ten minutes | Clear first objective, equipment versus quest counts, a reliable practice cue and recovery instructions. | Run both loadouts with full, one-free and two-free inventory cases. Verify skip, death, ordinary kill and reload. Compare the 300 seeded practice runs with controls before tuning. |
| C · Story completion | An automated replay through the Warden using real commands, plus a post-quest reason to revisit town. | All four choice paths, the interrupted run and repeated turn-in attempts preserve exactly one reward and correct unlocks. No development equipment or injected XP. |
| D · Village and journeys | A second playable map draft with visual landmarks and distinct safe and dangerous routes. | Observe at least three fresh players without coaching. Record time to Mara, first upgrade, first victory, bank and final return. Note every wrong turn, unreadable label, stuck state and manual hint. Keep only changes that improve navigation without breaking existing saves. |
| E · Playtest release | A clean Windows package, known limitations, source pin, test log and a previous-version fallback. | Complete the story and relaunch on a second machine. Record actual play duration, GPU rendering and audio. Decide whether the 30–60 minute goal holds before adding content. |

**First implementation ticket:** make practice guidance reflect actual target availability. Reproduce with all four neighbour tiles blocked, then unblock one. Verify the guide points to a normal enemy when blocked, switches to exactly one practice target when possible and never offers another practice reward after banking. This is small enough to review separately from map redesign.

## Verification record

Windows x64 Debug, C++20, MSYS2 UCRT64, CMake/Ninja, SDL3 and Python 3.14. Tests used disposable data. The headless build disables both the client and graphics tests. Do not add the two CTest totals together because many cases overlap.

- Windows client suite passed 139/139 using dummy video/audio and software rendering. Standalone headless suite passed 109/109. Inventory transactions and save codec also passed separately after the merge.
- The documentation checker passed 160 Markdown files and 2,327 links, with 102 matching backlog tasks and no dependency cycle. External link destinations were not tested.
- Python discovery ran 92 cases with 86 passing and six skipped. Skipped coverage is not a pass.
- The ZIP integrity check and three isolated startup probes passed. Normal launch, recovery and temporary play each survived six seconds with simulated video and audio and the development toolchain removed from PATH. Each cached 32 textures. Temporary play reached a fresh player and server startup. No save was created. These probes cannot establish visible UI usability or clean interactive shutdown.
- Windows ZIP SHA-256 `b9e7171d2f0203b5a35fbc3053190cf7484b8689b9076282a3b0cc34f78a2f0a`.
- Extracted GameEngine.exe SHA-256 `0c2e99f1dbe86512e54f145b67e660a29ac507a5bbf118654d57f08b65545b3f`, identical to the build executable.

Reproduce after [configuring both builds](GETTING_STARTED.md) with testing, the content tools and Python enabled. Use your actual build directory names.

```powershell
ctest --test-dir build-headless -j 3 --output-on-failure
cmake -E env SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy ctest --test-dir build-client -j 3 --output-on-failure
python -m unittest discover -s tests -p "test_*.py"
python tools/check_documentation.py
./build-headless/EmbervaleEconomyReport.exe --compare-first-fights --world content/worlds/river-crossing.blockout.json
./build-headless/EmbervaleEconomyReport.exe --replay-starter-journey --world content/worlds/river-crossing.blockout.json
python tools/package_character_playtest.py build-client Embervale-playtest.zip
```
