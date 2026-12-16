# ENG-005: progression integer boundary correction

**14 December 2026 · source candidate · parent #52**

## Why this slice

Reviewed master at `756d207d2715360289841c0b59c1b92e35f62670`, character-workshop #50 at `aad4cfaa9417199308292e3c44545c8e47769544`, the roadmap on both refs, open issues #52/#53, and the nine stacked PRs (#51, #54–61). #51 is Burger's separate non-canon worldbuilding proposal. None of the nine changes Skill.cpp, HealthPool.cpp, CMakeLists.txt or the new test. No existing PR or lore is overwritten.

The [backlog](../02-roadmap/BACKLOG.md) ENG-005 explicitly calls for safe integer limits. PlayerSaveState accepts nonnegative int XP and reconstructs it using AddXP. A maximum-value saved skill can therefore overflow on the next ordinary award, causing negative progress or a failed subsequent save. HealthPool also adds before clamping, even if its maximum is small. Signed overflow is undefined in C++.

## Decision

- XP saturates at std::numeric_limits<int>::max(), the existing representable domain. Keep the current level-99 ceiling, XP curve, positive award rules and save format. No new economy cap or balance change.
- Healing adds only the smaller of the positive heal and missing health. Preserve the existing maximum-health and zero-health heal semantics; this is not a new resurrection rule.
- Do not change stat aggregation or introduce a new save schema. Mixed-sign stat aggregation needs its own range and ordering review; caller-side XP reward multiplication also needs separate review.

## Executed evidence

The two production implementations and their headers were copied from the pinned source; the original implementation blob IDs are `1e0419d2f3262cd042a2371060483d7630cc5227` (Skill.cpp) and `65e88cd6d602196dc95649e7965e1fd15471ca40` (HealthPool.cpp). Both original overflows were reproduced separately with GCC 14.2.0 on Linux under UndefinedBehaviorSanitizer: 2147483647 + 1 XP, and 16 + 2147483647 health.

From the repository root, the standalone check requires no substitute engine types or SDL:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc src/Stats/HealthPool.cpp src/Skills/Skill.cpp tests/ProgressionIntegerLimitsTests.cpp -o progression-limits
./progression-limits
```

Result: **20 checks passed**, including ordinary level thresholds, nonpositive inputs, exact cap, repeated large awards, reconstruction via the same Skill operation, ordinary damage/healing, huge healing, and maximum reduction. Registered as a headless CTest target. Tested source/test blob IDs: `e3719eb3305125efef260ea487b2ea2d61abca36`, `30b4e9f748af1d3744564e02eb82127c1418c5ea`, `2ea0b96abbfec6eaf08590de589af9d06736362f`.

## Roadmap status and next action

Partial ENG-005 candidate; do not mark the ledger complete. Direct Git checkout failed DNS resolution in this environment. Full CMake configure/build, save-file round trip, reward caller arithmetic, stat aggregation, Windows and combined #50/#54–60 acceptance remain unverified. Next run the pinned combined candidate and exercise save/reload of maximum XP followed by a normal reward. Keep #52 order 1 and 2 ahead of expansion, with emergency tool recovery still open. No CI, economy prices, paid assets, public release or live deployment changes.


## Follow-up: stat additions and modifier ordering (14 December)

Rechecked master `756d207d2715360289841c0b59c1b92e35f62670`, #50 baseline `aad4cfaa9417199308292e3c44545c8e47769544`, both roadmaps, #52/#53 and all eleven open PRs (#50, #51, #54–62). The new production paths and test do not overlap the other PRs; #51 remains Burger's proposed lore. Existing #62 is extended instead of creating another sibling.

**Findings and decision:** StatBlock::Add and operator+= previously performed unchecked signed addition. StatusEffectManager already saturated each addition but discarded intermediate overflow, so the same three active effects could yield different total modifiers depending on application order. For example MAX + MAX - MAX should yield MAX, but sequential saturation can yield zero. Following the pre-addition range-check principle in [SEI CERT INT32-C](https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/integers-int/int32-c/), StatBlock now saturates each pair at existing int limits. StatusEffectManager instead sums in a wider domain and clamps only once, preserving cancellation. The width assertion is justified by Apply accepting only the three known effect types and replacing existing types; revisit this bound if effect stacking or new types are introduced. Ordinary arithmetic, duration, refresh and expiry remain unchanged.

**Executed evidence:** Reconstructed exact production sources and headers from GitHub, verified original Git blob hashes, then compiled the new test against originals and corrected sources using GCC 14.2.0 on Linux. Original stat test fails UBSan on INT_MIN + INT_MIN; original modifier test fails its order-invariance assertion. Corrected production files and actual headers pass **6,149 assertions**: 49 input pairs, self-addition, invalid stat IDs, and 125 triples in all six orders (750 scenarios), refresh, expiry and recomputation. Defence is checked at ordinary values; the other three modifier fields exercise extreme values. Standalone command:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc src/Stats/StatBlock.cpp src/StatusEffect/StatusEffectManager.cpp src/StatusEffect/StatusEffectValidation.cpp tests/StatIntegerLimitsTests.cpp -o stat-limits
./stat-limits
```

