# Inventory stack alias safety — 2026-12-14

## Scope and decision

Part of [River Crossing milestone #52](https://github.com/Adzffs/GameEngine/issues/52), roadmap order 1 (protect progress), QA-002 and the crafting/inventory integrity foundation. ENG-005 remains partial; no milestone is completed here. Baseline: character workshop `aad4cfaa9417199308292e3c44545c8e47769544`, default master `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed eleven open PRs (#50, #51, #54–62) and issues #52/#53; all nine sibling changed-path lists checked plus #51, no overlap with this increment. #51 is proposed worldbuilding and is not modified.

The stack transaction helper previously rejected equal starting pointers but not overlapping subspans. Simulating two snapshots and copying both back can overwrite a removal with a destination update. A cursor reference that aliases a slot has the same independence problem. Existing crafting shift-transfer caller splits one array into **adjacent disjoint** inventory/crafting subspans; the current caller does not demonstrate a reachable gameplay exploit. This is a defensive API invariant for future UI, tools and multiplayer work, not a change to gameplay rules or an emergency recovery implementation.

Reject any overlapping transfer or in-span cursor before copying. Address equality checks avoid ordering unrelated pointers; contiguous ranges overlap if either nonempty range's first element is in the other. Adjacent subspans and a cursor elsewhere in the same allocation remain supported. No changes to item definitions, prices, save schema, networking, UI or CI.

## Evidence

An isolated C++20 fixture using a minimal slot stand-in and a model of the existing transfer copy/commit sequence reproduced seven coins becoming fourteen when the source and destination overlap. With the proposed exact guard functions, 784 pairs of subspans (including empty ranges and both directions) and 168 cursor/range combinations passed against an independent index-based oracle, each also checked against separate storage. The fixed transfer model rejected overlap without mutation and accepted adjacent spans. GCC with warnings-as-errors and UndefinedBehaviorSanitizer completed successfully.

The existing InventoryStackOperationsTests executable now includes regression assertions for partial, reverse, identical and nonselected-slot overlap, adjacent transfers in both directions, all five cursor-based gestures and a cursor outside the span. These added repository tests have **not** been compiled/run. The isolated model is not a substitute for the production test suite. Native GitHub checkout was retried and failed DNS resolution; source review and the fixture are the available evidence. Verify the existing CTest target, crafting interaction and authoritative transaction tests, and integrated Windows game before accepting.

## Next steps

Keep this source candidate stacked on #50; review alongside the pinned integration receipt (#61), update that receipt only after review, and rerun inventory/crafting/quest/save checks on the combined tree. Emergency gathering loaners and owner-scoped introductory combat remain open; no new map/lore/paid work is introduced.
