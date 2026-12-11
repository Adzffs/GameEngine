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

[Next chapter · Interface, art and navigation](interface-and-world.md)