Tested blobs: StatBlock.cpp `8d9ccb96a576e8972cce87d7048709e1506daf61`, StatusEffectManager.cpp `233567c9dc2644fe51f327f7273c8ae3792c1a18`, test `5339d5200c65f36a66a829cdd6cb93f15d966544`. Registered a headless CTest target. Full checkout still fails DNS; no complete CMake or Windows/gameplay validation. This is a partial ENG-005 candidate, not a completed milestone. StatBlock pair saturation is not associative at extreme mixed-sign values, so equipment aggregation across slots and final player totals still need a separate wide-accumulation review, alongside caller-side XP multiplication and integrated save/reload. No authored balance, save schema, CI or release changes.


## Follow-up: combat-style rating boundaries (14 December)

Rechecked default master (latest commit reported `756d207d2715360289841c0b59c1b92e35f62670`), the #50 baseline `aad4cfaa9417199308292e3c44545c8e47769544`, both master roadmaps, eleven open PRs and issues #52/#53. Compared changed paths of all open PRs. The new player, combat style, and test paths do not overlap sibling work; #51 remains Burger's non-canon proposal. Existing #62 extended, with CMake already in scope.

**Defect and decision:** Player::GetCombatRatings applies the +3 accuracy, +10 strength or +3 defence style bonus after GetTotalStat clamps to int. A valid synthetic status-effect definition can bring a rating to INT_MAX; the subsequent addition then overflows. Extract the three existing bonuses into a small inline helper and check capacity before addition. Preserve style ordering, bonus sizes, non-target ratings, and the existing unknown-style no-op behaviour of the calculation; TrySetCombatStyle still rejects unknown styles. This is a numerical safety fix, not C1 combat balancing.

