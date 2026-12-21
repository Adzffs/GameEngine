# Continuous earned Cinder Warden diagnostic

21 December 2026 · GAME-004/005/007, QA-002, #52. Source candidate only. The [baseline replay](README.md) ends with Heart active at zero and stays unchanged; the [disconnected Warden probe](https://github.com/Adzffs/GameEngine/blob/548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce/tests/StoryOpeningReplayProbe.cpp) exercises combat and both rewards across reloaded worlds. Neither proves completion with the original fresh actor and uninterrupted world/RNG. This opt-in wrapper composes the existing two fixtures instead of modifying production code.

## Run

Follow the baseline README's exact CORE, TREE and PROBE pins, clean checkout, scratch directory setup and first patch application. Before compiling, copy this directory's continuous-warden.cpp into WORK alongside continuous-story.cpp and pinned-story.cpp. Apply the second patch only to the already patched scratch starter:

```bash
cp "$TOOL/continuous-warden.cpp" "$WORK/continuous-warden.cpp"
(cd "$WORK" && git apply --no-index --check "$TOOL/warden-endpoint.patch" &&
  git apply --no-index "$TOOL/warden-endpoint.patch")
```

Use the baseline configure/build commands. Substitute continuous-warden.cpp for continuous-story.cpp in the compiler command (the wrapper includes the latter; do not compile both separately). Use a new private evidence directory for each experiment. Run the two baseline routes twice each, retaining complete logs and exit files; prefix each executable invocation with timeout 600s to make the wall-time limit explicit. Retain timeouts and failures as evidence, never retry silently or change the stock baseline. Do not use check_receipt.py on Warden output: it is intentionally the eight-stage Heart-acceptance contract.

## Evidence required

- Same live actor, normal non-skipped tutorial, all eight original markers through Heart acceptance, then warden_prepared, warden_defeated and heart_claimed with the same world/replay tick offset and strictly increasing ticks.
- Earned funds only: at most 10 copper per visit, bounded by held copper plus live free slots and remaining funding. Target 32 total tonics (stock disconnected probe default), aggressive style (explicit command). Report trips, preparation time, purchased tonics, combat damage, minimum HP, food use and the single credited Warden kill. This is a new diagnostic policy, not a matched-budget balance result or a player recommendation.
- Torren journey claims Mara's 75 coins; Nessa journey claims Brann's two steel bars. Validate exact deltas and rejection of duplicate claim on the live actor. The disconnected matrix remains necessary for other reward combinations and alternate-contact rejection after reload.
- Endpoint check uses the existing RoundTrip canonical bytes, owned-items and no-fallback checks, plus completed Heart/1, Fangs/3, unchanged health and equipped sword/shield. Require post_clock_warden_reload_pass=1 and exit zero in each attempt. Compare stage and outcome records across same-route repeats. The earlier post_clock_reload_pass marker must not appear. Do not treat an empty stdout JSON or individual marker as acceptance.

## Status and decisions

Base review candidate 64780c14 (full Linux receipt [reported on #74](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162)); the actual runtime for this diagnostic is the historical baseline pin, not a fresh consolidated build. Both roadmaps, backlog, 25 open PR summaries, two issues, #59/#72/#74/#77/#78 evidence and #51 proposed lore reviewed. The [matched Nessa experiment](https://github.com/Adzffs/GameEngine/pull/77#issuecomment-7916246658) found no trip reduction for bigger Fangs batches; keep the original Fangs source unchanged. Warden funding has a separate policy so failure due to insufficient bag space is explicit rather than silently banking, discarding, or injecting items. No production balance, quest, map, save, CI or lore changes. Windows clean extraction/recovery remains the first release gate; #78 owns package work.

Verification in this worker: native git ls-remote failed DNS; exact historical starter blob 86e966616fd970970165937ea52998291b806b0e read through GitHub, all five original patch hunks applied with exact context and counts in an in-memory source check; second patch has three targeted line replacements only. No C++ compilation, native Warden execution, actual reward outcome, human pacing or full documentation checker claimed. Next run the four fresh native attempts; if capacity, combat, reward, or tick bounds fail, retain the failing stage and diagnose without altering the baseline. Do not close #52 or release gates on source inspection.
