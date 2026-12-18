# Starter combat, food and recovery verification

**Date:** 20 November 2026.  
**Published code:** [0a86628](https://github.com/Adzffs/GameEngine/commit/0a866280849aaca3c907cfcd77ba90883636d8a2).  
**Baseline:** [f879b88](https://github.com/Adzffs/GameEngine/commit/f879b88aa39f90670f64fdb9bc70c29471cf94e8).  
**Tasks:** GAME-004 / GAME-005; supporting GAME-001 / GAME-003 / GAME-006.  
**Outcome:** The automated starter route now covers combat, food, loot banking, return to Mara, deliberate death, respawn and recovery across save/reload. A reproduced tutorial progression bug and two misleading hints were corrected.

This is deterministic software verification on the current published source. It is not an uncoached human or visible Windows playthrough, an animation approval or completion of the whole starter story chain. The original Windows melee/polish work remains unavailable under REL-004.

## Reproduced defect and correction

A fresh player legitimately banks spare Logs and claims Gathering Basics before combat, funding food. The tutorial previously treated any bank contents as completion of its later deposit lesson, then treated the already-claimed quest as completion of returning to Mara. It advanced from the first kill to COMPLETE while the character was still away.

The diagnostic replay observed both later checkpoints being bypassed. With the final replay harness and the original World implementation substituted in an isolated copied core archive, loading the awaiting-bank checkpoint fails with: loaded tutorial checkpoint advanced without its required action. This focused probe uses current compatible headers and other core objects; it is not described as a full baseline build.

The correction requires:

- An accepted deposit or deposit-all that actually changes that actor's bank revision during the current world tick. Historic contents, opening a bank, withdrawals, invalid/empty actions, another player's deposit and a previous tick cannot complete the lesson.
- A live Mara dialogue together with the completed Gathering Basics reward to complete the return lesson. Claiming that reward early remains valid.
- The same pending requirements after loading the existing version-13 player format. Six round-trip checks include idle updates of restored awaiting-bank and awaiting-Mara checkpoints.

The bank deposit marker is transient and cleared before each command batch. There is no save schema change or reset of already-completed tutorial profiles.

Guidance now says that monster rewards are added directly to the bag. Ground pickup is exercised through an explicit player drop of an awarded item type. The return hint also recognizes a previously claimed Gathering Basics reward and asks the player to talk to Mara rather than claim it again.

Sources: [tutorial transitions and command processing](../../../src/World/World.cpp), [guidance](../../../src/Tutorial/StarterJourney.cpp), [18-assertion checkpoint regression](../../../tests/StarterTutorialCheckpointTests.cpp).

## What the replay does

The new explicit-world mode reuses the existing unfunded preparation route. It gathers its materials, crafts/equips the shield and sword, banks eight Logs, earns twenty quest coins and buys two meat for sixteen coins. It then:

1. Saves/reloads the prepared character and verifies canonical bytes, owned quantities and unchanged live state.
2. Exercises actual food healing and rejects full-health food use without consuming an item.
3. Approaches and defeats the authored passive Mossling through normal combat commands, using food when appropriate.
4. Verifies the committed inventory loot, drops/reclaims an owned item of an awarded type, banks the complete earned loot and physically returns to Mara.
5. Checks save/reload while waiting for the bank and Mara checkpoints, then after completing the tutorial.
6. Deliberately enters Ashfang's territory and stands without attacking or continuing to eat until normal enemy damage causes death.
7. Verifies that saving the dead character rejects while preserving the last living checkpoint, then waits for the scheduled safe-point respawn.
8. Saves/reloads the living player with the protected pile still pending, walks back in that loaded session, reclaims it once and returns safely to Mara.
9. Checks another save/reload after recovery and verifies bank, equipment, tutorial progress and owned quantities.

Gameplay inputs use authoritative commands. The replay does not grant damage, stats, items, coins or XP to arrange outcomes. Save/load uses the normal World persistence APIs. Tick bounds stop stalled scenarios.

All generated saves live in a newly owned private temporary directory and are removed afterward. The command cannot select an existing player save. Existing-player-file guards, cleanup, paths containing spaces and invalid arguments are covered by actual CLI tests.

## Measured result on River Crossing

These are cumulative simulation ticks on the two primary play sessions. The continued counter sums them across a world restart. Auxiliary save-check worlds are outside that route counter.

| Milestone | Cumulative ticks | Observed result |
|---|---:|---|
| Equipment and food ready | 454 | Same output as the previous upgrade-only replay |
| Food checks complete | 456 | Current health 105/105 |
| Approach and defeat Mossling | 677 | 20 damage applied, 7 damage taken; minimum sampled health 100/105 |
| Drop/reclaim owned loot type | 679 | Item totals conserved; tutorial still waits for banking |
| Bank earned combat loot | 722 | Two earned items deposited; tutorial still waits for Mara |
| Return to Mara | 741 | Normal tutorial completes here |
| Deliberate death exercise | 2,211 | Actual Ashfang kill creates protected items and recovery metadata |
| Safe-point respawn | 2,215 | Exact four-tick delay; full equipped health restored |
| Reclaim persisted pile | 2,293 | Loaded owner receives the items once |
| Return safely after recovery | 2,370 | Progress and ownership survive the final round trip |

The normal tutorial segment ends at 741 ticks, nominally 444.6 seconds at 600 ms per tick. The longer 2,370-tick run includes an intentional death exercise and recovery; it is not the normal completion target. Reading, discovery, mouse handling and real elapsed time remain unmeasured.

Two meat are consumed and restore ten health: five fill the equipped-health gap (100 current versus 105 maximum before combat), and five heal actual combat injury. The first Mossling causes seven total damage. This is a concrete balance observation for GAME-004, not evidence that challenge, food pressure or repetition feels right to a player.

The protected pile contains two Copper ore, four Coins, one Bronze axe, one Bronze pickaxe and one Wooden plank: nine units across five types. All are conserved through death, respawn, the loaded pile, one claim and subsequent updates. The sword/shield and bank contents also remain intact.

See the [complete final replay](starter-journey/2026-11-20/journey.json), [early exploratory baseline](starter-journey/2026-11-20/exploratory-before.json) and [focused original-World probe](starter-journey/2026-11-20/unfixed-world-probe.json). The exploratory file used an earlier local replay with four save checks; the final harness has six and adds explicit loaded-checkpoint idle checks.

## Persistence acceptance exercised

| Checkpoint | Verified scope |
|---|---|
| Prepared | Position, health, skills, inventory/equipment, bank, quest/tutorial and recipe state survive canonical save/reload |
| Awaiting bank | Existing bank contents do not bypass the loaded pending lesson |
| Awaiting Mara | A previously completed quest does not bypass the loaded physical return |
| Post-combat | Earned XP/loot, bank transfer and completed tutorial persist |
| Pending recovery | The living respawned actor's pile, remaining lifetime and owner mapping survive loading |
| Recovered | The claimed pile is gone; recovered ownership and progression persist without duplicate items |

Each checkpoint compares the first save with a canonical re-save of the loaded character, then re-saves the original live character to verify that saving did not mutate ownership. Dead saves intentionally remain rejected; that rejection is checked against byte-identical previous checkpoint content.

The loaded primary session starts a fresh world and restarts its AI/combat/reward streams. Player saves do not persist the entire simulation, enemy state or random stream position. The report records this boundary rather than treating the route as one uninterrupted world.

## Executed verification

| Check | Result |
|---|---:|
| Linux client/SDL configuration | 109/109 CTest entries: 91 headless, 7 client, 11 graphics |
| Separate client/graphics-disabled build | 91/91 CTest entries |
| Python editor units | 42/42 tests |
| Actual editor/CLI bridge | 12 cases, included in one CTest entry above |
| Tutorial checkpoint regression | 18 assertions pass |
| Server command regression | 51 assertions pass |
| New actual replay CLI suite | 5 tests pass, included in one CTest entry above |
| Repeatability | Final JSON is byte-identical across repeated processes and client/headless tool builds |
| Upgrade-only compatibility | JSON remains byte-identical to the previous 454-tick result |
| Unfixed World probe | Expected checkpoint failure reproduced with the final harness |
| Documentation consistency | 97 Markdown files, 1,190 links and 96 synchronized task records; no dependency cycles |

Environment: Linux, GCC 14.2.0, CMake 4.4.5, Ninja 1.13.2 jobserver build, SDL 3.4.12 and Python 3.12.14. Client tests use dummy audio/video and software rendering. No requested automated check was skipped.

The [results file](starter-journey/2026-11-20/results.json) records exact tested/published source blobs and scope limits.

## Run it again

Build with content tools enabled, then select the authored candidate:

~~~bash
cmake --build build-headless --target EmbervaleEconomyReport --parallel 4
./build-headless/EmbervaleEconomyReport --replay-starter-journey \
  --world content/worlds/river-crossing.blockout.json

ctest --test-dir build-headless --output-on-failure \
  -R 'StarterJourneyReplayCliTests|StarterTutorialCheckpointTests|ServerCommandQueueTests'
~~~

On Windows, use the same arguments with the compiled executable's .exe path. The new full-journey mode requires an explicit world. Existing catalogue, timber and upgrade-only modes retain their earlier scope. Only the new journey mode creates and checks disposable saves.

Implementation: [shared bounded command driver](../../../src/Tools/AuthoritativeReplay.h), [continuation/report](../../../src/Tools/StarterJourneyReplay.cpp), [CLI entry point](../../../src/Tools/EconomyReportMain.cpp), [five CLI cases](../../../tests/StarterJourneyReplayCliTests.py).

## Remaining acceptance

GAME-005 is in progress. An uncoached human/visible Windows run must still record actual elapsed time, navigation/confusion, combat and food feel, recovery clarity, input behavior and native save-failure choices. GAME-004 retains tuning decisions; GAME-006 and the complete story chain are not finished by this tutorial replay.

REL-004 still needs the original Windows melee/polish sources and assets. ART-005 remains owner-deferred. Audible/device review of the first sound pass remains under ART-004. Preserve these distinctions when choosing the next task.

## Follow-up: tutorial tool retention on death (13 December 2026)

Source candidate for #52, roadmap order 2 / J2 / GAME-004, GAME-005, GAME-007, based on workshop `aad4cfaa`. The [guidance candidate #55](https://github.com/Adzffs/GameEngine/pull/55) describes the recovery gap; this authority change is separate from its changed paths. The archived November replay deliberately dies **after** tutorial completion, so its original ordinary-loss observations are unchanged.

Before the lesson is completed or skipped, death retains at most one usable axe and one usable pickaxe from the bag, only when the respective family has no usable banked/equipped alternative. Use the first eligible inventory slot in deterministic slot order; a locked upgrade does not qualify. Select against the whole bag, then use the existing atomic inventory replacement and recovery-pile path for everything else. Nothing is granted, upgraded, sold or moved from bank/equipment. Pile expiry, previous pile contents, save format and post-lesson penalties are unchanged. This prevents a new loss of a currently usable bagged tool, not recovery of tools already missing or held only in an expiring pile. Loaner design is still open.

Evidence: compiled the exact `PlanDeathInventory` selection helper with synthetic stand-ins for inventory, requirements, bank and equipment using C++20, warnings-as-errors and UBSan. All 1,024 combinations of tutorial completion, skill eligibility, banked/equipped alternatives and bag subsets passed conservation, per-family retention and locked-item assertions. This is isolated policy evidence, not a build of World or execution of the real catalogue. Added production-world regression scenarios for duplicate tools, locked upgrades, surviving alternatives, completed/skipped tutorial, missing family, respawn, actual pile expiry and repeated death. Native repository checkout failed DNS resolution; those tests, save/reload with retained tools, full replay and Windows package are still unverified. The next integration gate is to execute these with #50 and #55, verify save/reload and real UI feedback, then design and test a bounded legacy recovery route. J2 remains open; no roadmap status advanced.

### Repeated death and the save quantity boundary (13 December 2026)

While reviewing the J2 candidate, the existing save path was found to add recovery entries into a signed int per item type without a range check. Two deaths before reclaiming can accumulate more than INT_MAX of a stackable item even though each bag stack is valid. A standalone C++20 UBSan reproduction of INT_MAX - 1 followed by 2 reports signed overflow; this is a synthetic boundary, not a measured ordinary player balance.

Keep the current save representation: cap newly transferred recovery quantities at the remaining per-type capacity of the outstanding pile. Any excess stays in its original bag slot; ordinary quantities and tutorial last-tool protection are unchanged. This representability exception also applies after tutorial completion; it generates no items. The save aggregation independently rejects invalid or overflowing quantities before calling the file store, preserving an existing checkpoint rather than serializing invalid data. Existing pile expiry and all-or-nothing reclaim remain unchanged; if the bag cannot accept a full stack, the player must free space before reclaiming.

Verification: a standalone C++20 arithmetic probe with warnings-as-errors and UBSan passed 50 boundary combinations of existing pile total, bag quantity and protected quantity, checking conservation and the cap. Added a production World fixture for two deaths, retained tools, a near-limit coin stack, actual file save/load, rejected reclaim, successful reclaim after space is freed, repeated tick and post-claim save. Full checkout still fails DNS; the new C++ World fixture is source-only and has not been compiled or executed. No save format, reward values, CI or milestone status changed. J2 legacy no-tool recovery remains open; run EntityDeathEventTests and the full starter replay on the integrated candidate.


### Repeated death and the reclaimable slot boundary (15 December 2026)

Source review of `PlanDeathInventory`, `ProcessPlayerRecoveryPiles` and `Inventory::TryAddItemsAtomically` established a second capacity issue: the previous integer cap does not bound the number of nonstackable items. An all-or-nothing pile containing 25 normal Logs and one coin stack requires 26 slots; a second loss of five Logs and more coins raises the minimum to 31, even if the player has an empty 28-slot bag. The existing guidance to bank spare items cannot solve that state. This is a source-derived counterexample, not a reproduced playthrough.

The candidate now budgets the entire outstanding pile against the current bag slot count. A nonstackable item consumes one slot per unit; a stackable item consumes one slot per distinct type. The earlier per-type integer limit remains. Excess losses stay in their original bag slots, just as excess unrepresentable quantities already did. The deterministic slot order, tutorial tool protection, all-or-nothing claim, expiry and persistence schema remain unchanged. A previously oversized legacy pile is not repaired by this change; new slot-consuming losses are refused while it exceeds capacity. Existing stacks may still grow within the integer cap. The policy applies after tutorial completion too, so this is a deliberate bounded exception to ordinary death loss; it is not a general death penalty rebalance.

Verification: 2,840 standalone C++20 boundary cases passed with warnings-as-errors and UndefinedBehaviorSanitizer, comparing the slot-budget arithmetic transcribed from the production helper with an independent wide-integer oracle. Cases include empty/full budgets, new/existing stacks, nonstackable quantities, protected units and integer boundaries. A new EntityDeathEventTests fixture covers two deaths, retained tools, a capped 27-Log/one-coin-stack pile, a failed reclaim while the bag is occupied, staged storage and successful exactly-once reclaim. The actual World fixture remains uncompiled and unexecuted because native checkout again fails GitHub DNS resolution. No runtime build or Windows acceptance is claimed.

Coordination: this is an incremental change to PR #60 on its existing workshop-based branch, not another independent PR. PR #55 guidance and Burger's proposal #51 are untouched. The previously published combined review snapshot predates this change; refresh its PR #60 pin before acceptance. J2 remains open (legacy no-tool/no-funds recovery, previously oversized piles, real command replay and save/reload still need evidence). Roadmap order 2 and issue #52 remain unchanged; no milestone is advanced.

### 15 December — recover an already oversized legacy pile

The earlier capacity guard prevents new oversized piles, but a valid version-13 save can already contain a 32-slot bundle (30 Logs, a Bronze axe and a Bronze pickaxe). The normal whole-pile transaction cannot succeed even with an empty bag. This can strand both gathering tools before expiry. The bounded exception now attempts an incremental claim **only** when the entire valid pile would exceed an empty bag's capacity. It validates every entry and its per-type persisted quantity before any transfer, stages additions in a copied inventory in existing entry order, then swaps in the exact unclaimed remainder. Nonstackable entries may be split at free-slot capacity; a blocked stack stays intact. Existing normal-sized piles still require a whole-pile claim. Owner, alive, adjacency, expiry, persistence format and ordinary loss rules are unchanged. No new item is granted and the expiry is not extended.

Evidence: exact helper compiled locally with C++20, warnings-as-errors and UndefinedBehaviorSanitizer against synthetic Inventory/ItemDatabase stand-ins matching the relevant slot and stack contracts. 10,448 scenarios passed (capacity boundaries, conservation, repeated requests, blocked stacks, malformed entries and INT_MAX). Added a real World fixture that loads a valid oversized v13 save, claims 28 Logs, checks expiry and no duplication, saves/reloads the remainder, stages storage and reclaims the remaining Logs and both tools. Also added direct production-inventory negative checks for ordinary partial claims and invalid quantity aggregation. Native GitHub checkout still fails DNS; these production fixtures, actual engine compilation, command-driven bank interaction and human play are **not verified**. The C++ vector swap reference (https://www.cppreference.com/old/wiki/container/vector/swap) supports a non-allocating remainder commit with the default allocator; no network or concurrency semantics are implied.

Roadmap order 2 / J2 / GAME-004 / GAME-005 / GAME-007 / #52 remain open. This is backward-compatible recovery of existing owned items, not a solution for expired piles or truly tool-less/no-funds characters. Coordinate the oversized-pile guidance with #55 before integrated acceptance and refresh the #60 pin. Do not assume any new loaner terms or canon; #51 remains untouched. No milestone advanced.


### 15 December — emergency tool ownership preflight (J2)

This increment implements a read-only World query for the proposed non-saleable emergency loaner, not issuance. It classifies both gathering families separately. Invalid family, nonexistent/dead actor, usable ownership in bag/equipment/bank/active actor-owned crafting, usable positive-quantity item in a live owner recovery pile, and full bag are distinct outcomes. A usable tool takes precedence over capacity; locked tiers and expired or foreign piles do not establish usable ownership. Existing `StarterJourney::CountOwned` and item requirement evaluation are reused. The query expects one empty slot for a future nonstackable loaner. Ground items currently lack owner identity and are intentionally not counted as actor-owned. A future loaner must explicitly prohibit ground transfer (and resale, recipe conversion and future trading); this query is not permission to create or transfer an item. A pile still live at the current command tick conservatively blocks until expiry is processed.

No item IDs, save schema, prices, dialogue actions, reward grants or runtime gameplay changed. Funding eligibility (including the interaction between recovering both families and already-affordable replacements), explicit Mara/session/adjacency validation, non-saleable item definitions and presentation, atomic grant/reissue, and actual save/reload tests are remaining work. Do not present `MISSING_USABLE_TOOL` as a grant authorization or advance J2 / GAME-004 / GAME-005. Preserve the separate [guidance work](playtest-research-2026-12-10/starter-journey.md) and [milestone #52](https://github.com/Adzffs/GameEngine/issues/52).

**Verification:** native checkout was retried and failed DNS. An isolated C++20 probe compiled the exact new header and World method with interface stand-ins for player, item catalogue, requirement evaluator, bag/bank/equipment, crafting and recovery. GCC `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all` passed 16,451 assertions: 64 classifier combinations; 16,384 adapter cases across both tool families, including all combinations of alive state, skill eligibility, bag, bank, equipped, own/foreign crafting cursor and grid, locked banked upgrade, own/foreign pile, live/expired pile, positive/zero quantity and bag capacity; three invalid/non-player actor cases. Tested header Git blob `3055d394d428b962fa6b430576867f779049dace`; exact method plus trailing newline Git blob fingerprint `f86f8efff3a26fcb25b410a445d47d84fb15c6c1`. The existing EntityDeathEventTests target gains a production fixture for fresh/missing/banked/equipped/locked/full-bag/dead/live-pile/foreign-pile/reclaimed/expired cases and read-only behavior. That fixture, actual crafting-session integration, full compilation and gameplay remain unexecuted. Stand-ins do not establish production behavior. Refresh the combined #61 dependency pins after review.


### 15 December — emergency loaner source candidate

J2: add distinct nonstackable Loaned axe and Loaned pickaxe at level 1, six gathering ticks (Bronze: five), no combat bonuses or prices, appended persistence identities, and Bronze presentation aliases only. Both families must be genuinely missing (no usable owned/recoverable alternative). Mara's third authored topic is visible in that state; the same identity, live session, adjacency, choice and ownership gates are rechecked at execution. A player with sufficient coins or current shop-saleable owned holdings, including a live own recovery pile, is directed to buy Bronze instead. If neither family can be recovered and holdings cannot fund either Bronze tool, a staged inventory grants one of each if possible, or just an axe if only one slot is free. A repeated request cannot grant an already owned tool; the axe funds the pickaxe when space is limited. Full bags are refused. Existing dialogue routes stay unchanged for players with usable tools. This is an explicit request, never an automatic reward or load-time grant.

Loaners are bankable and equippable, never shop-buyable/saleable or ground-droppable. Existing private death recovery and expiry apply; an expired/lost loaner may be replaced when all eligibility conditions recur. There is no general player trading system yet: future trade, dismantling, new recipes and reward sources must preserve the restriction. Current recipe and shop catalogue checks are added. No new gold, XP or altered reward roll is granted. Banking is the current way to store a loaner after upgrading; a voluntary return action is deferred. Ready quest rewards and ownerless ordinary ground drops are not valued as liquid holdings; this is a bounded emergency policy, not proof of optimal funding or economy balance.

Persistence uses new token names with the existing format; existing item identities are unchanged. Older executables cannot read new loaner tokens; do not downgrade a save containing them. Real save/load, recovery expiry, command replay, drop attempts, full-bag and bank/crafting cases, visual fallback and throughput need integrated regression verification. No change to roadmap status or milestone #52. Coordinate guidance with #55 and update #61 pins; do not merge before the production build. Source security reference: OWASP Transaction Authorization Cheat Sheet, sections 2.1 and 2.8 (https://cheatsheetseries.owasp.org/cheatsheets/Transaction_Authorization_Cheat_Sheet.html), applied to local authoritative command checks rather than claiming network security.

Native checkout retried and failed DNS. New ContentValidationTests and DialogueChoiceTests cases are source-only until compiled. No CI, assets, prices or proposed world lore changed.

**Executed isolated checks (15 December):** reconstructed exact GitHub blobs, verified Git object hashes, and compiled two GCC C++20 probes with `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`. Funding arithmetic passed 1,300 boundary combinations against a wide-integer oracle, including INT64_MAX counts; 52 identity/visual alias checks and six missing-state checks also passed. The actual PersistenceTokenCodec translation unit passed 86 token identity, uniqueness, round-trip and invalid-input assertions. Total: 1,444 isolated checks, zero failures. Tested blobs: EmergencyToolRecovery.h `6cd0386b4610e266e481c806c2785fb48b91c85b`, ItemType.h `c8d31a7aa86a7eef3168d9983cd945209af9239c`, PersistenceTokenCodec.cpp `c91491c8f34bdfdc6cebc2bee63617e20cf55600`. This is not a compiled World command path, save-file round-trip or gameplay test. Native checkout still fails DNS. The 17-path issuance increment was checked against all eleven sibling PR changed-path sets: zero intersections. The combined integration pin is now stale and must be refreshed before acceptance.


### 18 December — stranded-save loaner gathering and reload acceptance fixture

Roadmap order 2 / J2 (GAME-004, GAME-005, GAME-007), [#52](https://github.com/Adzffs/GameEngine/issues/52). Extend the existing headless `DialogueChoiceTests` target on [#60](https://github.com/Adzffs/GameEngine/pull/60), rather than creating another replay CLI or modifying #67's J1 routes. [Test implementation](https://github.com/Adzffs/GameEngine/commit/e2617eeec4424f451f0ec1a4318b17480529e18d) adds 133 lines to one existing file. The initial test-only setup creates a fresh level-one character, removes the starting tools, and writes a private stranded checkpoint; it is not a claim that a normal current character can reach that state. All subsequent actions use the existing bounded authoritative command driver and real World save/load calls. Fixed RNG seeds, private newly created temporary directory with scope cleanup, and the default development world (normal tree at 5,5 and copper at 5,9) keep the fixture small and independent of authored-map changes.

Expected assertions: load the tool-less checkpoint, explicitly request both loaners from the guide, preserve zero coins, save and reload both distinct loan identities, attempt ground drops and shop sales with no item loss or currency creation, equip each and gather a real Log and Copper ore with corresponding XP, then save/reload again and preserve materials plus exactly one of each loaner across bag and equipment. These are test requirements, not observed results. The existing same-session and subsequent-session duplicate requests and funded refusal fixtures remain unchanged. This increment adds no gameplay rules, save schema changes, economy adjustments, artwork, CI or lore.

Verification on 18 December: GitHub compare from `8aa821fb0f926c5097052205ea2aa1384a531e92` to `e2617eeec4424f451f0ec1a4318b17480529e18d` confirms exactly one test file, +133/-0, and the fetched source equals the intended replacement. Reviewed existing command structs, shared replay driver, default resource placements and production shop/drop gates. Native checkout again failed DNS resolution, so the new C++ fixture has not been compiled or executed; no claimed native pass. After combining the latest #60 with the #55 guidance, run `ctest --test-dir <headless-build> -R '^DialogueChoiceTests$' --output-on-failure --no-tests=error`, followed by the full integration sweep. This fixture does not yet cover the real River Crossing map, exhausted quest rewards, legacy-version migration, full/one-slot bags, loaner death/reissue, bank/crafting transitions, earning enough to buy Bronze, or player-visible guidance. J2/J3 and the vertical slice remain open. Keep the exact tested #67 correction separate from this untested delta when reporting evidence.

### 18 December — loaner death, expiry and repeat reissue fixture

The [combined Linux report](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7843975300) independently records 109/109 headless and 141/141 SDL tests passing without skips, 92/92 Python checks, and 62 assertions in DialogueChoiceTests at runtime pin `22aafd3c859f9a7ba69a7fd5a82ce41461e53bb8`. The [authored River Crossing recovery probe](https://github.com/Adzffs/GameEngine/pull/60#issuecomment-7843906308) additionally records 31 checks with one free slot and exhausted starter rewards, including a successful loaned axe -> earned logs -> Bronze pickaxe path and reload. Those are separate contributor results at the earlier exact pin; they do not verify this new delta.

The [new regression](https://github.com/Adzffs/GameEngine/commit/a06cf3e103279df063b9e6e65c1ad530491d1ada) adds two successive loss/expiry/reissue cycles to the existing DialogueChoiceTests executable. The fixture stages a tool-less, zero-currency character with tutorial protection skipped, moves to the death site and injects lethal damage; normal World updates handle loss, respawn and expiry. Every initial/replacement grant is requested via the real NPC command/session. It expects exactly one of each loaner in the live pile, hidden emergency topic and no duplicate even when its choice ID is submitted, unchanged pile expiry, removal at expiry, and a fresh grant only once eligible again. Repeated requests after each grant must leave exactly one of each tool and zero currency. There are no changes to death penalties, prices, quest rewards, dialogue rules, saves, art or CI.

Source verification: exact GitHub readback matched the intended test contents (blob `02a77c983f37d9c26cb3f889b6c105ee3b321734`); comparison with `498e5ce1611941ece92527fc1af0db87502ebd5e` shows only DialogueChoiceTests.cpp, +104/-0. Reviewed the existing World preflight, authoritative dialogue handlers, replay driver, and existing production death fixture pattern. Native checkout retried and still fails DNS; this new C++ test has not been compiled or executed. Refresh the combined review pin, check the single registered DialogueChoiceTests target, and run it plus EntityDeathEventTests and both full sweeps. Use CTest 3.20-compatible `--show-only=json-v1` for explicit inventory checks (https://cmake.org/cmake/help/v3.20/manual/ctest.1.html).

J2 / J3 / GAME-004 / GAME-005 / GAME-007 and #52 remain open. This test is on the small development map, not an authored-map death replay; it does not cover reload during the live pile, migration, full-bag dialogue acceptance, human feedback or Windows. Preserve the tested snapshot and do not represent the fresh candidate as passing until executed. #51 remains proposed canon, untouched.
