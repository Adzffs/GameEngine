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