**Executed:** original unchecked accuracy addition reproduced under GCC 14.2 / C++20 / UBSan using the exact old arithmetic in a standalone harness (not a full Player build). The corrected production header and exact CombatRatings header pass all **8,788 scenarios**: 13 values for each of three ratings, across all three valid styles and one invalid style. Each scenario checks all four rating fields against a wide arithmetic oracle. Test command:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/CombatStyleIntegerLimitsTests.cpp -o style-limits
./style-limits
```

Published and executed blob hashes: CombatStyle.h `52ac3fc8f63935dfb29089d0bbaaa579238f75f9`, CombatRatings.h `59bd37f0e91d6a800b7cf0ded347a7c1d64993e2`, test `1a8b2e3944688fa67c612e99b63fe2fd0d86dda3`. Added the headless CTest target and a Player-level regression to CombatFormulaTests using a synthetic valid status effect; these integrated paths have not been compiled or run. Direct git ls-remote again failed DNS resolution. ENG-005 remains partial: equipment slot aggregation and cross-category cancellation, reward multiplication (World.cpp is already in #60), CMake and Windows/gameplay/save acceptance remain open. Keep #52 order 1 and 2 ahead of new content; no CI, save format, balance or release changes.


## Follow-up: equipment slot cancellation (14 December)

Reviewed default master at `756d207d2715360289841c0b59c1b92e35f62670`, #50 at `aad4cfaa9417199308292e3c44545c8e47769544`, both roadmaps, eleven open PRs and #52/#53. Compared all ten stacked PR changed-file lists; Equipment.cpp and the new isolated test are not in sibling changes, and CMake is already part of #62. Burger's #51 remains a separate proposed worldbuilding increment.

**Decision:** pairwise StatBlock saturation can discard intermediate contributions (for example MAX + MAX - MAX previously returned zero). Equipment now accumulates each statistic across all occupied slots in a wide integer, then clamps once. Five current slots fit within the compile-time eight-slot bound and the asserted three extra value bits. No item definition, equip rules, public API, stat bounds, save format or balance changes. This is defensive groundwork for future equipment, not evidence of a current starter item exploiting the boundary.

**Evidence:** GCC 14.2 / C++20, warnings-as-errors and UBSan. The original Equipment.cpp (blob `ee1b689d1ded81f8525f04fb780a8f0573b225b3`) failed the synthetic aggregation oracle; the fixed production source passes all **7,776 configurations**, covering each of five slots empty or containing one of five fixture items and checking all four statistics (31,104 aggregate comparisons). Only the catalogue lookup is substituted; production Equipment, ItemDefinition, StatBlock and their headers were reconstructed from GitHub, with original blob hashes verified. The synthetic catalogue is linked only in this standalone test target and does not modify authored item data. The corrected source and test blobs are `7bd01b8111bc48bd20a1c4661083576d4b82b7d8` and `5be5d2c557ff7caf14c2c66aa89887c7b27aee2b`. Standalone command:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc src/Equipment/Equipment.cpp src/Item/ItemDefinition.cpp src/Stats/StatBlock.cpp tests/EquipmentIntegerLimitsTests.cpp -o equipment-limits
./equipment-limits
```

Registered a separate headless CTest executable so the test catalogue cannot replace the real game's database. Full checkout still fails DNS; full CMake, real-catalogue EquipmentStatsTests, Windows and integrated gameplay remain unverified. Cross-category cancellation (equipment/status subtotals clamp before Player combines them), reward multiplication and actual save/reload remain outstanding. ENG-005 stays partial. Preserve #52 order 1/2 and #53 scope; do not change World.cpp while #60 owns it. No CI or release changes.


## Follow-up: preserve cross-category cancellation (14 December)

Reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, #50 roadmap/work order, eleven open PRs including Burger's #51 proposal, and the two standalone issues (#52/#53). Checked sibling changed paths for the production and test files; no overlap with the proposed worldbuilding or other runtime slices. #62 was mergeable before this increment.

**Decision:** The previous Player calculation widened only after equipment and status totals had each been clamped. For example, base 1 + two INT_MAX equipment bonuses + one INT_MIN effect should be INT_MAX, not zero. Keep the existing clamped subtotal APIs for presentation and other callers; expose wide read-only subtotals and combine base, equipment and effects once before applying the existing zero combat / one health floors and INT_MAX ceiling. Invalid stat identifiers still return zero. Combat-style bonuses still apply after these floors, as before. The wide range proof assumes up to eight equipment slots and three distinct effect types; revisit if either domain expands. No balance values or save format changes.

**Executed evidence:** The new production arithmetic header and exact StatType header were compiled in an isolated harness with GCC C++20, warnings-as-errors and UBSan; **1,296 valid boundary cases and two invalid-stat checks passed**. The test uses wide synthetic subtotals and an independent conditional oracle. Header blob `a1a8f015c13ef1470747d0dd3e8c865172a48498`, StatType blob `5540cdae51257dc4a26b9486db38c58dea7c0f78`. Run from the repository root: `g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc tests/PlayerStatTotalTests.cpp -o player-stat-total && ./player-stat-total`. The committed test uses the repository include path instead of the local sibling-header include. Added wide-subtotal assertions to the existing equipment/status suites; these new assertions and the Player wiring are not compiled or executed in this run. Direct GitHub checkout still fails DNS. The CTest registration and full build remain unverified.

**Status:** ENG-005 remains partial; reward caller arithmetic, full source build, actual save/reload, combined River Crossing, and native Windows acceptance are open. Do not alter World.cpp independently of #60. No CI changes, paid credits, release or deployment.
