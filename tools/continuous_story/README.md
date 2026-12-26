# Continuous earned starter-to-story replay (Linux review only)

Milestone [#52](https://github.com/Adzffs/GameEngine/issues/52), GAME-004 / GAME-005 / GAME-007 / QA-002. This directory preserves the two exact scratch inputs published by the contributor in the [20 December native evidence](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7883762502), rather than changing the ordinary starter executable or copying the full runtime. The continuation includes the pinned existing story probe and uses the same actor, world and clock throughout the normal tutorial, Tracks, Shield or Shelter, Fangs and Heart acceptance. It checks earned rewards, equipment, purchases, quest state and a **post-clock** save/reload. The patch deliberately replaces the short-route report in a private copy only; it must never be applied to the real source checkout or used in place of the existing starter or #70 story suites.

## Exact reproduction

Requirements: Linux, Bash, Git, CMake, Python 3.9+, C++20 compiler and zlib development files. Use a clean detached checkout of the runtime commit below, with the historical probe commit available in its Git object database. Use a separate checkout of this review tooling directory. Set SOURCE and TOOL to their absolute paths before running. The output directory and build are newly created outside the source checkout. This does not change any branch, runtime, map, player save or CI.

```bash
set -euo pipefail
CORE=d4072b822878dde4d821a2cd5544a793324289b9
TREE=232748e995dd7af16bc1e6cc04f4910adf54329b
PROBE=548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce
test "$(git --no-replace-objects -C "$SOURCE" rev-parse HEAD)" = "$CORE"
test "$(git --no-replace-objects -C "$SOURCE" rev-parse 'HEAD^{tree}')" = "$TREE"
test -z "$(git -C "$SOURCE" status --porcelain --untracked-files=all --ignored)"
test -z "$(git -C "$SOURCE" replace --list)"
test ! -e "$(git -C "$SOURCE" rev-parse --path-format=absolute --git-path info/grafts)"
# Check for assume-unchanged, skip-worktree and other nonstandard index flags.
git -C "$SOURCE" ls-files -v | awk 'substr($0,1,2)!="H " {bad=1} END {exit bad}'

WORK=$(mktemp -d /tmp/embervale-continuous.XXXXXXXX)
printf 'Evidence directory: %s\n' "$WORK"
mkdir -p "$WORK/src/Tools"
cp "$SOURCE/src/Tools/StarterJourneyReplay.cpp" "$WORK/src/Tools/StarterJourneyReplay.cpp"
test "$(git hash-object --no-filters "$WORK/src/Tools/StarterJourneyReplay.cpp")" = 86e966616fd970970165937ea52998291b806b0e
git --no-replace-objects -C "$SOURCE" show "$PROBE:tests/StoryOpeningReplayProbe.cpp" > "$WORK/pinned-story.cpp"
test "$(git hash-object --no-filters "$WORK/pinned-story.cpp")" = ac4094d5c00decc5fcac0b96159f7bec7b576355
cp "$TOOL/continuous-story.cpp" "$WORK/continuous-story.cpp"
(cd "$WORK" && git apply --no-index --check "$TOOL/starter-reload.patch" &&
  git apply --no-index "$TOOL/starter-reload.patch")
cmake -S "$SOURCE" -B "$WORK/build" -DCMAKE_BUILD_TYPE=Release \
  -DGAMEENGINE_BUILD_CLIENT=OFF -DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF \
  -DBUILD_TESTING=OFF 2>&1 | tee "$WORK/configure.log"
cmake --build "$WORK/build" --target GameEngineCore --parallel 2 2>&1 | tee "$WORK/build.log"
c++ -O1 -std=c++20 -I"$SOURCE/src" -I"$SOURCE/src/Tools" \
  "$SOURCE/src/Tools/EconomyReportMain.cpp" "$WORK/src/Tools/StarterJourneyReplay.cpp" \
  "$WORK/continuous-story.cpp" "$WORK/build/libGameEngineCore.a" -lz \
  -o "$WORK/continuous" 2>&1 | tee "$WORK/compile.log"
# Run each route separately, retain failures, and repeat for deterministic comparisons.
cd "$WORK"
status=0
for attempt in 1 2; do
  for route in Torren Nessa; do
    rc=0
    if [ "$route" = Nessa ]; then
      env EMBERVALE_NESSA=1 ./continuous --replay-starter-short-journey \
        --world "$SOURCE/content/worlds/river-crossing.blockout.json" > "$route-$attempt.log" 2>&1 || rc=$?
    else
      env -u EMBERVALE_NESSA ./continuous --replay-starter-short-journey \
        --world "$SOURCE/content/worlds/river-crossing.blockout.json" > "$route-$attempt.log" 2>&1 || rc=$?
    fi
    printf '%s\n' "$rc" > "$route-$attempt.exit"
    if [ "$rc" -ne 0 ]; then status=1; fi
    grep -E '^(continuous_route=|[a-z_]+_ticks=|post_clock_reload_pass=)' "$route-$attempt.log" || status=1
  done
done
python3 "$TOOL/check_receipt.py" "$WORK" > "$WORK/continuous-receipt.json" || status=1
test "$status" -eq 0
```

Inspect the complete logs, not merely the grep output or the scratch executable's intentionally empty JSON object. Require a single matching route marker, all eight ordered stage markers, one successful post-clock reload marker, exit zero, and repeatable timings for each route. Check the world-clock invariant and keep failed logs. The checker validates the four local logs and exit files, emits JSON on success, and does not attest to log provenance or execute the game. Release build is a proposed reproduction configuration (the contributor's report does not state its build type). Existing normal starter, #70 story-only and full SDL checks remain necessary.

