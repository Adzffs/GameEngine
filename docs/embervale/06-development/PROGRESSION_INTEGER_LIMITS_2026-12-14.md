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
