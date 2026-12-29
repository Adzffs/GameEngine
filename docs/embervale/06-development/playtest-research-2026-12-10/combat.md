# C1. How long should the first Mossling fight last?

[Research index](README.md) · [600 runs in CSV](mossling-runs.csv) · [Current NPC ratings](../../../../src/NPC/NpcDefinitionDatabase.cpp) · [Combat formulas](../../../../src/Combat/CombatFormulas.cpp) · [World events and XP](../../../../src/World/World.cpp)

**Try 10 HP and a minimum of one damage after a successful player accuracy check for the introductory encounter.** This is the best candidate among the six variants for a proposed 20–40 second lesson. Keep repeat enemies and rewards unchanged until separate balance tests. None of the experimental variants shipped.

## Why the first fight feels slow on paper

In the reviewed build the Mossling has 20 HP. A fresh player on the default Accurate style needed a median **54 attacks**. Of 5,444 player attacks, **1,384 missed** and **2,060 passed accuracy but dealt zero**. Together that is 3,444 zero-damage events, or 63.3%. Calling all of them misses would overstate the accuracy problem. The renderer already differentiates MISS and BLOCK in [combat feedback](../../../../src/Graphics/Graphics.cpp).

The initial review estimated 30 seconds to reach five damage by looking inside existing fights. The follow-up ran actual 5 HP targets and reproduced the 30-second median. Even so, the median fight’s longest sequence of zero-damage attacks was four, and one run had thirteen in a row. A shorter health bar alone does little for those stretches.