## Evidence and limitations

| Stage | Torren ticks | Nessa ticks |
|---|---:|---:|
| Normal tutorial complete | 646 | 646 |
| Tracks claimed | 780 | 780 |
| Shield claimed | 853 | 907 |
| Fangs accepted | 882 | 971 |
| Supplies ready | 1075 | 1647 |
| Third Ashfang kill | 2469 | 3041 |
| Heart unlocked | 2527 | 3099 |
| Heart accepted | 2594 | 3166 |

These are the contributor's reported results, not a new native run. At 600 ms/tick the endpoints are 25.94 and 31.66 nominal simulation minutes, not human elapsed playtime. On 20 December the two source snippets were extracted verbatim from the linked native report (with final newline); all five unified-diff hunks, their old/new counts and exact context positions were checked against the runtime starter blob, and the pinned probe blob was fetched. Native Git checkout still fails DNS in this worker. The committed inputs and build recipe have not yet been compiled or executed together here. The patch applies only to the exact source above and does not introduce a production CMake test. The normal tutorial regression must remain intact.

Next: run the committed fixture on the pinned Linux core, compare both routes against the earlier timings, then generalize the replay through a separately reviewed production interface that preserves the existing save/reload tests. Measure Warden preparation and completion separately. Keep the 30–60 minute design target and all #52 / Windows / human acceptance gates open. Burger's [world proposal #51](https://github.com/Adzffs/GameEngine/pull/51) remains separate and unmodified.

## 20 December — automated repeat-log checks

`check_receipt.py` validates two attempts per route, exact ordered stage markers, zero process exit, positive health, valid bag capacity, strictly increasing replay ticks, constant replay/world-clock offset and the final reload success marker. Both attempts must agree on all recorded stage fields (ticks, world tick, HP, coins and free slots); Torren and Nessa need not agree with each other or with the historical timings above. Preserve all logs and exit files, inspect non-marker output, and treat JSON as a local log-consistency check, not a trusted build or gameplay attestation. An interrupted run, missing file or failed process is not accepted. The scratch C++ and patch are unchanged.

Self-check: `python3 tools/continuous_story/check_receipt.py --self-test` and repeat with `python3 -O`. All four unittest methods passed in each mode using synthetic logs, covering wrong route, missing/duplicate/incorrect markers, invalid clock and inventory data, nonzero/timeout exit, mismatched repeats and missing evidence. Published checker blob matches the locally tested file (`6b3762a3bed99ea56b22b6856c2b796b247ab472`). Native checkout again failed DNS resolution; no actual replay was executed. This is QA-002 tooling only, not a milestone status change.

The [15:09 UTC Nessa diagnostic](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7889069914) is a separate contributor experiment: three tonics plus earned meat reached Heart at tick 2862 versus the earlier four-tonic control at 3166 (304 ticks / 3.04 nominal minutes less); all three purchased tonics were consumed. The proposed 18-ore batch exceeded the actual 11 empty slots plus two held ore; the instrumented four-tonic control timed out. A single 13-ore batch remains untested. Keep these arms separate from the deterministic four-tonic baseline here; no change to game balance, reward choices or story canon. Next: execute the committed baseline and checker on the exact core, then compare capacity-bounded funding with matched supply budgets on the continuous route and separately on the Warden replay. Full SDL, human and Windows acceptance stay open.

