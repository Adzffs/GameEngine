# Continuous earned Cinder Warden diagnostic

21 December 2026 · GAME-004/005/007, QA-002, #52. Source candidate only. The [baseline replay](README.md) ends with Heart active at zero and stays unchanged; the [disconnected Warden probe](https://github.com/Adzffs/GameEngine/blob/548ba4cfe5c1bd1dc47f5260ca0f4d7b7beab0ce/tests/StoryOpeningReplayProbe.cpp) exercises combat and both rewards across reloaded worlds. Neither proves completion with the original fresh actor and uninterrupted world/RNG. This opt-in wrapper composes the existing two fixtures instead of modifying production code.

## Run

Follow the baseline README's exact CORE, TREE and PROBE pins, clean checkout, scratch directory setup and first patch application. Before compiling, copy this directory's continuous-warden.cpp into WORK alongside continuous-story.cpp and pinned-story.cpp. Apply the second patch only in WORK: it adjusts the already patched scratch starter endpoint and the verified scratch copy of pinned-story.cpp (Warden diagnostic output only):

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

## 21 December — Warden-specific repeat receipt

After all four attempts finish, use the new checker from any working directory:

```sh
python3 "$TOOL/check_warden_receipt.py" "$WORK" > "$WORK/warden-receipt.json"
```

The checker consumes Torren-1/2 and Nessa-1/2 .log and .exit files, requires 11 ordered stage records on each run, zero exit, constant replay/world offset, live health and legal bag capacity, and rejects failure/old reload markers, missing or duplicate evidence. Preparation and fight durations must agree with stage tick deltas, sales and purchased tonics must stay within the diagnostic bounds, player damage and minimum health must be positive, exactly one Warden kill must be recorded, and the named reward contact must match the route. The two repetitions of each route must agree on all recorded stages and metrics. It outputs no success JSON on rejection. Preserve complete raw output; this is a local consistency check, not independent proof of runtime provenance, reward deltas, a playable build or human pacing. The existing Heart-only checker remains untouched.

Normal test discovery:
```sh
python -B -m unittest discover -s tests -p 'test_warden_receipt.py' -v
python -B -O -m unittest discover -s tests -p 'test_warden_receipt.py' -v
```

Independent local synthetic tests: 3/3 in each mode, including a valid four-log CLI fixture, 12 malformed-marker/metric variants plus timeout status, inconsistent repeated food use, and missing log. The exact tested checker and test blobs are `3443a969c0a169c8f015383a8968c27e049e1e93` and `81ab879e88f4d9e8c8d8424d268b9c06d837bcf4`; both matched GitHub readback. Verified marker order and field spelling against the committed wrapper, baseline continuation, historical FightWarden helper and endpoint patch. This does not exercise native output, so validate the contract against the first actual replay before promoting the diagnostic.

Coordination: master remains `756d207d2715360289841c0b59c1b92e35f62670`; reviewed both roadmap/backlog versions, 26 open PR summaries, issues #52/#53, #74 corrected Linux receipt, #77 matched-budget result, #78 and #79 status and #51 proposed lore. #79 is now mergeable as of initial review, with no native receipt yet. Extend the existing diagnostic PR instead of opening another branch. A fresh local git ls-remote still failed DNS; no native or complete repository Python suite, Windows, human playtest, CI or production changes. GAME-004/005/007 and QA-002 remain in progress, REL-002 remains planned. Next: compile and run the four native attempts, compare the receipts and use actual preparation and combat cost to decide whether balance tuning is needed. No spending, release or canon decision.


## 21 December — native observation and quiet-stream correction