[Jagex’s Old School RuneScape update of 29 May 2024](https://store.steampowered.com/news/posts/?enddate=1716976458&feed=steam_community_announcements), under *Project Rebalance* and the minimum-hit change, gives a useful alternative. A successful accuracy check followed by a zero roll becomes one damage. A miss remains a miss. Turning zero into one preserves the probability of the larger rolls. Rerolling the damage or raising every value by one would change that distribution. The experiment borrowed only this rule.

## Results

Each row covers 100 fights. Seconds run from the first resolved player attack to the target death event. P90 is the 90th sorted observation in a set of 100. “Unhurt” means no damage was received during that fight. All 600 encounters ended in a kill.

| HP | Damage on success | Median seconds | P90 | Fastest–slowest | Zero-damage attacks | Unhurt | In 20–40 s |
|---:|---|---:|---:|---:|---:|---:|---:|
| 20 | Current | 127.2 | 160.8 | 76.8–201.6 | 63.3% | 1 | 0 |
| 20 | Minimum 1 | 62.4 | 72.0 | 45.6–76.8 | 25.4% | 5 | 0 |
| 10 | Current | 64.8 | 81.6 | 33.6–108.0 | 63.2% | 6 | 4 |
| **10** | **Minimum 1** | **28.8** | **38.4** | **21.6–48.0** | **26.5%** | **16** | **91** |
| 5 | Current | 30.0 | 45.6 | 12.0–57.6 | 63.4% | 20 | 60 |
| 5 | Minimum 1 | 14.4 | 19.2 | 9.6–24.0 | 26.8% | 41 | 6 |

| HP and rule | Attacks | Misses | Accurate zeros | Median swings | Longest zero streak, median / P90 | P90 time to first damage |
|---|---:|---:|---:|---:|---:|---:|
| 20 current | 5,444 | 1,384 | 2,060 | 54 | 7 / 12 | 9.6 s |
| 20 minimum 1 | 2,682 | 682 | 0 | 27 | 2 / 3 | 2.4 s |
| 10 current | 2,718 | 680 | 1,038 | 28 | 5 / 9 | 9.6 s |
| 10 minimum 1 | 1,360 | 360 | 0 | 13 | 1.5 / 3 | 2.4 s |
| 5 current | 1,366 | 357 | 509 | 13.5 | 4 / 7 | 9.6 s |
| 5 minimum 1 | 683 | 183 | 0 | 7 | 1 / 2 | 2.4 s |

At 10 HP with the minimum, every paired fight was shorter than the baseline. The median paired saving was 98.4 seconds. Nine still exceeded 40 seconds. None finished under 20. At 5 HP with current rules, 20 were too short and 20 too long. Combining 5 HP with the minimum put 94 under 20 seconds.

### Check the target before choosing

These counts change with the proposed teaching time. The windows are inclusive and overlap. They are exploratory design choices, with no claim that another game or a player study established them.

| Candidate | 15–30 seconds | 20–40 seconds | 30–60 seconds |
|---|---:|---:|---:|
| 20 current | 0 | 0 | 0 |
| 20 minimum 1 | 0 | 0 | 48 |
| 10 current | 0 | 4 | 47 |
| 10 minimum 1 | 56 | 91 | 44 |
| 5 current | 42 | 60 | 50 |
| 5 minimum 1 | 26 | 6 | 0 |

For a longer lesson, 5 HP under the current rule fits 30–60 seconds most often in this sample, by a narrow margin. Observe whether new players can identify a miss, recognise a hit, find their health and act before victory. Choose the time range on that evidence.

### Preparation matters for survival

| Build and route | Runs | Median / P90 seconds | Median damage received | Unhurt | In 20–40 s |
|---|---:|---:|---:|---:|---:|
| Current, short | 50 | 127.2 / 151.2 | 10 | 0 | 0 |
| Current, prepared | 50 | 128.4 / 168.0 | 5 | 1 | 0 |
| 10 minimum 1, short | 50 | 28.8 / 40.8 | 2 | 0 | 43 |
| 10 minimum 1, prepared | 50 | 28.8 / 36.0 | 1 | 16 | 48 |

All 16 unhurt runs in the candidate came from the prepared route. A compulsory heal after the fight could be impossible. Use conditional food guidance when healing is useful, and let a healthy player proceed. The shield, food, preparation and quest progress differ together. The comparison cannot isolate the shield’s effect.

## How the runs were made

1. Start from [e468b28](https://github.com/Adzffs/GameEngine/commit/e468b288e95141caab94473de2c78086591af01b), Windows Release, C++20, GCC/UCRT64, CMake and Ninja. Use [the River Crossing snapshot](../../../../content/worlds/river-crossing.blockout.json), the project’s [authoritative command replay](../../../../src/Tools/AuthoritativeReplay.h) and a new unfunded player for every row. The harness ran outside the game tree.
2. For each of 20, 10 and 5 HP, run the unchanged roll and the minimum-one roll. In isolated copies of the NPC definition, change only the final health field in `CombatRatings{3, 2, 2, 20}` for the passive Mossling. For the minimum variant, after `EvaluateMeleeAttack` and before `ApplyMeleeDamage`, set `rolledDamage` to 1 only for a player attacking that passive type where `didHit` is true and the original roll is 0. Consume the normal random draws. No change to incoming attacks. The experimental objects were linked against the existing core outside the distributed build.
3. For each variant, replay both routes with combat seeds **1337 through 1386** inclusive, reward seed **7331**, gathering seed **9001**. Both accept Gathering Basics and Mining Basics, gather normal logs, make planks, mine copper and three tin, smelt bars, forge and equip the bronze sword, then use Accurate. No altered inventory or injected damage.
4. **Short route.** Gather one log and three copper. Skip shield, quest payout and food. Sword equipped at tick 229. First player attack resolved at tick 270.
5. **Prepared route.** Gather ten logs and five copper. Craft and equip the shield before mining. Equip the sword at tick 376, bank spare logs, claim both rewards, buy two cooked meat and use one before combat. First player attack resolved at tick 500.
6. Submit an attack on the passive Mossling. Let normal repeated attacks resolve. No food during the measurement. Read committed melee and death events until the target dies, with a 2,000-step guard. Deposit the pickaxe after the fight and close the bank. The 100 baseline runs matched the original review for all fields shared with that run.

The [CSV](mossling-runs.csv) is the experiment record. `min_on_success=0` keeps the original distribution. Absolute tick fields are measured from each route start. `elapsed_ticks` is kill minus first attack. `first_damage_delay_ticks` is time from that first attack to the first positive result, including zero delay. `longest_zero_streak` counts consecutive outgoing attacks applying zero damage. Damage taken is summed from incoming events. Final HP can differ by equipment. `bank_close_tick` includes travel after the kill. Zero-damage percentages pool attacks. Other distribution summaries weight each fight equally.

### Recalculate the main table

Run the following with Python 3 from the folder containing the CSV. It verifies every variant has both routes for every seed. One tick equals 0.6 seconds.

```python
import csv
from collections import defaultdict
from statistics import median

groups = defaultdict(list)
with open("mossling-runs.csv", newline="", encoding="utf-8") as data:
    for row in csv.DictReader(data):
        r = {k: (v if k == "route" else int(v)) for k, v in row.items()}
        assert r["kill_tick"] - r["first_attack_tick"] == r["elapsed_ticks"]
        assert r["damage_dealt"] == r["target_hp"]
        groups[r["target_hp"], r["min_on_success"]].append(r)

expected = {(s, route) for s in range(1337, 1387) for route in ("short", "prepared")}
assert set(groups) == {(hp, m) for hp in (20, 10, 5) for m in (0, 1)}
for key, runs in groups.items():
    assert len(runs) == 100 and {(r["seed"], r["route"]) for r in runs} == expected
    times = sorted(r["elapsed_ticks"] * 6 / 10 for r in runs)
    zeros = sum(r["misses"] + r["accurate_zero"] for r in runs)
    attacks = sum(r["attacks"] for r in runs)
    print(key, median(times), times[89], times[0], times[-1],
          round(100 * zeros / attacks, 1), sum(r["damage_taken"] == 0 for r in runs),
          sum(20 <= t <= 40 for t in times))
```

These are paired software experiments with 50 combat seeds reused across routes and conditions. They are not 600 independent people. Travel, first-click latency, rendering, reading and human reactions are outside the timed interval. The CSV allows analysis of recorded events. Recreating the simulations requires the above isolated harness changes. The stock build does not expose a tuning switch.

## Side effects to check before any release

- **XP and economy.** `AwardMeleeStyleExperience` pays four Attack XP per point applied on Accurate. In these solo kills that gives 80 XP at 20 HP, 40 at 10 and 20 at 5. Shorter repeat fights may still raise XP and guaranteed loot per minute. Measure complete cycles including travel, respawn, bank space, consumables and recovery. Check [the full-bag case](starter-journey.md#j3-the-missing-reward) first.
- **Scope.** The experiment changed the passive type for the isolated run. A production introduction would need a one-time eligibility rule that survives reloads, death and abandoned fights. Avoid a repeatable tutorial reward. Compare a distinct practice encounter against the complexity of giving the same creature different rules. Keep normal progression unchanged during the comparison.
- **Styles and feedback.** Repeat with Aggressive, Defensive, different equipment, later levels, additional seeds and separate reward/gathering seeds. Test misses, positive damage, fatal events and catch-up ticks. Preserve each actor’s actual outcome and one feedback event per committed action.
- **Wider route.** The separate [starter journey replay](../../../../src/Tools/StarterJourneyReplay.cpp) passed its existing checks once per variant. Baseline first kill was tick 677 of 2,370 total. The 10 HP minimum variant reached it at 541 of 2,067. These longer runs include food checks, save checkpoints, death and single recovery. Their absolute times measure a different sequence and cannot replace the first-attack interval.

## 12 December follow-up: reproducible balance audit and scope decision

Part of [issue 53](https://github.com/Adzffs/GameEngine/issues/53) and [vertical slice 52](https://github.com/Adzffs/GameEngine/issues/52); roadmap order 3 (C1). Source reviewed at [aad4cfaa](https://github.com/Adzffs/GameEngine/commit/aad4cfaa9417199308292e3c44545c8e47769544), the current character-workshop candidate. This is a tooling increment, **not a new combat build**. It leaves the archived CSV, ordinary Mossling, reward table, player save, map and combat code unchanged.

### Reproduce the audit

From the repository root, with Node.js (no package install or native build needed):

```sh
node tools/analyze_mossling_runs.js --self-test
```

The [read-only analyser](../../../../tools/analyze_mossling_runs.js) validates the exact archived schema, all six variants, both routes and every seed, rejects duplicate/missing runs and inconsistent counters, then reports pooled and route-specific summaries and matched comparisons against the corresponding 20 HP control. It also accepts a CSV path as an optional argument. It intentionally rejects other experiment schemas; future style/repeat-encounter datasets need their own documented schema and validation.

The pure JavaScript analyser and its self-test were executed against the repository's 600 archived rows (blob `1c89b074834a1781fda5597aeaed2c60523af6b6`). The published timing reference, CRLF parity and eight invalid-input fixtures passed. The repository could not be cloned in the execution environment (GitHub DNS lookup failed); the Node CLI wrapper and native gameplay/build are not separately verified here.

### Economy implications of the recorded fights

The archive measures Accurate-style solo fights only. The [committed melee XP rule](../../../../src/World/World.cpp) awards 4 Attack XP per actual point applied on Accurate, so the XP below is **inferred**, not a new saved-XP measurement. The fight-only rate divides total inferred XP by total measured fight minutes, not by median duration. Start-to-bank uses the recorded bank-close tick measured from route start, so it includes preparation and travel. Neither is a repeated-kill experiment.

| HP / damage rule | Attack XP per completed kill (inferred) | XP / fight min (inferred) | XP / route-start-to-bank min (inferred) | Kills / fight min (observed intervals) |
|---|---:|---:|---:|---:|
| 20 / current | 80 | 37.43 | 12.49 | 0.47 |
| 20 / minimum 1 | 80 | 77.46 | 15.10 | 0.97 |
| 10 / current | 40 | 38.20 | 7.53 | 0.95 |
| 10 / minimum 1 | 40 | 79.37 | 8.39 | 1.98 |
| 5 / current | 20 | 39.49 | 4.19 | 1.97 |
| 5 / minimum 1 | 20 | 85.76 | 4.45 | 4.29 |

For the proposed 10 HP/minimum-one lesson, all 100 matched fights are faster; median paired saving 98.4 seconds. The short route fits the 20–40 second target in 43/50 cases, the prepared route in 48/50. The prepared route has 16 unhurt fights; do not require a healing action if health is already full.

At the same time, inferred fight-only XP throughput is about 2.12 times the control and fight-only kill throughput about 4.2 times the control. This does not establish actual farming profit: the sample excludes repeated respawn/travel, reward delivery and selling, and the route-start-to-bank XP rate is lower. It is evidence **against globally replacing** the normal creature with the lesson tuning. A minimum-one rule on its own also changes XP throughput materially.

### Runtime scope review: why the tuning is still a candidate

- [NPC definition](../../../../src/NPC/NpcDefinitionDatabase.cpp) supplies a single 20 HP Mossling rating. [Monster](../../../../src/Entity/Monster/Monster.cpp) owns the actual health pool and restores it to the same cap. Changing the catalogue would change ordinary repeat fights; subtracting ten HP outside the committed attack would falsify damage/XP/feedback.
- [Tutorial state](../../../../src/Tutorial/TutorialState.h) stores a monotonic step, with skip/restore support; its loot receipt is session-local. [World](../../../../src/World/World.cpp) advances SAFE_COMBAT after a death event credited to the player, after reward processing. A step check alone does not identify a private encounter, bind it to a particular target, or cap boosted partial-fight XP when a player abandons/reloads a fight. It also does not justify changing a shared target's health in response to a player's tutorial status.
- The current [melee resolver](../../../../src/Combat/MeleeAttackResolver.cpp) rolls accuracy and, on success, damage. If a bounded lesson is later implemented, apply minimum-one only on a successful hit with a positive maximum hit, after the existing RNG draws and before normal committed damage; leave misses, ordinary fights, incoming damage and the applied-damage XP rules alone.

**Recommended next implementation gate:** compare a distinct, owner-scoped practice encounter with the current real Mossling route. Do not create another global respawning target with the normal rewards and boosted damage. Establish eligibility from the authoritative persisted checkpoint, how the lesson target is bound to the eligible player, how HP/partial progress and XP behave across abandon/death/reload, and how completion/rewards remain exactly once without a new save format unless the design requires one. If these invariants cannot be satisfied with the existing state, propose the narrow persistence change rather than bypassing them. Keep the standard target accessible and unchanged for players who skip or finish the lesson.

Before advancing C1, execute the real candidate and control with all combat styles, positive/zero maximum hit, successful zero/miss/fatal/catch-up events, unhurt and injured players, short and prepared routes, interrupted/abandoned fights, save/reload, multiple actors where applicable, and repeated normal encounters with XP/loot/respawn timing. Verify capacity and reward receipts; do not infer persistence correctness or economy balance from the archived 600 rows. No roadmap status changed.

[Next chapter · Interface, art and navigation](interface-and-world.md)

## 15 December — explicit introductory damage policy (not activated)

Part of C1 / GAME-004. Reviewed master `756d207d`, the #50 baseline `aad4cfaa`, all 13 open PRs (including #51 worldbuilding and #60's World/persistence changes), and issues #52/#53. The resolver and service now accept an explicit `MeleeDamageRule`, defaulting to STANDARD; successful zero rolls become one only under the introductory policy and with positive maximum hit. Accuracy, draw ranges/count, positive rolls, misses, damage commitment, XP and rewards are unchanged for existing callers. This is the independently implementable arithmetic increment while #60 owns World.cpp; it does not activate the rule, create a practice Mossling, or change its health.

The existing MeleeAttackResolverTests target gains an exhaustive 5 × 5 × 4 roll fixture (900 assertions), including actual damage capped by remaining health and no damage to a dead target. The production test target is not yet compiled/executed: native GitHub checkout still fails DNS. The maximum-hit formula currently clamps to at least one, so a zero-maximum input cannot be produced through this resolver; the guard is defensive. No claim of gameplay or repeat XP/loot verification.

The next increment must establish authoritative owner/target binding and a persisted lifecycle or a strictly bounded practice reward design before passing the policy at any live call site. Coordinate with #60 and refresh #61's pins after integration. Preserve ordinary 20 HP repeat encounters, incoming attacks, save compatibility and exactly-once lesson completion; use both starter routes and all combat styles for the real candidate. C1 and GAME-004 remain open; no roadmap gate advanced.

### Executed isolated production resolver check

GCC 14.2.0, C++20, `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`: all **34,848 paired roll scenarios** passed using the exact published MeleeAttackResolver.cpp, CombatFormulas.cpp and six headers (all eight Git blob hashes matched). The probe enumerated strength ratings -20, 0, 10, 20 and 50, attack and defence maxima 1–8, all inclusive attack/defence/damage rolls. A deterministic RandomSource stand-in asserts every requested range and counts draws; a one-health Combatant stand-in clamps damage. Each scenario compares implicit and explicit STANDARD against the introductory policy, checks accuracy, damage, maximum hit, rolled accuracy values, draw counts, pre-commit damage and capped/repeated application. This is a direct compilation of the production resolver/formulas, not a build of CombatService, HealthPool or World; the stand-in does not prove production health or persistence behavior. The checked implementation is [c0d63f1](https://github.com/Adzffs/GameEngine/commit/c0d63f16107750f24db3f51e869bf1904479351d). The repository regression target remains unexecuted. The original design reference is [Jagex's 29 May 2024 rebalance](https://store.steampowered.com/news/posts/?enddate=1716976458&feed=steam_community_announcements); only the post-accuracy promotion rule is borrowed, not its global scope.


## 15 December — owner-bound lesson lifecycle and bounded health budget

C1 / GAME-004, still **not activated**. Reviewed master `756d207d`, character workshop `aad4cfaa`, all 13 open PRs, including the experimental worldbuilding #51, and issues #52/#53. The current World advances SAFE_COMBAT on any credited kill and awards melee XP on committed damage. Changing a shared Mossling would therefore be unsafe. The current v13 save has a tutorial step but no remaining lesson health. #60 owns World changes; #59 already edits the text save codec. This increment avoids both contested paths and does not change the save version.

[IntroductoryEncounterState](../../../../src/Tutorial/IntroductoryEncounterState.h) is a per-character value component with a ten-point lifetime damage budget during SAFE_COMBAT, intended for a private non-respawning target. It rejects invalid/foreign owner-target identities, shared or refilled HP, stale checkpoints, inconsistent committed damage and duplicate positive damage commits. Retiring an encounter clears its session binding but not its remaining health; a restored state can bind new authoritative entity IDs at the exact remaining HP. Zero health is a transient defeat state; saving it at SAFE_COMBAT is rejected. After advancing or skipping, the target must be retired before saving the canonical inactive value. The authorization pattern follows [OWASP's server-side, per-request object authorization guidance](https://cheatsheetseries.owasp.org/cheatsheets/Authorization_Cheat_Sheet.html).

### Executed evidence

GCC 14.2.0 / C++20, `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`: **13,216 assertions passed**, using the exact new header and [test cases](../../../../tests/IntroductoryEncounterCases.h), plus the existing TutorialState.h and TestSupport.h (all four Git blob hashes match). A small standalone main invoked TestIntroductoryEncounterState directly, independent of the full game. It covered every tutorial step and adjacent invalid enum/HP values, valid and invalid damage transitions, foreign identities, stale commits, retirement/rebinding and all 512 ordered partitions of ten damage, restoring between hits. The sum of accepted positive damage was ten for every partition; this is not an actual XP or save-file test. The same cases are called from the existing MeleeAttackResolverTests target, not executed in full. Native checkout still fails GitHub DNS resolution.

### Required integration contract (before activation)

1. Add one canonical remaining-health scalar to a new save version coordinated with #59, capturing/restoring it in the same snapshot as XP, loot and tutorial step. Older versions default to ten, with completed/skipped characters remaining ineligible. Reject invalid scalar/step combinations and reject any attempted half-completed defeat save. Do not persist session entity IDs.
2. Store one state per authoritative player; spawn one distinct, private, non-respawning target with max HP ten and current HP equal to the saved remainder. Prevent healing/reset of that target. Bind only after verifying actor type, owner identity and target identity; prevent foreign damage, foreign targeting/retaliation and foreign loot through every command and completion path. Check authorization again immediately before damage and RNG, not only at admission. Remove retired target and queued actions before unbinding; do not recycle the same owner/target pair while stale actions can exist.
3. For an authorized outgoing hit only, use the existing opt-in resolver policy, verify observed damage/health transition, then commit progress and original style XP from actual damage together. A rejected transition must not leave partial mutation or award XP: validate preconditions before applying damage and structure the single-threaded commit accordingly. No damage-budget refill on death, abandon, world change or reconnect. Normal incoming attacks and ordinary Mosslings remain unchanged.
4. On final hit, process the one lesson reward/receipt and advance SAFE_COMBAT in the same tick before a save can occur; retire the target. On normal kill or skip that advances the checkpoint, retire any active lesson without granting another reward. Preserve current capacity handling, quest credit policy and healthy-player progression. The component alone does not enforce reward authority or cross-character isolation at World call sites.
5. Verify both routes, every combat style, normal repeat XP/loot/respawn, full bags, save/reload after each hit, interrupted fights, owner death, multiple actors, skip and ordinary kill while the lesson is active. Refresh #61's combined pins only with coherent dependencies; C1, GAME-004 and R4 remain open.

No World, catalogue, map, save schema, CI or runtime balance change is made here. The lifecycle component is deliberately not yet connected to Player/World/persistence: its tests establish a reusable contract, not a playable private encounter.

## C1 persistence increment — 15 December 2026

PR #56 adds per-Player encounter state, a mandatory v14 health scalar, canonical semantic validation and capture/reconstruction. Only remaining health is persisted; runtime bindings are discarded. Legacy v1–13 saves start at 10 (including existing SAFE_COMBAT checkpoints); completed/skipped tutorials retain their checkpoints. Invalid health, duplicate/missing scalars and half-committed defeats fail closed. No spawn, combat activation, XP or loot changes yet.

The old v13 golden text is retained. New codec fixtures cover migration, 1–10 HP round trips with fresh IDs, malformed and misplaced fields, and rejecting an unfinished defeat until target retirement and checkpoint advance. Quest persistence golden version updated. Version bump is necessary because omitting the field on a partially damaged encounter would replenish the XP budget. Old readers reject v14; preserve v13 backups.

Coordination: #59 also edits the codec and its tests (earned quest unlock repair); new changes avoid its implementation hunks. Three-way integration and combined migration testing remain necessary. #60 owns World and token catalogue; the combined item-token enumeration test also needs to cover the two loaner types. No edits to #59, #60 or Burger's #51. #61 pins need refreshing. GitHub DNS prevents native checkout, so no native build or production regression execution; source and fixtures are proposed. C1 and roadmap order 3 remain open. Next: private spawn/retirement and authoritative damage/XP/checkpoint transaction.

**Read-back evidence for 6693521:** GitHub reported nine changed paths. A source-text gate audit covered 20 existing version predicates with 273 comparisons: v1–13 memberships are unchanged and v14 follows v13 for shared fields and the six-quest catalogue. These are static checks, not execution of the codec. Applying the exact #59 patch contexts to the published C1 source succeeded for both codec hunks and the one test hunk (three of three); this is an in-memory textual applicability check, not a complete Git integration build. Checked the 11 other sibling PR file lists: only #59 shares the two documented paths. #56 was mergeable against #50 at implementation commit 6693521. No new C++ tests were executed; do not infer save migration or gameplay acceptance from this evidence.


## C1 private target registration — 15 December 2026

On PR #56, add an inactive, World-only EntityManager factory. It validates the live Player and SAFE_COMBAT checkpoint, refuses duplicate owner targets and invalid IDs, uses the exact saved remaining health with a 10 HP cap, and publishes the candidate binding only after successful entity registration. The target uses the ordinary Mossling definition for attack ratings, cadence, visual type and reward table, with no authored spawn association, respawn, autonomous aggression or wandering. A private target cannot restore health to full, and its aggression target setter refuses foreign peers. Removal unbinds its owner after removing the target; World must cancel pending actions before invoking this seam. Normal Monster creation is unchanged.

This is **not** live spawning or authorization: no World caller invokes the factory yet. World must select a valid reachable tile, retire private targets before owner removal/skip/death or ordinary-kill advancement, authorize both endpoints at admission AND completion before RNG/damage, commit actual damage/XP, process one reward and advance the checkpoint before save. The raw entity collection is not a visibility filter; future multiplayer replication must omit foreign private targets. The reward table is retained for later authoritative delivery, not a claim of reward isolation. The new manager tests cover rejected owners, duplicate registration, distinct owners, health restoration refusal, foreign aggression, retirement/rebinding, shared monster behavior and lookup integrity. CMake already includes EntityManagerLookupTests and NpcDefinitionDatabase in the core target. Native GitHub checkout failed DNS; no C++ compilation or test execution claimed for this increment.

Reviewed master 756d207d, #50 roadmap order 3, all 13 open PRs and issues #52/#53. The five code/test paths do not overlap any of the 11 sibling PR diffs (excluding stacked base #50, also checked); #59 shared persistence and #60 World changes remain coordinated integration dependencies. Burger's #51 is unchanged. #61 pins are deliberately not refreshed until the World path is coherent. C1/GAME-004/R4 remain open.


### 15 December — private combat authorization (inactive encounter)

C1 now uses a single read-only authorization policy based on authoritative Player and Monster objects. It validates owner identity, live endpoints, SAFE_COMBAT checkpoint, exact session binding and matching remaining/max HP in both attack directions. Shared combat keeps the existing rules. The check runs at World queue admission before cancellation, World melee start/completion/repeat validation before RNG, monster retaliation before movement cancellation, and engagement insertion/evaluation; stale queued engagements are erased. The factory remains inactive: do not expose it before committed damage, rewards, tutorial advancement and retirement are integrated. Applying private damage without recording the same committed HP in the owner would correctly block subsequent attacks, but is not a playable implementation.

Regression fixtures added to EntityManagerLookupTests cover bound peers, foreign peers, absent peer, private-to-private, dead owner, stale checkpoint/queued engagement, HP mismatch and ordinary combat. Not compiled or run in the native project: git ls-remote still fails DNS resolution. Static edit validation confirmed all four World.cpp anchor replacements apply uniquely to both this branch and pinned #60 (97aeb31851f84d48248053eedc2d22ce31cad49d); this is not a merged build or proof of conflict-free git merging. No sibling branch altered. Reference: [OWASP Authorization Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Authorization_Cheat_Sheet.html), validate permission on each protected request.

Next: commit owner HP alongside damage before XP/feedback, resolve shared-kill/skip cleanup and reward ordering, then enable deterministic safe spawning. Check combined #59/#60, refresh #61 and run full production fixtures. C1/#53 remains open; no roadmap status advanced.

Isolated post-publication check: the exact new authorization header (Git blob `f36f1dc5251a17e684fdd9d9b1f3f9c1d58bb503`) compiled with GCC C++20, -Wall -Wextra -Werror and UBSan. 126,727 assertions passed: both directions over 63,360 combinations of checkpoint, owner ID, target ID, owner tag, bound owner/target, current and remaining HP, max HP and owner liveness, plus seven ordinary/private/null/type controls. Player, Monster and encounter types were stand-ins mirroring the production interface and CanAttack predicate; this verifies the authorization header in isolation, not actual entity integration, movement, RNG or the full runtime. CMake source/target inspection confirms MeleeEngagementSystem and EntityManagerLookupTests are included in the existing headless build. Production tests remain unexecuted.


### 16 December — committed damage, kill credit and end-of-tick retirement (inactive factory)

- In the existing completed-melee path, recheck private ownership before RNG, select minimum-one only for owner-to-practice-target attacks, prepare a value-copy of the persisted budget using the concrete HealthPool clamp, apply damage, and publish the budget only when the observed damage and HP match. Feedback and XP run after the commit; ordinary attacks and retaliation keep STANDARD.
- Private death attribution requires the exact owner/target binding, SAFE_COMBAT, zero committed health and zero target health. Unattributed deaths cannot enter the existing player loot or tutorial-kill path. The normal first-death deduplication and reward table/roll/inventory transaction remain in place (full bags still record NO_SPACE, not an additional reward).
- Keep targets registered through reward handling and tutorial advancement, then retire invalid private targets from a collected ID list before tick return and publish cancellations. Retirement clears the binding without replenishing damage; death, skip, or ordinary-kill completion cannot keep a stale target active. A damage invariant mismatch suppresses XP and retires the invalid target, retaining only previously committed budget. No automatic spawn call was added; the factory remains inactive.
- Coordination: inspected master and #50 roadmap section 16, #52/#53, open PRs #50/#51/#54–#64; #51 remains a proposal, unchanged. Four new exact World edit contexts also apply once to #60 at 97aeb31851f84d48248053eedc2d22ce31cad49d. That is a static context check, not combined build/merge proof. Native git ls-remote failed DNS again. Regression fixtures cover defeat before/after commit, owner/target/cap/step mismatches and retirement; production tests not run. Source-only increment: C1 remains open, no milestone advanced.
- Next: automatic spawn placement/visibility, owner removal lifecycle and integrated same-tick/reload tests, including private vs shared damage, all styles, full bag, dead/skip and rewards, then refresh #61. No new save version, reward table, art, CI or live service changes.

#### Isolated verification — 16 December

Implementation: [c522724a](https://github.com/Adzffs/GameEngine/commit/c522724a1590cd3222b8325c356499586a14f462). Four source/test/documentation paths read back from GitHub. Master remained 756d207d2715360289841c0b59c1b92e35f62670; the current master tip is the 23 November shoulder-coverage correction, not the playable #50 candidate. The #51 head remains edb6d83c19c284bff6c7472bfdc4bc41e823e147.

Isolated GCC 14.2/C++20 run with `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -O1`: **120,969 assertions passed**. The fixture linked the actual HealthPool implementation and included the actual TutorialState and IntroductoryEncounterState headers (no substitute types for these four source files). Git blob hashes matched exactly:

| Source | Git blob |
| --- | --- |
| IntroductoryEncounterState.h | 8557dae45bfbedd9ec84c7fc0f64872781302937 |
| TutorialState.h | 06006b32658a9b249cf4638686178470a59bde12 |
| HealthPool.h | 031f752577041e59be94c5492c833524734a1f10 |
| HealthPool.cpp | 65e88cd6d602196dc95649e7965e1fd15471ca40 |

The standalone harness reproduced the prepare/apply/publish ordering for 430 clamp cases (HP 1–10; rolls −10 through 30 plus INT_MIN/INT_MAX), checked the defeat gate across three owner IDs, three target IDs, four observed HP values, three max-HP values and two steps, and exercised all 512 interrupted damage partitions with actual HealthPool damage, unbinding, value-state restoration, tutorial receipt and checkpoint ordering. The harness is not a compiled World test: actual RNG, action queue, skills, inventory/reward transactions, death events, renderer visibility, file store and native gameplay were not executed. Existing regression fixture changes are not compiled in their production target. The test used a temporary local harness rather than introducing a second permanent test framework.

References: [OWASP transaction authorization, sections 2.1 and 2.8](https://cheatsheetseries.owasp.org/cheatsheets/Transaction_Authorization_Cheat_Sheet.html) supports the final server-side validation gate; [std::clamp](https://en.cppreference.com/w/cpp/algorithm/clamp) requires ordered bounds, satisfied by the prior positive-health owner/target validation. The exact concrete HealthPool contract supplies the matching cap. Retire IDs only after vector iteration and keep the death/combat event receipts until the tick ends. The extra retirement scan is linear in entity count; before multiplayer scale-up use an authoritative active-encounter index rather than expanding full-world scans. Full compile and combined acceptance still required; no C1 milestone closure.


### 16 December — bounded authored-area placement (solo candidate)

The end-of-tick tutorial pass now invokes the existing private factory only for one living player in SAFE_COMBAT, after retiring stale targets. Use the actual passive Mossling spawn definition (including imported maps), not a fixed world coordinate. Entering a six-tile Chebyshev radius permits a deterministic cardinal breadth-first search of at most twelve steps. Candidate tiles lie within three tiles of the authored anchor, are at least two cardinal steps from the owner, exclude the authored respawn cell, all current entities and buildings, and must be walkable. Cardinal traversal establishes a real path without accepting the pathfinder's partial-route fallback or diagonal corner cutting. Existing ordinary Mosslings, rewards, map data and shared combat remain unchanged. No tile or missing/blocked anchor means no spawn; ordinary combat remains available. One existing practice target blocks another; retirement does not reset persisted HP.

Solo-only is a deliberate temporary scope restriction: the raw world collection is not viewer-filtered. When a second actor is present, the next tutorial pass retires the practice target and prevents re-creation. This is not a multiplayer visibility security boundary (between ticks/raw collection access remains possible). Future replication must filter by viewer, and explicit target naming/guidance and owner-removal cleanup must still be implemented. Existing prepared replays may select the ordinary target instead; update them to explicitly exercise the private path. Radius values are unmeasured design defaults, not playtested balance.

Evidence: isolated GCC C++20, warnings-as-errors and UBSan run on the placement header (Git blob expected e903b1bf2c229484981f803be2b1f9eda3af0c29): 140,163 assertions covering all 65,536 walkability masks on a 4x4 grid, independent distance relaxation, deterministic output, candidate eligibility, absent placement, activation distance and INT_MAX boundary. No production Map or World linked. Added focused existing StarterTutorialCheckpointTests fixtures for deterministic placement, unavailable/unreachable tiles, activation, duplicate ticks and solo-to-multi retirement. These new production fixtures are unexecuted: native checkout again failed GitHub DNS.

Coordination: master 756d207d, both roadmap section 16 versions, all 13 open PRs, #52/#53 reviewed. #51 (Burger) is untouched. Only #60 shares World.cpp among independent sibling contributions; #50 is the stacked base. Combined #59/#60/#56 build and #61 pin refresh still pending. Do not infer conflict-free integration from this review. C1, GAME-004 and River Crossing acceptance remain open; no roadmap status advanced. No new save version, CI, deployment or asset change.


### 16 December — explicit C1 authoritative journey target

The prepared fresh-character journey previously selected the first NPC with the passive Mossling type, which could silently exercise the ordinary 20-HP creature instead of C1. The replay now locates the authored shared habitat (excluding private entities), approaches it via a normal MoveCommand if needed, and waits at most 2,000 ticks for the World to create exactly one living owner-scoped practice Mossling. No fallback to the ordinary creature, no direct spawn, no injected health/XP. The fresh target must start at 10/10 HP. The replay rejects unrelated outgoing damage, requires exactly ten committed outgoing damage, LOOT_AND_BANK and retirement at defeat, and publishes first_combat_target in its report. The CLI regression asserts that identity and exact damage; zero incoming damage is allowed because a quick kill need not receive retaliation. Existing food/recovery and loot/bank checks are retained. Archived journey timings/results remain untouched.

Coordination: based on d47cb04a00e5766a9b177387e822fa6ebc77d497, after reviewing master 756d207d2715360289841c0b59c1b92e35f62670, both roadmap versions, all 13 open PR titles and changed paths, and #52/#53. No sibling changes touch the replay or CLI test; #50 is the existing base and contains this evidence document. #51 remains proposed lore, untouched. Native git ls-remote failed DNS resolution; production replay and CLI tests are not executed. This increment is a regression-gate source change, not proof that the new encounter works. #53 remains open; next verify candidate on both routes, add player-facing practice identification and coordinate #55/#60/#61 before acceptance. Roadmap status unchanged.


### 16 December — C1 practice target presentation

- Distinguish the owned lesson creature as `Practice Mossling` in the existing hover/context and combat panel, with a contrasting `P` marker on its body. Preserve existing hitboxes, sprites, ordinary monster names and attack commands. The label is derived from session ownership, not a new NPC or asset ID.
- The starter destination prefers the living owned practice creature over nearer ordinary Mosslings, excludes foreign lesson targets, and retains ordinary Mossling guidance before a practice target is available. Ordinary kills still satisfy the existing checkpoint; no gameplay, reward or map rules changed. The practice panel omits the redundant passive label to leave room for incoming-attack feedback.
- Reference: [W3C WCAG 2.2 SC 1.4.1](https://www.w3.org/TR/WCAG22/#use-of-color) for the design principle of conveying meaning without relying on hue alone; this is not a claim of game accessibility conformance.
- Verification: all nine Graphics.cpp replacements apply uniquely to pinned #54 (`ce8d3743`); the guidance replacement applies uniquely to pinned #55 (`0c2c0c2`). Added an existing MonsterGraphicsTests fixture using the World-created practice target. Native checkout attempted again and failed to resolve github.com; C++ compilation, SDL rendering, HUD clipping/contrast at different scales, hover regression and combined gameplay are unverified. No milestone advanced. Next: verify owner removal/cleanup, merge sibling patches into #61 candidate and run both routes, including normal Mossling fallback; keep multiplayer viewer filtering a separate gate.


### 16 December — immediate practice retirement on owner removal

The existing tutorial pass cleaned up private targets only at its end; direct `World::RemoveEntity` did not use that cancellation path. A departing owner could therefore leave an orphan target until the next tick, and an explicitly removed target could leave a queued attack/presentation. Move the private-target cleanup into the authoritative removal seam. Collect owned target IDs before mutating the entity collection, retire those targets while the owner is still registered, and cancel both attack directions and stale presentations. Cancel the owner's pending approach only if it targets the retiring practice creature. Preserve committed combat/death receipts, the saved remaining health and normal shared-monster removal semantics. Do not implement multiplayer visibility or claim disconnect/reconnect support: this is a local World entity-removal contract.

Regression source in StarterTutorialCheckpointTests covers immediate direct retirement, two pending attack actions, preserved seven-HP budget, replacement identity/HP, synchronous owner retirement, unaffected shared monster and repeat removal. The fixture seeds matching partial HP and encounter state rather than measuring combat XP; full gameplay acceptance is still outstanding. Reviewed master 756d207d2715360289841c0b59c1b92e35f62670, both roadmap work orders, all thirteen open PRs and two open issues. Burger's #51 remains separate proposed lore. #60 shares World.cpp; its pinned removal insertion context is unchanged and unique, but the combined stack must still be built. Native git ls-remote failed DNS resolution; new production tests not compiled or executed. No changes to persistence format, rewards, CI, assets or roadmap status. Next refresh #61 from current heads using a genuine three-way merge or verified nonoverlapping patches, then run both starter routes, persistence and removal regressions. Keep #53/#52 open.


### 16 December — production partial-encounter persistence regression

The existing codec tests reconstruct the value-only budget and the removal fixture rebinds within one World. Neither exercises a live private creature across the actual World save/file-store/load boundary. Extend WorldPlayerPersistenceTests with a one-HP remaining fixture: seed a consistent nine-damage commit (no combat RNG or XP claim), save while the original binding is live, load into a different owner identity, compare canonical bytes, then let the normal World update create a one-HP replacement. Verify the restored binding, unaffected unrelated monster and no idle-tick duplication. No new save format or runtime rule. This is deliberately the near-defeat boundary rather than a fresh ten-HP case.

Review basis: master 756d207d, #50 aad4cfaa, #56 c96ceaf, combined runtime e2f0cf8, #61 d447b0f. Both roadmap orders, thirteen open PRs and #52/#53 inspected; #51 remains separate proposed lore. No independent sibling changes to either edited file; #50 is the stacked baseline. The two edited preimages match the combined snapshot. Native git ls-remote still fails DNS, so this production fixture is not compiled or executed. Do not claim the save/reload gate passes; C1, QA-002 and River Crossing acceptance remain open. Refresh the combined pin and run the production suite before merge.

## 29 December — preparation cost versus first-fight benefit

Part of [C1 #53](https://github.com/Adzffs/GameEngine/issues/53), GAME-004 and the [vertical slice #52](https://github.com/Adzffs/GameEngine/issues/52). Review pin `3848b2554f8b3d865deb7030ade03835356b9abd`; master `756d207d2715360289841c0b59c1b92e35f62670`. The archived CSV blob `1c89b074834a1781fda5597aeaed2c60523af6b6` is unchanged. The existing analyser now reports median/P90 start-to-bank time, maximum damage taken and matched preparation comparisons for all six variants. Match short/prepared by combat seed within the same HP/rule variant and compute differences before taking the median, following the descriptive paired-observation principle in the [NIST handbook](https://www.itl.nist.gov/div898/handbook/prc/section3/prc311.htm). No inferential test or human-population claim.

| Archived variant | Short start-to-bank median / P90 (s) | Prepared median / P90 (s) | Median paired extra seconds | Median paired damage saved | Prepared less / same / more damage |
|---|---:|---:|---:|---:|---:|
| 20 HP current | 313.8 / 337.8 | 453.6 / 493.2 | 143.4 | 5 | 43 / 4 / 3 |
| 10 HP minimum-one | 215.4 / 227.4 | 354.0 / 361.2 | 138.6 | 1 | 40 / 7 / 3 |

Both variants have 50 matched seeds; prepared is slower in every pair for these two variants. Maximum observed incoming damage drops from 19 to 12 for preparation under control and from 7 to 5 under the candidate. The candidate median paired extra time is over two minutes for one point of median paired damage saved. Preparation includes shield, food, extra materials, quest progress and bank/travel; it is not a shield-only comparison. These are simulated route-start-to-bank intervals, not full-session human time, repeated combat, the current practice-target replay, or the Warden preparation experiment.

Design decision: preserve the shorter route as a valid option and avoid making shield or healing mandatory solely for this first-fight lesson. Preparation may deliver separate benefits later; verify those in the existing earned Warden comparison (#80), not by extrapolating these old fights. The next C1 acceptance must use the current private-target implementation and both routes, all styles, saved XP/loot and repeat ordinary enemies; measure real preparation/first-attack/kill/bank checkpoints separately. Do not change live HP, prices, drop rates, quests or tutorial rules on archived evidence alone.

Verification: executed the exact updated analyser core and its self-test in an isolated JavaScript engine against all 600 archived rows; existing summary, CRLF parity, eight rejection fixtures and new six-variant paired totals/reference checks passed. Native Git checkout still failed DNS; Node CLI, C++ build and current gameplay were not executed. Reviewed both roadmap/backlog versions, 29 open PR file inventories, both open issues and Burger's #51 recent commits. #56 is the existing C1 contribution already included in the review history; extend its audit on #74 rather than create a competing branch. No gate closed; ENG-002, QA-002, GAME-004/005 remain in progress, GAME-006 and REL-002 acceptance remain pending. #51 proposed lore remains untouched.