## 21 December — include receipt checks in consolidated Python discovery

The [native reproduction on #72](https://github.com/Adzffs/GameEngine/pull/72#issuecomment-7894364272) supersedes the earlier pending baseline replay status for the exact runtime `d4072b822878dde4d821a2cd5544a793324289b9` and tooling `e7864b412615b92fd17f7cf5235f015232ab2e2b` only: both routes repeated successfully, with four endpoint reloads. It does not establish a new consolidated runtime result.

QA-002 / GAME-005 / GAME-007: the four checker self-tests were previously outside the regular `tests/test_*.py` discovery used by the acceptance runner. [The discovery adapter](../../tests/test_continuous_story_receipt.py) loads them without copying their assertions and adds five subprocess tests for the public checker CLI. These check JSON output and both distinct route timings on synthetic inputs, paths with spaces and invocation outside the source, missing exit files, timeout exit despite complete markers, wrong route and inconsistent repeated records. A rejected receipt must return nonzero and emit no success JSON. The checker and historical replay remain unchanged.

From the repository root:

```sh
python -m unittest discover -s tests -p 'test_continuous_story_receipt.py' -v
python -O -m unittest discover -s tests -p 'test_continuous_story_receipt.py' -v
python tools/continuous_story/check_receipt.py --self-test
```

Local isolated verification (Python 3.13.5, Linux): 9/9 normal discovery, 9/9 optimized discovery, 4/4 standalone self-test. The reconstructed checker matches pinned blob `6b3762a3bed99ea56b22b6856c2b796b247ab472`; the new test file matches `36db78e73dfb8b3c311251085ea1b64a3bbc3860`. These are synthetic tests, not new gameplay or human pacing measurements. Native Git checkout again failed DNS; the complete repository Python discovery, fresh consolidated C++/SDL build and Windows package/recovery remain unexecuted here.

Decision: close the test-discovery gap rather than alter the proven replay or start a competing balance experiment. Base #74 at `a0fff34dda86994787077607931e5c961310d98e`; #75 packaging is a separate sibling. Master `756d207d`, both roadmap versions, workshop backlog, 24 open PR inventories, #52/#53 and recent #59/#61/#72/#74/#75 discussions reviewed. #51 is separate proposed lore. No milestone or release gate closed. Next run consolidated full native acceptance with the new test inventory, then Windows extraction/save recovery and the capacity-bounded supply and Warden experiments. No runtime, CI, spending, canon or deployment changes.

## 21 December — matched-budget Nessa capacity experiment (opt-in)

GAME-004/005/007, QA-002 and #52. The [earlier Nessa diagnostic](https://github.com/Adzffs/GameEngine/pull/59#issuecomment-7889069914) found that 18 ore exceeded the earned bag capacity (11 empty slots plus two held copper). Its three-tonic arm reduced simulated preparation time but exhausted every purchased tonic. Do not conflate a smaller supply budget with a faster gathering route.

This scratch-only experiment retains four tonics, three earned meat at funding entry, the original 35 coins and exactly 30 total copper sold at two coins each (95 coins before purchasing; 15 immediately after). The original control sold ten ore three times. The candidate recalculates each sale from the actual empty slots plus held nonstackable copper, capped at remaining matched ore; it never discards or banks items, injects resources, or changes prices. The first reported bag allows 13, but subsequent batch sizes are measured rather than assumed. Each sale checks both ore and coin deltas. It fails on zero capacity, invalid starting state, unexpected value or excess iterations. Each batch records capacity, sale count and gather/approach/close tick breakdowns. Fangs, Heart acceptance and endpoint save/reload remain the existing replay.

Follow the exact reproduction above, preserving the historical CORE/TREE/PROBE pins and scratch patch. Build the ordinary executable as documented; repeat Nessa twice as the matched-budget control. From the same scratch directory, repeat the identical compiler command with **only** the addition of `-DEMBERVALE_NESSA_CAPACITY_PROBE` and change the output to `"$WORK/continuous-capacity"`. Run two fresh processes (from WORK, with separate evidence names):

```bash
for attempt in 1 2; do
  rc=0
  env EMBERVALE_NESSA=1 timeout 300 ./continuous-capacity --replay-starter-short-journey \
    --world "$SOURCE/content/worlds/river-crossing.blockout.json" > "NessaCapacity-$attempt.log" 2>&1 || rc=$?
  printf '%s\n' "$rc" > "NessaCapacity-$attempt.exit"
done
```

Use the same timeout for fresh control attempts; preserve nonzero exits, partial logs and any differences. Compare the full stage records, total ore sold (30), number of sale trips, funding phase ticks, coins, health, Fangs claim, Heart at zero, and post-clock reload. Require repeatable candidate records and unchanged pre-funding milestones before drawing a conclusion. A different encounter RNG sequence or health outcome must be reported, not silently treated as a pure travel saving. Candidate logs deliberately carry `continuous_route=NessaCapacity`; the historical baseline checker must reject them as ordinary Nessa logs. Review candidate logs manually; no automatic candidate attestation is implemented. This is not a Warden completion test or a human pacing result.

Local verification: the exact new constexpr capacity function was compiled independently with GCC C++20, -Wall -Wextra -Werror; five static assertions and 31,713 exhaustive bounded input cases passed. Source comparison with the macro disabled preserves the original control apart from blank lines. Native GitHub checkout failed DNS resolution; the scratch C++ bridge, actual mining, combat, endpoint and save/reload were not executed here. No balance, production runtime, CI, world or save-format changes. Base is #74 at `64780c14a442e08aa33d1a8cc96eec7b65eb8da9`, not the historical runtime pin. Keep the corrected #74 acceptance receipt and Windows recovery gates open. #59's separate Warden probe and #51's proposed lore remain untouched. Next: run both matched arms on the historical pin, retain results and evaluate before selecting a supply route.

### Matched-budget result and decision (21 December)

[Contributor's complete four-process comparison](https://github.com/Adzffs/GameEngine/pull/77#issuecomment-7916246658) used fixture `92cf703a5120c9e55a4098ddc95c1854dcd3c720`, the historical runtime/tree/probe specified above, fresh Linux Release GCC 14.2 builds and the same 300-second timeout. All four exited zero; both logs within each arm were reported byte-identical. These are contributor-reported native results, not an independently executed run of the current consolidated branch.

| Metric | Fixed control | Capacity experiment |
|---|---:|---:|
| Copper sale batches | 10 + 10 + 10 | 13 + 13 + 4 |
| Sale visits | 3 | 3 |
| Ore newly mined | 28 | 28 |
| Purchased tonics | 4 | 4 |
| Coins after buying | 15 | 15 |
| Fangs accepted to supplies ready (ticks) | 676 | 678 |
| Third credited kill (cumulative ticks) | 3041 | 3043 |
| Heart accepted (cumulative ticks) | 3166 | 3168 |
| Endpoint save/reload | Both passed | Both passed |

At 600 ms/tick the observed difference is +1.2 nominal seconds, not a measured human session or a statistically estimated effect. Both routes retained the same 1394-tick combat phase and corresponding ending health, purse and inventory fields. Candidate gather ticks were 140 + 199 + 103 = 442; shop approaches 75 + 75 + 74 = 224; sale/close 2 + 2 + 2 = 6. These total 672 ticks, not the entire 678-tick interval; the remaining six ticks are not attributed by the reported phase counters. The control has only aggregate preparation timing, so a per-phase speedup cannot be inferred.

**Decision:** retain the original four-tonic baseline. Capacity batching removed no sale visit and showed no preparation benefit in this matched trial; preserve the opt-in fixture as a reproducible negative result, not a balance change. At observed capacity 13, 30 ore requires at least three visits (ceil(30/13)); two would require at least 15 ore per visit on average, or a different budget. Do not rerun this identical arm to seek a favourable result or recommend the earlier three-tonic arm, which exhausted purchased healing. Any future capacity or funding intervention needs a separate hypothesis, unchanged earned progression, explicit safety margins and both-route continuous Warden evidence.

The [corrected consolidated Linux acceptance](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162) separately reports `commands_passed` for `64780c14a442e08aa33d1a8cc96eec7b65eb8da9`: 142/142 SDL, 181/181 Python, 57 required names and documentation. It does not include this historical experiment or Windows acceptance. Prioritize the Windows clean extraction and owned-save recovery gate and the continuous earned Warden journey before further balance changes. QA-002/REL-002/GAME-004/005/007 and #52 remain open. No runtime, test source, map, canon, CI or release changes in this evidence-only follow-up.
