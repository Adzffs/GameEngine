# Reward draw range validation — 30 December 2026

## Scope and coordination

Issue #52 (River Crossing), GAME-004 / GAME-005 / QA-002. Master remains `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed master and the current #88 roadmap/backlog, eight default-branch commits, all 34 open PR summaries and changed-path inventories (focused on gameplay/loot ownership), and both open issues (#52 and #53). Burger's #51 remains proposed lore and is untouched. The frozen acceptance run remains higher priority but native Git checkout again fails DNS. This independent gameplay integrity improvement is based directly on #74 at `0fdd9ed1bf73c2479ea2621643157d98cd336eb1` to avoid depending on unrelated #88 map changes; the original reward implementation and test blobs match the #88 candidate. No drop-rate, item, quest, map, save schema or combat tuning changes.

## Finding and decision

`RandomSource::NextIntInclusive` promises an inclusive range, and the production SeededRandom uses standard uniform integer distribution. However, RewardTableRoller only rejected nonpositive quantities and implicitly rejected selections above the total. A faulty injected source could return a positive quantity outside an authored range or a nonpositive selection that incorrectly awards the first weighted entry. This is defense in depth against an invalid internal RNG implementation or test double, not evidence of a current production RNG defect or player exploit.

Validate guaranteed quantities, the weight draw and the selected quantity against the exact requested intervals. Return the existing empty-bundle failure result immediately, discarding any already prepared guaranteed rewards. No retry, clamping, extra draws or mutation. Correct RNG streams preserve selection, ordering, quantities and draw count. Keep existing duplicate-merge overflow checks and failure semantics; no new RNG implementation.

## Evidence

Native Git ls-remote failed DNS. Reconstructed ten actual reward/interface source files and TestSupport.h; each matched its original Git blob SHA. Compiled the exact new regression block with actual RewardTable.cpp and RewardTableRoller.cpp, using the existing SequenceRandomSource and SameRewards helpers and a minimal item-identity fixture instead of the full ItemDatabase dependency graph. Only valid item IDs are supplied to this fixture. GCC 14.2 C++20, -Wall -Wextra, UBSan with -fno-sanitize-recover=all. Original code failed 15 of 70 assertions (nine invalid bundles accepted, six continued drawing); corrected code passed all 70 assertions at -O0 and -O2 (140 assertion executions). Thirteen invalid scenarios include integer extremes and positive quantities outside authored intervals; twenty valid scenarios cover every weight and the inclusive quantity endpoints. Corrected roller blob: `970e27a7e130aa72c1cb3c3fe8471484e7b8dd5c`. Permanent cases added to the existing RewardTableTests executable source. Full RewardTableTests, actual item catalogue, integrated game, Windows and human acceptance remain unverified.

## Roadmap and next actions

GAME-004/005 and QA-002 remain in progress; GAME-006 and REL-002 acceptance pending; ENG-002 remains in progress with native execution blocked here. First run the existing RewardTableTests and MonsterLootIntegrationTests on a real checkout, then frozen native baseline and consolidated candidate separately. Verify continuous earned sword and shield journeys (#79/#80) and clean Windows installation/recovery. Integrate the narrowly scoped patch alongside other #74 children only after review. No new canon, paid credits, CI settings, master merges, deployment or announcements.
