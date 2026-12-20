# Starter quest and dialogue continuity

**Date:** 19 November 2026\
**Base:** master `b355bc912be781673cea5ee8ab233750497001ab` (PR #31).\
**Work packages:** GAME-007 and the narrative part of DOC-002.\
**Status:** Implemented; builds and content authoring validation passed. Visible interaction, regression suites and the full quest-chain playthrough remain deferred.

## Canonical names and actual quest rules

The elite encounter is **Cinder Warden**, matching the existing NPC definition
and Mara's stated concern. Heart of the Ash and Brann's dialogue now use that
name. The former alpha/trophy wording is retired from current gameplay copy.
No new monster or trophy item is introduced.

Quest completion rewards recorded progress. Shield or Shelter does not take a
shield from inventory, and Heart of the Ash does not require an inventory trophy.
The updated conversations describe reporting work and choosing a reward contact.
Both contacts complete the same quest and unlock the same successor. The save
records completion, without a separate record of the chosen reward branch.

| Quest | Accept / claim | Objective after accepting | Prerequisite | Quest reward options |
|---|---|---|---|---|
| Gathering Basics | Mara Vale | Gather 10 normal Logs | None | 10 Coins |
| Mining Basics | Mara Vale | Gather 5 Copper ore | None | 10 Coins |
| Tracks in the Ash | Mara Vale | Speak to Sera Flint, then report to Mara | None | 15 Coins |
| Shield or Shelter | Accept with Torren Ash; claim with Torren or Nessa Thorne | Craft 1 Wooden shield | Tracks in the Ash | Torren: 25 Coins **or** Nessa: 3 Cooked meat |
| Fangs at the Gate | Sera Flint | Defeat 3 Ashfangs, then report to Sera | Shield or Shelter | 5 Cooked meat |
| Heart of the Ash | Accept with Mara; claim with Mara or Brann Deepwell | Defeat 1 Cinder Warden | Fangs at the Gate | Mara: 75 Coins **or** Brann: 2 Steel bars |

Gathering, crafting, conversation and kill progress are event based. Owning an
item or having completed an action before acceptance does not add quest progress.
Ashfang defeats across respawns can satisfy the count; the dialogue no longer
promises three simultaneously roaming enemies. Quest rewards are separate from
ordinary monster drops. The six quest IDs, quantities, prerequisites, rewards,
session validation and completion mechanics are retained.

## Conversations and directions

Mara explains preparation, acceptance timing and the route from Tracks in the
Ash to Torren and Sera. Torren and Nessa explain their reward alternatives while
making clear that the player keeps the crafted shield. Elia directs players to
the bank marker and explains withdrawal before crafting. Nessa distinguishes
normal Logs from later timber tiers. Brann names the Cinder Warden and his Steel
bar alternative; Sera explains the report and the three-kill task.

Directions use named people and services rather than fixed compass directions
for the old development layout. Live objective hints resolve the actual loaded
NPC/monster positions and show both contacts for a ready reward choice. An
available enemy takes precedence over a defeated one. A defeated target is
labelled as such, without promising that an edited map enables its respawn.
Coordinates and compass hints describe locations, not a computed route.

The six characters keep their existing roles and personal goals. Elia's missing
ledger remains future character intent; the current dialogue gives usable bank
instructions rather than offering an unimplemented investigation task.

## Quest guidance in the game

- After completing or skipping the tutorial, the next-step card becomes a
  **Next quest** card while eligible work remains.
- Ready rewards and accepted work take priority. Otherwise, an available story
  lead takes priority over optional unstarted basic tasks. Locked and completed
  quests are not offered again. The first unstarted story lead is Tracks in the
  Ash, accepted with Mara.
- **H** or a left-click on the card opens the current quest's objective, progress,
  contacts, reward alternatives and rules. The equipment guide also names the
  next suggested quest after the Bronze sword is equipped.
- Hover a row in the Quest tab to read its full details with wrapped text. This
  exposes information that the compact rows previously clipped.
- Accept buttons show available rewards. Complete buttons show the reward for
  the NPC currently being addressed, including alternate contacts.
- Choice quests use a neutral choice label in the compact journal. Completed
  details identify the quest as complete and show its possible rewards without
  asserting which branch the player previously chose.
- The Shield or Shelter hint prepares the full six-plank budget, counts carried
  and banked timber, and directs withdrawal or further gathering before travel
  to the table.

These hints are read-only recommendations. They do not accept quests, move the
player or choose a reward. Existing dialogue/shop/station/context-menu input
precedence is retained. Tutorial and player-save/world formats are unchanged.

## Evidence and reproduction

The no-argument economy report now validates the full compiled content catalogue
and includes all six quest guides generated by the same presentation model used
in the client. Invalid content, shop validation or cost convergence produces a
nonzero exit. Existing price, recipe and replay fields remain available.

```powershell
$env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
cmake --build build-client --target GameEngine EmbervaleEconomyReport EmbervaleWorldValidate --parallel 6
.\build-client\EmbervaleEconomyReport.exe
.\build-client\EmbervaleWorldValidate.exe content\worlds\river-crossing.blockout.json
.\Play-RiverCrossing.cmd --build-only
```

[Compiled quest guides and current catalogue](narrative/2026-11-19/quest-guides.json)
and [authoring review](narrative/2026-11-19/authoring-review.json) record zero
content-validation errors, six quests, and matching Sera Flint / Ashfang / Cinder
Warden objective names. The longest authored dialogue is **154 characters**,
within the existing 184-character two-line budget. The selected River Crossing
snapshot validates with 31 placements and spawn `(5,28)`.

Core, SDL game, report, world validator and dedicated launcher builds passed.
Existing dialogue/journal expectations are updated, and deferred regression
source covers reward-choice visibility and recommendation priority. Test suites
were not run at the owner's request. No new full quest-chain or visible UI
acceptance is claimed, and prior test totals are not attributed to this slice.

GAME-007 remains `in_progress` for full journey/visible acceptance. DOC-002 now
records the naming decision and reconciled current findings; the original
source-review pack and historical verification records remain separately dated.
The next implementation area is the small asset identity / sprite import / art
pilot, with broader release gates retained.

## 13 December follow-up — quest reward and progress boundaries

Part of [River Crossing milestone #52](https://github.com/Adzffs/GameEngine/issues/52), roadmap section 16 order 2. Source base: character workshop candidate `aad4cfaa9417199308292e3c44545c8e47769544`.

The crafting objective path added two signed ints before clamping, unlike the gathering and defeat paths which widen before addition. A positive batch of INT_MAX with progress 2 can overflow before the cap (even though the authored shield currently needs only one craft). A standalone C++20 arithmetic probe using the exact old and new expressions reproduced signed overflow under GCC UBSan (old exit 1); the widened expression passed quantities 1, 2, 5 and INT_MAX (exit 0). This is arithmetic evidence, not a native game test. Align crafting with the existing gathering/defeat policy without altering quest quantities, events or save format.

[QuestSystemTests](../../../tests/QuestSystemTests.cpp) now includes an oversized synthetic crafting batch and all four combinations of the authored shield/heart reward choices. The cases start with a fresh journal, check pre-acceptance credit and prerequisite locks, fail the shield reward with a full bag, restore the ready journal and retry, advance the correct enemy counts, and reject repeat rewards after restoring completed records. The alternate path invokes the existing test-only friend with the authored alternate definition; it does not simulate NPC dialogue authorization. Journal restoration is in-memory, not a disk crash test. Real combat, crafting, NPC interaction, save-file roundtrip and the uncoached route remain separate acceptance checks.

Run `ctest --test-dir build-core --output-on-failure -R '^QuestSystemTests$'` after rebuilding the pinned candidate. Full repository checkout was unavailable (GitHub DNS resolution); the added project tests were not compiled or executed in this session. No GAME-007, QA or release gate status has advanced. No rewards, prices, map, CI or compatibility policy changed. In particular, do not tighten historical quest restoration semantics in this patch: older records and fixtures can contain already-available story quests, and migration needs separate compatibility evidence.

## 13 December follow-up — earned quest unlocks on save migration

Roadmap order 1/2, QA-002 and GAME-007, part of #52. Source review of
`PlayerSaveTextCodec::Decode` found a legacy progression dead end: versions
10–12 overlay existing records on the current catalogue defaults. When the
last historical quest was already COMPLETED, its newly introduced successor
started UNAVAILABLE. The completion event cannot be replayed, so the player
cannot accept that successor. Version 13 may already contain the stale lock
after a previous migration.

After the existing semantic validation succeeds, restore only the earned
unlock (UNAVAILABLE with zero progress becomes AVAILABLE when the authored
prerequisite is COMPLETED). This uses the catalogue rather than a separate
list of story quest IDs. It does not infer objective progress, mark a quest
complete, grant items, repeat rewards, or alter the wire format. READY_TO_COMPLETE
does not qualify; malformed progress still fails existing validation.
Already unlocked records are preserved, including historical states; this
does not introduce a stricter prerequisite rejection policy or repair arbitrary
inconsistent journals. Decode is in-memory; the next normal save writes the
canonical unlocked state. No original file is rewritten by decode itself.

Added codec regressions for versions 10/11/12 with their last quest completed,
the three corresponding stale version-13 locks, an unclaimed prerequisite,
existing partial progress, and malformed locked progress. Positive cases compare
the entire encoded save with the expected canonical text and check idempotent
reload, including unchanged coins, equipment and other quest progress.

The exact unlock helper was compiled as a standalone C++20 probe with GCC,
-Wall -Wextra -Werror and UBSan, using stand-in record/definition types and the
current quest IDs and prerequisite chain. All 625 combinations of the four
story states passed the expected state transition, progress/identity preservation
and second-application idempotence checks. This includes synthetic state
combinations not accepted as normal gameplay; the probe does not exercise
the real parser, validator or filesystem. Direct GitHub checkout still failed
DNS; the new production codec tests remain uncompiled/unexecuted. Run
`ctest --test-dir build-core --output-on-failure -R '^(PlayerSaveTextCodecTests|PlayerSaveStateTests|QuestSystemTests|QuestPersistenceTests|PlayerSaveFileStoreTests)$'`
after rebuilding the integrated candidate. Verify a disposable historical
profile can accept the unlocked quest, save, reload and claim its reward once.
No roadmap gates closed, no CI changes.


## 18 December — authored-map opening story acceptance probe

Roadmap section 16 order 2 (GAME-007 / GAME-005, #52). The separate [clean Linux report](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7843975300) verifies the earlier combined candidate 22aafd3, including initial tutorial and recovery, not the full story chain. The newer combined head [d9f8f035](https://github.com/Adzffs/GameEngine/commit/d9f8f035abbfc7d86f23676461c7adb4965d597d) already incorporates the latest loaner expiry regression; do not duplicate that integration.

The new [opt-in StoryOpeningReplayProbe](https://github.com/Adzffs/GameEngine/blob/548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce/tests/StoryOpeningReplayProbe.cpp) is a bounded production-core acceptance candidate, not another synthetic QuestSystem friend test. It uses a fresh character on the explicitly selected River Crossing snapshot and the existing AuthoritativeReplay command/tick driver. It exercises Tracks in the Ash with a pre-acceptance Sera visit, acceptance at Mara, a second Sera visit, 15-coin reward and repeat-claim rejection. It checks that Nessa cannot accept Shield or Shelter, accepts with Torren, gathers normal logs and crafts a shield through the actual table and recipes. It saves a READY_TO_COMPLETE checkpoint, then opens independent Worlds from that same private save to claim either Torren's 25 Coins or Nessa's 3 Cooked meat. Both branches save and reload again, reject a duplicate reward at the other contact, keep the shield, and accept Fangs at the Gate with zero kill credit. No direct quest, item, XP or health mutation.

Expected branch outcomes (not observations): 40 coins / zero meat for Torren; 15 coins / three meat for Nessa; one shield retained; Shield or Shelter completed; Fangs accepted at zero. Every command must have a result and the shared driver bounds execution. The fresh character has not completed the introductory tutorial; this is a story-opening control rather than a full tutorial-to-story acceptance. It stops before killing Ashfangs, and does not test full-bag retries or Heart of the Ash in the authored world yet. Existing catalogue-level tests cover the four reward combinations separately.

Reproduce on Linux after building the exact combined production core (use an external working directory and the probe from commit `6775cfc25b9e69fd61ae07999635499beac361de`):

```sh
c++ -std=c++20 -I"$SOURCE/src" "$PROBE" "$BUILD/libGameEngineCore.a" -lz -o story-opening-probe
evidence=$(mktemp -d)
./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/saves" > "$evidence/story.log" 2>&1
```

`SOURCE` and `BUILD` point to the matching source and built headless core; `PROBE` is the absolute path of the exact new test source. The save directory must not already exist. Preserve the exit code, source and build identities, output and disposable saves. Check both branch labels and final checks_passed output; no zero-test success. No real character files or CI settings are touched. This probe is intentionally not yet registered with CTest, so a green normal sweep does not imply it passed. Register it only after real execution and timing checks.

Review evidence: master 756d207d, both roadmap section 16 versions, all 17 open PRs and changed path inventories, #52/#53 and the latest #60/#61 discussions. Burger's #51 remains untouched. The new test path is not in another open PR. Inspected current World quest authorization, NPC talk credit, quest definitions, shared replay and existing crafting/save commands. Exact published source read back (blob 9c21f6864b19846de04d7200ca7a9e161d6d4b51); native git ls-remote again fails DNS, so the new probe has not been compiled or run. No gameplay rules, quest rewards, lore, assets, CMake/CI, master or gate changes. Next run this probe and the loaner expiry fixture against the current candidate; fix failures rather than weakening assertions, then extend the same story route through actual Ashfang and Cinder Warden encounters, both final reward contacts and reload. Windows and real player acceptance remain outstanding.


## 18 December — opt-in Ashfang combat and Fangs reward continuation

Part of #52, GAME-007/GAME-005 (roadmap order 2). Extends the existing opening probe, with its default invocation unchanged. `--fangs` continues **each** shield reward branch from its accepted Fangs quest. The story-only control explicitly skips the tutorial through its normal command; it does not claim normal tutorial completion, and it injects no resources, XP, combat damage or health. The route equips the crafted shield, gathers the material-plan copper/tin, smelts and forges a Bronze sword, and funds four stackable healing tonics with earned quest coins and ordinary copper sales (10 ore per batch, 2 coins each, budget 80 coins, at most eight batches). The two funding routes may spend different amounts of simulation time and retain different food.

The probe waits for an actual live authored Ashfang, submits a normal attack and observes a matching player-owned death event before requiring each exact quest count (1, 2, 3). It uses ordinary food commands when sufficiently injured and fails on death, missing commands, respawn timeout or a 2,000-tick per-fight bound. The shared driver caps each session at 20,000 ticks. The fight-phase output records simulation ticks including respawn wait, observed incoming melee damage, minimum health and food use; it is not a human pacing measurement or a balance verdict. This does not test kill credit before acceptance, kill sharing, loot collection, or deaths/retreats.

After the third kill, the probe requires Heart of the Ash to remain locked, travels to Sera, saves READY, reloads, claims exactly five cooked meat and checks the Heart unlock. A second reload checks equipped sword/shield, rejects a repeated Fangs claim without changing the food total, and accepts Heart from Mara at zero progress. Four extra save files (two per shield choice) remain in the private evidence directory; nothing touches a real character. The Cinder Warden encounter and final reward branches are still open.

Use the previous compile instructions with the exact updated probe at [7ff8d6e](https://github.com/Adzffs/GameEngine/commit/7ff8d6ef1b5b9c2cf9c1c075c7f6d3fc6108e83e), then run the opening-only and combat modes in independent new directories:

```sh
evidence=$(mktemp -d)
./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/opening" > "$evidence/opening.log" 2>&1
./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/fangs" --fangs > "$evidence/fangs.log" 2>&1
```

Preserve both exit codes and logs; the combat run must show two reward-contact labels, two `fangs_kills=3` lines, two `heart_accepted_at_zero=1` lines and final checks_passed. Inspect food consumption and health before changing combat balance; a failing/dead run is evidence, not permission to weaken assertions. The four-tonic budget is a deliberately fixed candidate, not a measured requirement. The code is intentionally not registered with CTest before execution/timing evidence.

Reviewed master 756d207d, master and #50 roadmap order, 17 open PRs and all their changed paths, #52/#53, #59/#60/#61 discussions and Burger's #51 scope. No other PR edits this probe. Inspected exact production quest definitions, map placements, replay driver, equipment and shop catalogue, starter recipe sequence and World command structures. The final published source blob f3a4fb607e891e31fd3b5b9637ebe354e5e0ffd9 matched readback. Native GitHub checkout still fails DNS in this environment; neither opening nor combat was compiled or run here. Prior full Linux sweeps remain evidence for 22aafd3 only. No runtime code, quest definitions, lore, master, CI, release or milestone status changed. Next integrate the probe into the current exact review candidate, run both modes and investigate failures, then continue to the boss and both final rewards.


## 18 December — opt-in Cinder Warden and final reward replay

Part of #52, GAME-007 / GAME-005, roadmap section 16 order 2. The [native Linux report](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7853071219) verified opening and Fangs after correcting the ordinary monster kill-credit cast; the [review-only correction #69](https://github.com/Adzffs/GameEngine/pull/69) has the exact tested tree `dec427972ced18e8d304850118311054f8cbc08c` at `791702e2e71b17a9a201ff93709fe589f7241ff7`. Use that core for the next targeted replay; the earlier clean full sweeps apply to `22aafd3` only. No independent native execution is claimed here.

The existing probe adds opt-in `--heart` (implies `--fangs`); opening-only and Fangs modes retain their previous behaviour. Each of the Torren/Nessa shield routes proceeds from its actual Fangs reward reload, accepts Heart at zero and prepares up to a target of 32 stackable healing tonics, funding only the shortfall with existing coins and real copper sales. At 20 coins per tonic, the maximum additional purchase is 640 coins; at most 32 ten-ore sale batches. The authored Warden has 140 HP, accuracy 18, strength 16 and defence 14 with four-tick attacks. The budget and 8,000-tick fight bound are diagnostic choices, not approved balance or pacing targets. The shared driver also caps each session at 20,000 ticks. No developer weapon, direct stat/health/quest mutation, free money, or changes to game rules. A failure at the funding or fight limit is useful evidence, not a reason to increase the budget without investigating.

The probe requires an unambiguous living authored elite, submits a normal attack, uses regular food commands, requires a matching player-owned death event and exact Heart READY progress of one. Output includes preparation cost/time, observed combat damage dealt by the replay player, incoming melee damage, minimum health, food consumption and fight duration; failure diagnostics are partial (the last throwing tick may not reach the event observer). After the kill it travels to Mara and saves READY. Both final reward paths then independently load that same save: Mara grants 75 coins or Brann grants two steel bars, compared as exact deltas. Reject repeat claims at the same contact, save, reload, check all four story quests and equipment, then reject the other contact's reward without changing either item total. This exercises all four shield/final reward combinations on the authored map if the preceding real combat succeeds. Six additional private save files per full run (one READY and two claimed files per shield route). No real character save touched.

Rebuild the exact production core from the correction pin above, compile the [updated probe](https://github.com/Adzffs/GameEngine/blob/c132064d616e578731bc07902c809fbe3847cf10/tests/StoryOpeningReplayProbe.cpp) using the previous instructions, and run all modes in separate new private save directories:

```sh
evidence=$(mktemp -d)
./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/opening" > "$evidence/opening.log" 2>&1
./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/fangs" --fangs > "$evidence/fangs.log" 2>&1
./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/heart" --heart > "$evidence/heart.log" 2>&1
```

Record each exit code separately, exact source/core and probe IDs, and logs. On successful Heart execution require two shield labels, two `warden_kills=1`, two each `heart_reward_contact=Mara` and `heart_reward_contact=Brann`, four `heart_completed_after_reload=1`, and final checks_passed; a printed success label alone is insufficient. If preparation/fight fails, preserve the failure log, stage and available metrics, then review reachability, combat progression and supply requirements before making changes. Do not count this as a completed full tutorial-to-story route (the existing story control skips tutorial normally), human balance/visual acceptance, boss-mechanics design, full-bag reward acceptance, or Windows verification. No CTest registration until native execution and timing evidence.

Review: default master `756d207d`, workshop and master roadmap versions, all 18 open PR changed-file inventories, #52/#53, #59/#61/#69 and Burger #51. No other PR owns this probe; #69 remains a separate correction and #51 remains proposed lore. Source reviewed against the exact corrected core's quest definitions, NPC combat definition, shop catalogue, replay driver, feedback event and command structures. Published probe blob `9a67aedf3b0ffc22de750162205e6bbe8bf45e77` matched readback. Direct Git checkout again fails DNS; the new test has not been compiled or run here. No runtime, roadmap gate, CI, master, deployment, asset or reward changes. Next run the three modes and diagnose any failures, then reconcile the correction and verified probe before a fresh complete regression sweep.


## 19 December — native Heart result and bounded combat-style comparison

Part of #52, GAME-004 / GAME-005 / GAME-007, roadmap section 16 orders 2–4. The [new native Linux receipt](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7864181683) reports exit 0 for opening (49 checks), Fangs (2,952) and Heart (9,694) using the exact runner `2574b444`, core `791702e2` (tree `dec427972ced18e8d304850118311054f8cbc08c`) and probe `cce9d304` (blob `9a67aedf3b0ffc22de750162205e6bbe8bf45e77`). Both player-owned Warden kills, all four reward combinations and duplicate protection after reload passed. The [runner report](https://github.com/Adzffs/GameEngine/pull/70#issuecomment-7864183185) also records no marker, metric or shared-prefix errors and 13 helper tests passing in both Python modes. These are contributor-reported native observations, not independently rerun here.

| Shield route | Warden prep ticks | Fight ticks | Prep + fight at 600 ms/tick | Damage dealt/taken | Minimum HP | Consumed |
|---|---:|---:|---:|---:|---:|---|
| Torren | 7,333 | 1,616 | 89.49 min | 140 / 325 | 51 | 29 tonics + 6 meat |
| Nessa | 7,063 | 1,616 | 86.79 min | 140 / 325 | 66 | 27 tonics + 6 meat |

The 640-coin purchase is a fixed diagnostic budget, not an entry fee or a minimum. The preparation and fight alone exceed the entire 30–60 minute slice design target in #52 at nominal tick duration; the replay excludes earlier stages and is not a human stopwatch result. Preparation takes over four times the fight phase. Both routes consume most purchased tonics. Mara's 75-coin reward does not cover that purchase, but this is not a full profit calculation (loot, retained supplies, earned XP and the alternative steel reward are not valued here).

**Decision:** measure existing combat-style choices before proposing new equipment or changing authored Warden health, damage, defence, rewards or economy. The pinned core's item/recipe/shop catalogues expose Bronze sword and Wooden shield as ordinary combat equipment, not a craftable Iron or Steel sword; the developer weapon is excluded. CombatStyle.h gives Accurate +3 attack accuracy, Aggressive +10 melee strength (one additional maximum-hit point in the ordinary strength formula), and Defensive +3 defence. The default player style is Accurate. These are reasons to experiment, not predictions of a successful or cheaper route.

The [new opt-in comparison arms](https://github.com/Adzffs/GameEngine/commit/384902f8afecda7e1e2d00b3edb55b50895881c0) keep the original three modes unchanged and run the same preparation on both shield routes. Immediately after Warden preparation, each explicit arm submits the existing authoritative SetCombatStyleCommand, checks the selected style, and emits the resulting attack accuracy, melee strength and defence before the ordinary attack. All three arms incur the same extra command tick; neither funding budget nor healing policy changes. Existing Warden/final-reward checks remain mandatory. The original native receipt remains pinned to the older probe, not this new blob.

Build the same core, compile the new probe as above and use **separate new save directories** for each arm:

```sh
evidence=$(mktemp -d)
for style in accurate aggressive defensive; do
    ./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/$style" "--heart-$style" > "$evidence/$style.log" 2>&1
    printf '%s exit=%s\n' "$style" "$?"
done
```

This comparison is manual opt-in; the existing pinned three-mode runner has not been changed. Record source/core IDs, per-route selected style and ratings, fight-phase ticks, incoming damage, minimum HP, supplies consumed, kills and reward/reload outcomes (or partial failure evidence). Compare explicit Accurate against both alternatives first. Only after a successful arm uses fewer supplies, rerun a separately bounded lower-budget experiment that accounts for funding time; do not infer its success from unused supplies because shorter preparation may change timing and RNG. Repeat with independent seeds before proposing balance changes. If no current route is reasonable, compare a narrowly scoped authored encounter-stat candidate against the control and retain exact quest/persistence regressions.

Review: master `756d207d`, both roadmap versions, all 19 open PR path inventories, #52/#53, #51/#59/#61/#69/#70 and current combined review pin `d9f8f035`. No overlapping probe ownership outside #59; Burger's #51 remains unapproved and untouched. The new source blob `acce8589e118680807a7eef14f6766838b97a886` matched readback; command and ratings fields checked against the exact core. Native checkout still fails DNS, so these new arms have not been compiled or executed. No runtime, CI, balance, master or release change; latest full integrated sweep, uninterrupted tutorial handoff, Windows, human pacing and presentation acceptance remain open. Next verify the style comparison and reconcile the tested core/probe before the full sweep.


## 19 December — lower-budget Aggressive comparison and independent route diagnostics

Part of #52, GAME-004 / GAME-005 / GAME-007, roadmap section 16 orders 2–4. The [native explicit-style report](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7869166598) used core `791702e2` and probe `384902f8`. At identical preparation (32 purchased tonics, 640 coins), Aggressive reduced fight-phase duration from 1,616 to 1,116 ticks and incoming damage from 325 to 213 on both shield routes. Torren consumed 19 tonics plus six meat and Nessa 18 plus six meat; both final reward reloads passed in each. Defensive exhausted all 38 food items and died on both routes (Nessa was a separate one-route diagnostic). These are contributor observations, not independent reruns. The [native funding comparison](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7869116737) found the current copper circuit faster than four ten-log batches for +40 coins. The checkpoint had 18 free slots, so the proposed twenty-ore batch was not attempted. Do not change shop locations or resource prices on that evidence.

**Decision:** retain the existing explicit Aggressive 32-tonic control and compare targets of 24 then 20 with no change to equipment, healing policy, ordinary commands, quest/reward assertions or authored combat/economy rules. At 20 coins per tonic, maximum purchases are 480 and 400 coins rather than 640, saving up to 160 and 240 coins (25% and 37.5% of the fixed purchase budget). This is a target, not a forced discard of already owned supplies, a measured minimum, or an estimate of exact preparation ticks. Shorter funding changes tick/RNG history; even the 24-tonic arm may fail. Run each shield route in its own process so the first death cannot mask the second result. Existing opening/Fangs/Heart and explicit-style invocations with no route selector retain both routes and the 32-tonic control. The optional route selector is only valid for explicit style modes and is diagnostic, not an acceptance receipt.

Rebuild the same pinned core and compile the [updated probe](https://github.com/Adzffs/GameEngine/blob/779f7ae6d88d515a21059d5c02f12ed2ccdf7b2f/tests/StoryOpeningReplayProbe.cpp) as above. Use a new private evidence root and retain every exit code, even for failed attempts:

```sh
evidence=$(mktemp -d)
for mode in heart-aggressive heart-aggressive-24 heart-aggressive-20; do
    for route in torren nessa; do
        label="$mode-$route"
        if ./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/$label" "--$mode" "--$route" > "$evidence/$label.log" 2>&1; then
            code=0
        else
            code=$?
        fi
        printf '%s exit=%s\n' "$label" "$code" | tee -a "$evidence/exits.txt"
    done
done
```

For each process, record the selected route, supply target and actual purchases/coins, prep ticks, fight ticks, damage, min HP, food used and outcome. For success require exit zero, the expected single shield route, one Warden kill, both distinct final reward contacts and both reload checks plus the final summary; retain partial failure output otherwise. Confirm the 32-tonic controls reproduce the previous explicit-style evidence before attributing differences to budget. Do not run the two-route receipt checker on individual-route diagnostics; the existing pinned runner and its acceptance gates are unchanged. Next repeat viable arms under independent seeds and measure the continuous tutorial-to-story route, including earlier quest time. If the full 30–60 minute target remains unachievable, investigate a narrowly scoped authored boss or supply candidate with explicit controls; do not reduce the difficulty merely to make this scripted route pass.

Verification here: standalone C++20 harness copied the argument parsing and route filter with a minimal CombatStyle stub, checking 27 valid/invalid cases (including default modes, both new targets, single-route selection, invalid route, extra arguments) with GCC warnings-as-errors/UBSan and optimized -DNDEBUG: 27/27 each. The published probe readback matched the intended replacement; blob `467f488dbe312f06495998ae4895d04ed2e59ddb`. Fresh native git ls-remote failed DNS, so the complete probe has not been compiled or executed here. Review covered default master `756d207d`, both roadmap versions, all 19 open PR changed-path inventories, #52/#53 and recent #59/#61/#64/#69/#70/#51 discussions. No sibling owns this probe; Burger's proposal stays separate. No CI, runtime, master, release, lore or paid asset changes. Keep current full regression, balance, continuous tutorial handoff, Windows and human acceptance gates open.


## 19 December — isolate Warden combat-seed sensitivity

Part of #52, GAME-004 / GAME-005 / GAME-007, work order 2–4. The six lower-budget runs above still have no new native receipt in #59 or #61 at this review. Do not change live balance based on the single successful Aggressive seed.

The [opt-in probe extension](https://github.com/Adzffs/GameEngine/commit/e466c5ae8bbb83590c7a7f09f67c0d7a313df2a6) accepts a final unsigned decimal combat seed only with an explicit Warden style and a single shield route. Invalid/overflowing seeds fail before creating the output directory. The seed applies only to the restored world after the earned Fangs claim; opening, crafting, Ashfangs, gathering/reward streams (9001/7331), and final reward reload worlds are unchanged. The constructor's argument order was inspected on the pinned core 791702e2. This isolates post-Fangs combat-stream variation, not whole-journey randomness or player skill. The explicit seed is logged before preparation; earlier worlds and all existing no-seed invocations retain 1337. No change to the acceptance runner.

After executing the six existing arms, select only budgets that pass both routes at 1337, keeping 32 as the control. For each selected budget run both routes at the same predeclared seeds; for example, a successful 24-tonic candidate:

```sh
evidence=$(mktemp -d)
for seed in 1337 42 2027 8675309 314159265; do
    for mode in heart-aggressive heart-aggressive-24; do
        for route in torren nessa; do
            label="$mode-$route-$seed"
            if ./story-opening-probe "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/$label" "--$mode" "--$route" "$seed" > "$evidence/$label.log" 2>&1; then
                code=0
            else
                code=$?
            fi
            printf '%s exit=%s\n' "$label" "$code" | tee -a "$evidence/exits.txt"
        done
    done
done
```

Use the same core, map, probe and ordinary commands, isolated saves and log criteria as above. Confirm explicit 1337 reproduces the implicit default, including earlier-stage ticks and reward outcomes. Keep failed attempts and partial metrics in the denominator; require the logged seed and selected route to match the invocation. Report per budget and route: successful complete reward/reload runs out of five, all failures with stage and reason, min/median/max prep and fight ticks, total supply costs, food consumption and minimum HP for successful runs (partial failed metrics separately). Record exact source pins. This five-seed screen is a diagnostic, not a statistical guarantee: no declaring a safe budget or balance acceptance solely from five successes. Do not change prices or Warden stats until actual evidence and full journey timing justify it.

Verification: standalone copy of ParseWardenSeed passed 14 cases under GCC C++20 warnings-as-errors/UBSan and 14 optimized, including zero, 1337, uint32 max, empty, sign, whitespace, hexadecimal-like input, trailing junk and overflow. Published probe blob `cae56a9f868c1528da47d82de372fee75f568bc2` matched intended replacement. This verifies only the numeric parser and source readback, not the entire CLI or native gameplay. Fresh git ls-remote failed DNS; no full compilation, seed execution or performance claims. Reviewed master 756d207d, both canonical roadmap snapshots, 19 open PR file inventories, both open issues and current #59/#61/#70 discussions; #51 is still proposed lore and unchanged. Keep balance, continuous tutorial, latest integrated sweep, Windows and human acceptance gates open. No runtime, paid assets, CI or master changes.


## 19 December — paired larger-batch Warden preparation

Part of #52, GAME-004/005/007, work order 2–4. New native evidence: [six budget controls](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7874474943), [30 paired seed runs](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7874498803) and [equal-output funding comparison](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7874452618). All 30 Warden attempts passed, but 20 tonics exhausted stock in 8/10 attempts and 24 in 4/10; 32 never exhausted stock in this five-seed sample. The 20-tonic partial story still required 83.36/85.63 nominal minutes on seed 1337, excluding tutorial and reward legs. The separate +180-coin comparison saved 595/598 ticks with 18-ore batches versus 10 (roughly 28%). These are separate experiments, not an end-to-end larger-batch Warden result.

[Probe change](https://github.com/Adzffs/GameEngine/commit/548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce): opt-in final argument `--ore-batch-18` requires an explicit style, single route and numeric seed. The larger-batch arm matches the ten-ore control's rounded funding total exactly (20 coins per original batch, 2 per ore), using up to 18 ore and a partial final batch if needed. It verifies empty ore stock and sufficient earned empty bag slots before gathering each batch, rejects a mismatched payout or final funding total, and emits the batch limit, target funding and sale count. No bank detour, injected items, prices, reward policy or combat changes. Original invocations retain their ten-ore loop and log format.

First compare the 24-tonic arm (not a safe recommended player budget) against its previously measured control on the same five seeds, using fresh private directories per run. Keep the 32-tonic control for later comparison if useful.

```sh
evidence=$(mktemp -d)
for seed in 1337 42 2027 8675309 314159265; do
    for route in torren nessa; do
        for batch in 10 18; do
            label="$route-$seed-ore$batch"
            set -- "$SOURCE/content/worlds/river-crossing.blockout.json" "$evidence/$label" --heart-aggressive-24 "--$route" "$seed"
            if [ "$batch" = 18 ]; then set -- "$@" --ore-batch-18; fi
            if ./story-opening-probe "$@" > "$evidence/$label.log" 2>&1; then
                code=0
            else
                code=$?
            fi
            printf '%s exit=%s\n' "$label" "$code" | tee -a "$evidence/exits.txt"
        done
    done
done
```

Use exact core 791702e2 and updated probe pin above. Require the original reward/reload checks and matching route/seed; confirm original ten-ore controls reproduce prior metrics. Compare final coin balances or earned funding explicitly, prep and fight ticks, remaining supplies and health; retain failure logs, including capacity failures. A different funding route may change world state and combat timing, so do not assume equal fight outcomes merely because the seed matches. Do not feed single-route experiments to the two-route acceptance runner.

Verification this run: 641 integer funding deficits (0 through 640) enumerated in an isolated JavaScript arithmetic check, verifying exact rounded funding, positive batches <=18 and no more trips than the control. Published C++ file readback matched intended replacement (blob ac4094d5). This is not a compiled C++ test, CLI test, or native replay. Native git ls-remote still failed DNS; full C++ compilation, the larger-batch arms and integrated acceptance remain pending. Reviewed current master 756d207d, both canonical roadmap versions, 19 open PR changed-path inventories and two open issues, including Burger's #51 and latest #59/#61/#70 evidence. No runtime, lore, CI, master, release or roadmap gate changes.

Decision: measure the larger-batch Warden route before altering prices or authored boss stats. Separately measure Fangs completion and Heart unlock as a possible first-session payoff; this is not a changed scope or approved replacement for Warden acceptance. Prioritize combined integration and continuous starter journey evidence over more diagnostic variants.