The [contributor's native report](https://github.com/Adzffs/GameEngine/pull/79#issuecomment-7926272575) ran tooling `08cef45e7f2b41ba0bbdf9d17000cd7363692e20` on the historical CORE/TREE/PROBE pins above. All four stock attempts completed and reloaded, but the unchanged checker rejected them because StarterReplay's QuietRuntime diverts stdout, including FightWarden's metrics. Four additional observation-control runs removed that stdout diversion in a scratch main; all passed the unchanged checker and matched the stock checkpoint fields. Preserve the original failed receipt; do not call it a stock acceptance pass.

| Measurement | Torren | Nessa |
|---|---:|---:|
| Heart accepted (ticks) | 2594 | 3166 |
| Earned supply preparation (ticks) | 7248 | 7014 |
| Copper sale visits / tonics purchased | 32 / 32 | 31 / 32 |
| Fight incl. approach (ticks) | 1368 | 1368 |
| Damage taken / dealt | 269 / 140 | 269 / 140 |
| Minimum HP / food uses | 58 / 29 | 73 / 28 |
| Heart claimed (ticks) | 11296 | 11587 |
| Total nominal simulation minutes at 600 ms/tick | 112.96 | 115.87 |

This is one fixed conservative policy and seed; ~70–72 minutes of nominal preparation dominates the route. Do not equate it with human elapsed time or minimum required supplies. The observation traces reported three steel bars and 24 coins from boss loot separately from the quest reward; full-bag and alternate loot remain untested. No production reward or balance change.

Correction: [aeacee09](https://github.com/Adzffs/GameEngine/commit/aeacee093860758ac9a0cc8febf422b4792800b5) extends the existing Warden-only endpoint patch with two exact hunks for pinned-story.cpp. Only three stream expressions change from stdout to stderr, preserving all six fight metrics and the failure marker while leaving QuietRuntime enabled. The historical probe, base replay, checker and ordinary stdout contract remain unchanged. The Run instructions above already apply this patch in the private scratch directory, after checking the original probe blob.

Verification by this worker: both new preimage hunks and line counts matched the fetched historical blob ac4094d5c00decc5fcac0b96159f7bec7b576355 exactly; the patch applied with git apply --no-index to an isolated reconstructed excerpt. A C++20 harness compiled the patched reporting statements with stdout diverted: success produced five fight values plus kill on stderr, the simulated failure produced the failure marker and five partial values without a kill, and both retained clean stdout JSON. These are isolated output checks, not a compiled full FightWarden function or native game acceptance. Published patch readback matched exactly. Native Git checkout again failed DNS.

Coordination: master 756d207d, both roadmap versions, consolidated backlog, 26 open PR summaries, #52/#53, #74 native receipt, #79 native report and #51 proposed lore reviewed. #74 and #78 remain separate. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Next: rerun all four attempts using the corrected patch with stock QuietRuntime, compare both routes to the observation control and only then design a lower-cost supply experiment. Windows extraction/recovery remains first release gate. No canon, CI, deployment or spending changes.


## 21 December — controlled supply-budget experiment

GAME-004 / GAME-005 / GAME-007 / QA-002, issue #52. The 32-tonic policy spent 7248/7014 ticks on preparation alone. Preserve the historical control and investigate preparation rather than prematurely change boss stats, prices or rewards. The opt-in scratch wrapper now accepts a compile-time target (default 32, integer 0–32 inclusive). Add `-DEMBERVALE_WARDEN_TARGET_TONICS=28` to the existing C++ compiler invocation for a separate arm; use 24 for a second arm. This is a minimum desired inventory target before combat, not a forced inventory cap: existing supplies are not discarded. Funding still uses earned copper sales; all other commands, historical runtime/probe pins, combat helper, seeds and save checks are unchanged. These are proposed diagnostic arms, not recommended loadouts.

First rerun the corrected tagged 32 control twice per route. Then test 28, followed by 24 if appropriate. Compile separately for each target, retain the build command and exact tool commit, use a separate private WORK/evidence directory for each arm, and never overwrite a failed attempt. Use the same 600-second per-process bound. For a 28 arm:

```sh
python3 "$TOOL/check_warden_receipt.py" "$WORK" --target-tonics 28 > "$WORK/warden-receipt.json"
```

The marker `continuous_warden_target_tonics` precedes preparation metrics. The receipt requires the requested target and limits purchased tonics to it; missing tags are accepted only for historical 32 control records, never lower arms. All four records must be uniformly tagged or uniformly historical. No comparison of mixed policies. Preserve failures and compare actual preparation ticks, sale visits, damage, minimum HP, food use, endpoint reload and final elapsed simulation ticks. Changing the funding route may also change combat RNG state; one seed and two deterministic repeats per route are not a general survival-rate estimate. Compare remaining supplies before making any reduction a production recommendation. Keep the target of 30–60 nominal minutes distinct from human elapsed time.

Local isolated checks: 4/4 new policy unittest methods passed in each of normal and optimized Python (including all 33 bounded targets, over-purchase rejection, mismatched/duplicate/misplaced markers, and mixed-policy CLI rejection). Exact tested checker blob 6b5d5b0fc38fa9a73a0ba3d63e70c5027f623559; exact test blob 301117123076dc1046e06689288c32fdd08fc0aa. Isolated C++20 smoke harness emitted default 32 and explicit 0/24/28/32; -1/33 failed compilation. Full C++ wrapper, historical test suite and actual experiment remain unexecuted in this worker (fresh git ls-remote failed DNS).

Coordination: master 756d207d, consolidated base 64780c14, prior #79 head 91937377, both roadmap/backlog versions, 26 open PR summaries and both issues reviewed. #74 full Linux receipt stays pinned; #78 owns Windows packaging; #77 matched Nessa budget concluded no trip savings; #51 proposed lore untouched. No production gameplay, map, canon, CI or release change. GAME-004/005/007 and QA-002 remain in progress; REL-002 and human/Windows gates remain open. Next: tagged control and lower-budget runs on native Linux, preserve negative results and use measured outcomes before balance changes.


## 22 December — isolated supply-arm runner

GAME-004/005/007 and QA-002: reduce manual evidence handling before changing balance. Compile the tagged control and experimental executables as documented above, with the exact pins and separate build commands. Instead of the manual four-attempt loop, invoke the new optional runner once per prebuilt arm, using a new directory (parent must already exist):

```sh
python3 "$TOOL/run_warden_arm.py" "$WORK/continuous" \
  "$SOURCE/content/worlds/river-crossing.blockout.json" "$WORK/evidence-32" \
  --target-tonics 32
```

Use the separately compiled 28 and 24 executables and distinct new evidence directories for those arms; compare only after the corrected 32 control passes. The runner does not compile or select a build, and does not replace the source/tree/blob checks above. It captures the exact invocation and SHA-256 of the executable and world file before execution, checks those files again at the end, explicitly sets or removes EMBERVALE_NESSA, and uses a separate working directory for each of the four fresh child processes. Each attempt retains merged stdout/stderr and an exit file, even when another attempt fails. The default cap is 600 seconds per process (bounded override 1–600); timeout is recorded as 124, launch failure as 127. Existing evidence directories are refused, not cleared. Only four consistent, successful, explicitly tagged logs can create warden-receipt.json. Historical untagged control records remain accepted by the standalone checker but not by this new runner. A successful receipt is a local consistency check, not a provenance attestation, process-tree sandbox, Windows acceptance or human pacing result. Preserve the exact compile command, source pins and complete evidence separately; hashes cannot establish build provenance or detect every transient file change. If a process or worker is externally interrupted, retain the partial directory without treating it as a complete arm.

Independent local Linux verification: exact checker blob 6b5d5b0fc38fa9a73a0ba3d63e70c5027f623559 reconstructed; four synthetic subprocess test methods passed in normal Python and four passed in optimized Python. Covered fresh directories, paths with spaces, route environment isolation, executable hash, refusal to overwrite, wrong target and untagged control, nonzero exit with all four attempts retained, and actual child timeout with partial output. Published runner blob 53c66a61c44d2bc90557974798a7afa48477c7b1 and test blob a153757caa0821666c143e3c9ff1a46b786825ed match the local tested files exactly. The new tests target POSIX and skip Windows; native game execution, full repository suite, and untested error branches (e.g. input mutation and launch failure) are not claimed as verified.

```sh
python -B -m unittest discover -s tests -p 'test_warden_arm.py' -v
python -B -O -m unittest discover -s tests -p 'test_warden_arm.py' -v
```

Coordination: default master 756d207d, consolidated base 64780c14, prior #79 head 824488c9; master and consolidated roadmaps/backlogs, 26 open PR summaries, both open issues, #74/#77/#78/#79 recent evidence and #51 proposed worldbuilding reviewed. #74 retains its contributor Linux acceptance pin; #77 did not improve matched-budget Fangs preparation; #78 owns Windows packaging. #79 was mergeable at initial review. No production, map, canon, CI, spending or release changes. Native Git checkout again failed DNS. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Next: build and execute the tagged control, then lower-budget arms, compare measured costs and remaining supplies before tuning; Windows extraction/recovery is still first release gate.


## 22 December — measure remaining healing inventory

The previous native observation control recorded total food-use actions but not the separate tonic and meat quantities remaining. A purchased budget is not the actual starting inventory or the minimum safe budget. Before the next native arms, the opt-in continuous wrapper now snapshots both item counts immediately before FightWarden and immediately after the successful kill, before the Heart quest reward. This only reads inventory and writes stderr; no new simulation commands, RNG draws or production balance changes. Failed fights retain their existing partial metrics and must still be rejected.

The checker includes these four counts under each route's `supplies` field, checks the starting tonic count covers both the selected target and purchases, and requires consistent repeat records and uniform presence across all four attempts. Historical logs without this marker remain readable (`supplies: null`); require non-null values in both routes for the new 32/28/24 comparisons. Counts describe net inventory changes, not a guaranteed decomposition of food use (do not assume no intervening loot without checking the complete trace). Compare actual remaining supplies, minimum HP, preparation ticks, fight ticks and failures before recommending a change.

Synthetic local checks: 3/3 methods passed in normal Python and 3/3 optimized, including legacy compatibility, negative/malformed/duplicate/out-of-order markers, insufficient starting supplies, differing repetitions and mixed evidence. Reconstructed baseline checker matched blob 6b5d5b0fc38fa9a73a0ba3d63e70c5027f623559; updated checker blob 55fa6c1f15ec042ff252a2e562a7ee8372658224 and test blob 83e31dd92bb8323a68763cfac4d073b3046caff3 match the published files. Reproduce: `python -B -m unittest discover -s tests -p 'test_warden_supply_inventory.py' -v` (repeat with -O). Full repository discovery and actual C++ compilation/replay are not verified here: fresh native git ls-remote again failed DNS. Rebuild each arm to obtain the new marker; do not retrofit historical results.

Coordination: master 756d207d; consolidated base 64780c14; prior #79 head dbf3104e; both roadmaps/backlogs and release gates, 26 open PR summaries, #52/#53 and latest #74/#78/#79 discussions, #51 proposed lore reviewed. No newer native arm evidence found in #79 at review. Extend the existing draft instead of duplicating it. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Windows extraction/recovery remains the first release gate, #78 owns package changes, #51 is untouched. Next: run the instrumented 32 control, then 28/24 as appropriate. No master, canon, CI, spending, deployment or release gate changes.


## 22 December — enforce instrumented arm evidence

The new inventory marker was optional in the standalone checker for historical log compatibility. The automated arm runner also accepted four explicitly tagged but entirely uninstrumented logs, allowing a stale executable to generate a success receipt with no remaining-healing measurements. Require non-null supply inventories for both routes before writing the runner receipt. Keep historical standalone checks unchanged. The regression reproduces the missing rejection on the prior runner. This is evidence-quality enforcement, not a change to the combat or supply policy.

Added three subprocess regression methods: reject missing inventory despite four successful exits; reject a persistent world-file mutation even with four successful child exits; retain all four launch-failure logs and 127 exit files without a success receipt. The valid synthetic fixture now includes the inventory marker. Normal Python: 7/7 methods passed against exact locally reconstructed checker blob 55fa6c1f15ec042ff252a2e562a7ee8372658224, updated runner blob 413ee8cbe52022d7ce3ddb841985b2cebafe02a5 and test blob 6c82d1c52fdf800fdef896a99f822cca87926bcd. Optimized Python: the focused missing-inventory regression passed; the full optimized invocation timed out in this worker and the existing one-second partial-output timeout case failed on that invocation. Do not report a complete optimized pass; rerun on a stable host. An earlier normal baseline attempt also hit the worker time limit, with the expected missing-inventory regression failure and the same partial-output test failure. Full normal rerun passed. No claim of transient mutation detection, native replay, Windows or full repository acceptance.

Coordination: master 756d207d, consolidated base 64780c14, prior #79 head 5f6d5170; reviewed both roadmap/backlog versions, consolidated release gates, 26 open PR summaries, both issues, #74/#77/#78/#79 discussions and #51 proposed lore. No newer native supply arm evidence surfaced. Git ls-remote again failed DNS, so use the owning draft instead of duplicating native work or changing balance. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Windows extraction/recovery remains first release gate. Next: run the instrumented 32 control twice per route, then 28/24 as appropriate; compare actual remaining healing, failures, and preparation cost. No master, canon, CI, deployment, spending or release changes.

## 22 December — separate timeout and partial-output regression contracts

The preceding optimized run did not finish and its one-second timeout test assumed that Python startup/import and the route print always occurred before the deadline. That is not a valid timeout guarantee: a loaded host may expire before any child output. Preserve the original failure record above. Retain real subprocess timeouts with four 124 exits, four timeout-marked logs and no success receipt; independently inject TimeoutExpired after writing known partial bytes and verify exact preservation for all four named attempts. Use explicit nonzero child exits for argument/cwd mismatches instead of assertions that disappear under Python optimization. Production runner, receipt checker, game and timeout policy are unchanged.

Verification on Linux using exact locally reconstructed source blobs: runner 413ee8cbe52022d7ce3ddb841985b2cebafe02a5, checker 55fa6c1f15ec042ff252a2e562a7ee8372658224 and revised test 444e94126db530ba84ed339b8ece45ef9aa2a8d3 ([test commit](https://github.com/Adzffs/GameEngine/commit/97dc84f46ce5add4cf8d2bed72d1aa77526c500c)). Normal: 8/8 in 27.820 s. A combined invocation hit the external worker deadline during the optimized half; a separate optimized invocation with PYTHONOPTIMIZE=1 passed 8/8 in 24.365 s, including optimized child processes. Reproduce separately: `python -B -m unittest discover -s tests -p 'test_warden_arm.py' -v` and `PYTHONOPTIMIZE=1 python -B -O -m unittest discover -s tests -p 'test_warden_arm.py' -v` on Linux. Mocked partial bytes test runner handling, not native game logging. Native git ls-remote still fails DNS; no actual C++ compilation, replay, complete repository test suite or Windows acceptance performed.

Coordination: master 756d207d, consolidated base 64780c14, prior #79 head 7cddc10f. Reviewed both roadmap/backlog/gate versions, all 26 open PR summaries, both open issues, recent master commits and #74/#78/#79 evidence; #51 remains proposed lore. No newer native instrumented arm results found. #79 was mergeable before this change. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. This closes only the identified test-design weakness, not a gameplay or release gate. Next: execute the tagged 32 control and then 28/24 as warranted on a native checkout; clean Windows installation/recovery remains first release priority. No CI, master, canon, production balancing, deployment or spending changes.


## 22 December — native supply comparison and healing conservation

[Contributor's native report](https://github.com/Adzffs/GameEngine/pull/79#issuecomment-7944150223): exact tooling 51345673 on the historical core d4072b8 / tree 232748e9 and probe 548ba4cf. All twelve fresh attempts (two per route per arm) passed the committed runner/checker and reload with stock QuietRuntime; same-route logs were byte-identical. Reported six meat at entry, none left; Torren consumed 23 tonics and six meat, Nessa 22 tonics and six meat. All six route/arm combinations took 1368 combat ticks, damage received/dealt 269/140, minimum HP 58/73 by route.

| Arm | Route | Sale visits | Prep ticks | Tonics left | Heart claimed ticks |
|---:|---|---:|---:|---:|---:|
| 32 | Torren | 32 | 7248 | 9 | 11296 |
| 32 | Nessa | 31 | 7014 | 10 | 11587 |
| 28 | Torren | 28 | 6352 | 5 | 10400 |
| 28 | Nessa | 27 | 6118 | 6 | 10691 |
| 24 | Torren | 24 | 5438 | 1 | 9486 |
| 24 | Nessa | 23 | 5209 | 2 | 9782 |

At 600 ms/tick, the 24 arm saved 18.10/18.05 nominal minutes yet still ended at 94.86/97.82 minutes. At unchanged non-prep costs, a 60-minute endpoint would allow only 1952/1427 prep ticks. Do not adopt 24 as a safe player loadout: one seed with repeated deterministic logs, only one/two spare tonics, no spare meat. Next gameplay experiment should address funding throughput (e.g. quantify ore travel, gather, transaction time and alternative earned sources at unchanged combat policy), or explicitly test a later Warden endpoint. Preserve reward, economy, quest and combat authority; do not change prices/drop rates or infer human elapsed time from ticks. No native full-bag or alternate loot proof.

The report also reproduced a checker defect: uniformly inconsistent logs could pass repeat equality. For this pinned no-healing-grant fight, enforce non-increasing counts for both healing items and sum of decreases equal to reported food uses. The older caution about net inventory still applies to other encounters or future loot changes; revise the diagnostic contract if healing grants become possible. Historical absent inventory remains accepted by the standalone checker. Correct the synthetic runner fixture to consume two items, and keep the repeat-mismatch test independently valid. New cases reject net gains even if the total matches, over/under consumption, and accept zero use, single-type use and complete depletion.

Local verification using source reconstructed from exact pinned blobs: the new inventory suite failed five subcases on the old checker, then passed 5/5 methods normal and 5/5 optimized. The normal arm-suite invocation timed out externally during the seventh method after six reported passes; separately reran the seventh (world mutation) and eighth (wrong/historical target) with both passing. No full optimized arm-suite run or full repository suite claimed. Reproduce with `python -B -m unittest discover -s tests -p 'test_warden_supply_inventory.py' -v` (repeat with -O) and the existing arm-suite command. Tested checker 2652d0b4489a7fc2e7187db0c58dc2768e5d25d1, supply test 0629dacc0b49cade65eb7978bda35929f81e0231, runner fixture 54b2421bc3d795c53dc7b11d9855ccb2028aa146. Git ls-remote failed DNS in this worker; native results above are contributor evidence, not a new native replay or revalidation of raw logs with the hardened checker. Preserve the original receipts and recheck raw evidence against the new checker before promotion.

Coordination: master 756d207d, consolidated pin 64780c14, both roadmap/backlog versions, open PR/issue listings and recent #74/#77/#78/#79 evidence reviewed. Burger's #51 remains proposed lore. GAME-004/005/007 and QA-002 remain in progress, REL-002 remains planned; #78 Windows installation/recovery is first release gate. No production gameplay, CI, canon, master, spending or release changes.


## 22 December — earned timber/shield funding candidate (review only)

Source audit at historical core d4072b8: [shop](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/src/Shop/ShopDefinitionDatabase.cpp), [recipes](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/src/Recipe/RecipeDatabase.cpp), [items](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/src/Item/ItemDatabase.cpp), [resource definitions](https://github.com/Adzffs/GameEngine/blob/d4072b822878dde4d821a2cd5544a793324289b9/src/World/Object/Resource/ResourceDatabase.cpp). Copper sells for 2; raw normal logs sell for 1; three gathered logs yield twelve planks, then two shields selling for 24 total. Purchased logs cost 30 for that chain, preserving the historical -6 buy/craft/sell margin. Coal sells for 4 but requires Mining 20; iron and higher-tier timber have no raw sale entry. A gathered-log processing route is the most useful next matched-budget experiment, not a proposed price change.

Keep #79 at its pinned baseline 081dc99d. This review child adds the opt-in compile flag `-DEMBERVALE_WARDEN_SHIELD_FUNDING` alongside `-DEMBERVALE_WARDEN_TARGET_TONICS=28` to the scratch build documented above. Without the new flag the original copper funding block is unchanged. Both policies preserve the fresh actor, earlier Fangs budget, combat style and quest/reload contract. The shield policy earns logs through normal gathering, crafts through real station commands and sells only the newly produced shield quantity. It preserves initial bag logs, planks and shields by count, keeps the equipped shield, reserves an empty slot, limits each batch to four pairs, and stops on invalid deltas or capacity. It may overshoot the coin shortfall by at most 23 coins, unlike the copper policy's at most one; report that separately. No purchase of raw materials, injected wealth, extra quest grants or production edits.

Run in a fresh private evidence directory, twice per route with the existing 600-second process bound, recording full logs and exits exactly as in the first Run section. Use `python -B "$TOOL/check_warden_receipt.py" "$EVIDENCE" --target-tonics 28 --funding shields` for the manual shield arm. The existing automated copper runner is deliberately not extended in this slice; it rejects shield-tagged logs using its default checker policy. A separate copper control should use the same historical runtime and tooling pin. Keep the instrumented inventory requirement (non-null supplies on both routes), explicit target tag, full raw logs, executable/world hashes and provenance; the manual checker alone does not enforce all automated runner provenance requirements. Verify the new per-batch lines manually: each pair produces 24 coins, gather/craft/sale ticks are nonnegative, batch sequence is consecutive and count equals sales. The checker rejects missing, duplicate, foreign or mixed funding tags; batch metrics are observational and are not parsed into the receipt yet. Do not label a shield run as the copper control.

Compare preparation ticks, visits, total journey, gathering/crafting XP, remaining coins, healing and combat outcomes; compare failure cases and independent seeds before any balancing change. A 28-tonic endpoint of 60 nominal minutes permits only 1952/1427 prep ticks (Torren/Nessa) if other phases remain constant. The measured copper control spent 6352/6118. This is a target for comparison, not predicted shield timing. The workshop is on the opposite bank from timber; actual travel may outweigh the nominal 8 coins per gathered log. Do not move services to force a result.

Isolated Linux C++20 batch arithmetic probe (-Wall -Wextra -Werror -fsanitize=undefined): 18,560 cases (free slots 0..28, shortfall 1..640) passed capacity, overshoot, pair bounds and progress assertions. This tests the exact batch expression, not the World, inventory, station, sale or combat logic. New Python funding-tag regression supplied but not yet executed here. Native git ls-remote failed DNS; no complete compilation, native experiment, full tests or human pacing claimed. Reproduce the new checker regression with `python -B -m unittest discover -s tests -p 'test_warden_receipt.py' -v`.

Coordination: master 756d207d, consolidated #74 64780c14, #79 081dc99d; reviewed both roadmap/backlog versions, 26 open PR summaries, #52/#53 and latest #79 native report; #51 Burger proposal remains untouched. #77 Fangs capacity experiment and #78 Windows packaging remain separate. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Windows installation/recovery remains first release gate. No master, production balancing, canon, CI, release, spending or deployment changes.


## 22 December — matched funding arm runner

The preceding manual shield procedure remains valid; the copper-only runner limitation is superseded on this branch. Build two separate scratch executables at the same historical CORE/TREE/PROBE and tooling pin, both with target 28; only the shield executable uses `-DEMBERVALE_WARDEN_SHIELD_FUNDING`. Run them against the same unchanged world file in separate new evidence directories (parent must exist):

```sh
python -B "$TOOL/run_warden_arm.py" "$COPPER_BINARY" "$WORLD" "$EVIDENCE/copper-28" --target-tonics 28 --funding copper
python -B "$TOOL/run_warden_arm.py" "$SHIELD_BINARY" "$WORLD" "$EVIDENCE/shields-28" --target-tonics 28 --funding shields
```

The runner records the requested funding policy in inputs.json, forwards it to the existing checker, and still requires explicit target tags and complete healing inventories for both routes. Copper remains the default; shield output is never accepted as copper (or vice versa). All four raw logs and exits survive a mismatch; no successful receipt is written. Unknown policies are refused before creating a directory. The executable/world hashes, no-overwrite rule and timeout behavior remain unchanged. This checks consistency, not a cryptographic proof of executable semantics. The per-batch shield phase lines remain observational and require manual review as above; the runner does not establish gathering XP or economic improvement.

Verification: 4/4 focused synthetic methods passed in normal Python and 4/4 under -O, including both policy receipts, three mismatch/mixed-arm cases, invalid policy and CLI forwarding. Subprocess calls were mocked for these new tests. Tested runner blob 03b6b85e1fefe53394a81fc2428d37c2d009e4e9, unchanged checker 5251d5ba667df138402320dc19106b2a1dc1ee96 and test 92a032b398d61d3f4bbcafb31fb679e2c98771a2. Reproduce: `python -B -m unittest discover -s tests -p 'test_warden_funding_arm.py' -v` (repeat with -O). No full suite or native gameplay run; fresh git ls-remote failed DNS in this worker.

Coordination: master 756d207d, #50 aad4cfaa, prior #80 head 91b6135a; reviewed both roadmap/backlog versions and release gates, 27 open PR summaries, two open issues, recent master history and #74/#79/#80 evidence. No new shield native evidence in #80 discussion. #51 proposed lore unchanged; #78 retains Windows packaging work. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Next: execute the two matched arms, preserve failures, compare preparation and total ticks, healing margin and per-batch evidence before any production balancing. No master, runtime, canon, CI, spending or release changes.


## 23 December — shield funding batch evidence

GAME-004/005/007 and QA-002: close the observational gap in #80 before drawing balance conclusions. The receipt now validates the exact pinned C++ shield batch markers, requires consecutive indices and 1–4 pairs, matches batch count to sales, rejects misplaced/foreign records and ensures summed phase ticks do not exceed preparation ticks. Starting coins plus 24 coins per pair less 20 per tonic must equal the prepared checkpoint. Zero batches remain valid when the actor already has enough funding. Copper receipts reject foreign shield markers and retain their original metrics. Shield receipts include per-batch records, totals, inferred logs/shields/coins from the pinned recipe, and residual preparation ticks; repeat comparison now includes the batch data. These are source-contract checks, not independent observation of actual transactions or XP.

Verification: six focused helper test methods passed in normal and optimized Python 3.13.5. Tested helper blob 4f030b03a6bf38f2f9111512a2d808636634779d, test blob 389388e7f3bbca06bd1e0cd7d7156fb0df410582. The existing receipt and mocked runner fixtures were updated to supply consistent shield evidence; their integrated execution remains pending. Reproduce with python -B -m unittest discover -s tests -p 'test_warden_shield_batches.py' -v and the existing receipt/funding-arm suites, repeating with -O. Native Git checkout failed DNS again. No native shield arm, balance result, human timing or release acceptance claimed.

Coordination: master 756d207d, consolidated #74 a5f297d, prior #80 f42d28ed; reviewed both roadmap versions, consolidated backlog, 29 open PR summaries, two open issues, #77/#79/#82 and Burger #51. Extend #80, not another branch. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Next: run the two matched native arms, compare verified phase totals and actual survival, and preserve failures. No runtime balance, lore, CI, master, spending or release changes.


## 23 December — matched funding comparison (18:00 review)

GAME-004/005/007 and QA-002: compare both funding policies only after rechecking all eight raw attempts against their individual saved receipts. New `compare_warden_funding.py` reads the two runner directories, checks recorded world hashes, target, timeout and distinct executable hashes, requires identical observed pre-funding checkpoints and actual starting healing counts per route, and reports copper/shields values and signed shields-minus-copper deltas for 14 metrics including preparation, sales, fight, total ticks, minimum health, damage, healing, and coin balances. Shield batch details remain available. Reject mismatches instead of reporting an apparently faster but incomparable run. The hashes are recorded manifest claims, not independently authenticated build provenance; equal checkpoints are not proof of complete identical state or RNG. Different combat outcomes must be assessed, not hidden. No recommendation or automatic balance change follows from a passing comparison.

After both matched native arms succeed using the preceding commands, run:

```sh
python -B "$TOOL/compare_warden_funding.py" "$EVIDENCE/copper-28" "$EVIDENCE/shields-28"
```

Keep stdout only for a successful comparison; retain original logs, manifests, receipts, build commands and source pins. Do not overwrite evidence or substitute synthetic results. Negative tick deltas indicate a faster shield arm, not real-time player pacing. Assess safety margin, XP (not measured by this comparator), and independent seeds separately.

Verification: Python 3.13.5 on Linux, 11/11 focused unit tests normal and 11/11 with -O; local imported receipt dependency was a stub and every receipt check was mocked. Tests exercise comparison logic and manifest/receipt rejection, not native game execution or integrated raw-log validation. Reproduce with `python -B -m unittest discover -s tests -p 'test_warden_funding_comparison.py' -v` and repeat with -O. Tested comparator blob 0bc5fb6f2d2a6e41441a070d584d0035c3b3834f and test blob fb3fb87f7c66c264f66795b928b78e7182e550a9. Native Git checkout still fails DNS. Integrated comparator, receipt/runner suites and actual shield gameplay remain pending.

Coordination: master 756d207d, consolidated #74 a5f297d, #80 e02e5e7; reviewed both roadmap/backlog versions, 29 open PR summaries, both open issues, recent master commits, #79 native report and #82 visual work. Burger #51 remains proposed lore; no new shield native evidence found in #80. Extend the dedicated #80 branch instead of creating another. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Next priority: actual matched native comparison and clean Windows installation/recovery, not further price changes based on synthetic evidence. No production balance, lore, CI, master, spending or release changes.


## 24 December — matched sale and tonic budget reconciliation (12:00)

GAME-004/005/007 and QA-002, #52. The comparator previously accepted a copper arm with inconsistent net sale revenue or an impossible sale-visit count if its repeat logs agreed; shield batch conservation alone did not establish a minimal funding policy. The pinned continuous-warden.cpp buys exactly max(0, target minus initial tonics) at 20 coins each. It sells copper at 2 coins per ore (up to 10 per visit), or shields at 24 coins per pair (up to 4 pairs per visit), stopping once the budget is met. The matched comparator now reconstructs the initial tonic count, purchase cost, exact minimal sale quantity and feasible visit-count interval; it rejects excess purchases, impossible coin balances/visits or shield pair totals inconsistent with the policy. The output retains the original 14 comparison metrics and adds per-arm funding_budget evidence including inferred copper sold (not copper gathered), shield pairs, earned coins and cost. Already-funded and zero-purchase controls are allowed. These checks apply only to the explicit matched comparison, not legacy receipts or runtime prices. They do not prove the actual sequence of individual copper transactions, gathering XP, binary provenance, independent seeds or player pacing.

Verification: 9/9 isolated helper tests passed in normal native Python and 9/9 under -O, covering positive copper/shield controls, impossible revenue/visit bounds, wrong pairs, overpurchase, no funding, no purchase and capacity limits. The imported receipt checker was a stub; the tested comparator blob 928ebc384ea5b9d763be487f8307cadaed947a2d matches GitHub. Five additional mocked comparator regression methods and corrected fixture coin values are in tests/test_warden_funding_comparison.py; the updated full module and integrated raw-log suite were not executed in this environment. Native git ls-remote still fails DNS. No actual shield-arm result or price recommendation.

Coordination: master 756d207d, #80 prior head 0a062bec; reviewed both roadmap/backlog versions, recent master commits, all 29 open PR summaries, #52/#53, #74, #82 and Burger's #51 proposal. Extend #80; no overlap with runtime acceptance, geography or canon. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. Next: run the existing matched 28-tonic native arms, retain failures, compare preparation/fight/survival and the new budget evidence before changing production balance. Clean Windows installation/recovery and consolidated native acceptance remain higher release priorities. No master, production gameplay, CI, lore, spending or release changes.


## 25 December — Heart reward accounting and integrated synthetic receipts (12:00)

GAME-004/005/007 and QA-002, #52. The matched comparator accepted missing, doubled and wrong-contact Heart coin rewards when repeated raw logs and saved receipts agreed. The pinned continuous-warden.cpp checks a 75-coin Mara reward on Torren's route or two steel bars (zero coins) on Nessa's Brann route. Check each arm's defeated-to-claimed coin difference against that contract before comparing, and report fight_coin_delta and heart_reward_coins separately from the final balance (16 metrics). Do not infer the steel reward from coin-only logs. This change is limited to the matched experiment; historical receipt parsing, runtime and prices are unchanged.

Verification: Linux Python 3.13.5, 22/22 methods passed normally and 22/22 with -O. Six new tests use the real receipt and shield-batch checker, filesystem manifests, both arms and all eight synthetic raw attempts without mocks; the other sixteen use the existing mocked receipt fixtures, updated for Torren's reward. Before the correction, four negative raw cases failed to reject and one positive case lacked the new metrics. Reconstructed original comparator, receipt checker, batch checker and mocked test bytes matched the source Git blob hashes. New tested blobs: comparator 9c0fb8693abc215c13901493cee386a76e5fd8e5, updated mocked test 524bbf055db54cffebf8a4f62a42b318c916d6ba, raw test fa5d5ad36b3cb580d0cb9945a1ac1fa646edb701. Reproduce: `python -B -m unittest discover -s tests -p 'test_warden_funding*comparison.py'` and repeat with -O. These are synthetic observations, not gameplay, independent binary provenance, real combat loot or steel-bar verification. Full repository suite not run; native Git DNS still fails.

Coordination: master 756d207d, #74 a2d6012, #80 prior head 1bc8d8a; reviewed both roadmap/backlog versions, 29 open PR summaries, two open issues, recent master history, eleven relevant changed-file inventories, #74/#80 review comments and Burger #51's latest clue proposal. Extend #80 only; #79 shares the inherited review document, no competing comparator/test changes found. GAME-004/005/007 and QA-002 remain in progress; REL-002 remains planned. No new native comparison or balance recommendation. Next: fresh integrated native acceptance and clean Windows save recovery, then matched 28-tonic copper/shield runs with actual timing, survival, and independent steel reward evidence. No master, production, CI, canon, spending or release changes.
