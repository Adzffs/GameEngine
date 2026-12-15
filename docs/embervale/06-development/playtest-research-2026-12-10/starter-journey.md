# Make Mara’s advice match what a player can do

[Research index](README.md) · [Starter journey rules](../../../../src/Tutorial/StarterJourney.cpp) · [Quest definitions](../../../../src/Quest/QuestDefinitionDatabase.cpp) · [Shop prices](../../../../src/Shop/ShopDefinitionDatabase.cpp)

**11 December follow-up** — The [launcher and starter candidate](../RIVER_CROSSING_LAUNCHER_2026-12-11.md) implements the first J1–J3 changes. The reproductions below describe the earlier build. Repeat the short and prepared routes on the new package before closing these findings.

## J1. One log or ten

**Reproduced.** Talk to Mara, accept both basic quests and gather one normal log. The main prompt directs the player to make planks. Follow it, craft the first sword, defeat the Mossling and make a new bank deposit. The guide sends the player back to gathering at **1/10**. The help panel opened with **H** lists the totals, but the decision to leave the trees happens on the main view.

**Inspected.** [World](../../../../src/World/World.cpp) advances the meeting step on a live conversation even before a quest is accepted. The material plan checks what the player owns, including the bank, equipment and relevant crafting inputs or outputs. The journal counts qualifying actions while a quest is active. Those are useful, distinct rules.

| Goal from a fresh character | Normal logs | Copper | Tin | Meaning |
|---|---:|---:|---:|---|
| Craft the first sword | 1 | 3 | 3 | Raw materials needed if starting with no crafted parts |
| Craft both sword and shield | 2 | 3 | 3 | Total including the first sword |
| Finish Gathering Basics | 10 | 0 | 0 | Normal logs gathered after acceptance. Pays 10 coins. |
| Finish Mining Basics | 0 | 5 | 0 | Copper gathered after acceptance. Pays 10 coins. |

The same log can advance the quest and be used for planks. Consuming or banking it does not erase the gathering event. Mining Basics pays separately. Gathering Basics is required to finish the current tutorial. The [economy replay](../../../../src/Tools/EconomyReportMain.cpp) prepares ten logs and five copper early. It can pass while the one-log route still surprises a player.

### Proposed guidance at the point of choice

| Current state | Example main instruction | Detail shown beside it |
|---|---|---|
| Spoke to Mara but skipped acceptance | Talk to Mara to start Gathering Basics. | You can craft now. Quest credit starts when you accept. |
| One credited log, no crafted parts | Make planks for your sword, or keep gathering. | Sword wood ready · Mara 1/10 · One more log for a shield |
| Three credited copper, three tin | Smelt bronze at the furnace. | Sword ore ready · Mining Basics 3/5, if active |
| Material in storage | Withdraw the item at the bank. | Show what is carried and what is stored. |
| Quest ready | Collect your reward from Mara. | Show the reward and whether the other quest is still active. |
| Already paid before the fight | Return to Mara to finish the lesson. | Reward already claimed. |

Derive both the compact guide and H panel from the same state. Keep the choice to return later. Preserve the requirement for a **committed deposit during the bank step** and **a live conversation with Mara at the end**. Old bank contents, an attempted transfer or an earlier reward alone must never advance those steps. See the [existing checkpoint corrections](../STARTER_COMBAT_RECOVERY_2026-11-20.md).

### Why this approach

[Final Fantasy XIV’s HUD guide](https://na.finalfantasyxiv.com/uiguide/know/know-hud/hud-name.html) separates the main scenario from the active duty list and offers objective locations. Two short lines can serve the same purpose here. [Factorio’s new-player design notes](https://factorio.com/blog/post/fff-241) explain the risk of teaching a script instead of a reusable skill. [Its later tutorial retrospective](https://www.factorio.com/blog/post/fff-342) shows the value of testing what happens when players depart from the anticipated sequence.

[Andersen and colleagues, CHI 2012](https://grail.cs.washington.edu/wp-content/uploads/2015/08/andersen2012tio.pdf) studied over 45,000 players across three games. In Foldit, contextual help increased play time by 16% and progress by 40% relative to front-loaded instructions. The other two games saw no such effect. This supports testing a prompt at the first log. It provides no estimate of the improvement Embervale will see.

**Pass conditions.** Run with neither quest, each alone and both. Test acceptance after collecting wood, oak and willow, withdrawing existing materials, crafting first, reward already paid, full inventory, interrupted dialogue and a reload before each turn-in. Ask a fresh player what they can craft, what Mara still needs and whether they may leave now. Check that duplicate turn-in commands never pay twice. For **Shield or Shelter**, surface the crafting objective before the player spends materials. Check the separate case where a shield was crafted before acceptance.

## J2. When the tools are gone

**Reproduced.** Sell the starting bronze axe and pickaxe to Mara. The player receives 10 coins for each. Either replacement costs 25. [ToolHint](../../../../src/Tutorial/StarterJourney.cpp) accepts an equipped tool of the correct family, checks for a stored bronze tool and otherwise points to the bronze tool in the bag. The test character owned neither. The instruction was impossible.

### A route back exists in the reviewed build

With both basic quests accepted, combat seed 1337, reward seed 7331 and gathering seed 9001, an additional command replay restored both tools without creating items or editing a save.

| Step | Balance | Evidence |
|---|---:|---|
| Sell both starting tools | 20 | Cannot afford either replacement. |
| Accept **Tracks in the Ash** from Mara, speak to Sera Flint at (80, 24), return to Mara and claim | 35 | The 15-coin side reward was paid by tick 151. |
| Buy and equip the bronze pickaxe | 10 | The player can mine again. |
| Gather and sell eight copper ore at two coins each | 26 | Enough to restore woodcutting. |
| Buy the bronze axe | 1 | Axe in the bag and pickaxe equipped at tick 389. |

This disproves a permanent block for **that starting state**. The guide gives no indication of the route. The same recovery cannot be assumed for a player who already spent the one-time reward or has nowhere to put it.

### Options and trade-offs

| Precedent | What it solves | What Embervale still needs |
|---|---|---|
| [Guild Wars 2 vendor buyback](https://help.guildwars2.com/hc/en-us/articles/360001969608-Recovering-Missing-or-Lost-Items) restores a sale at its original price until a map change or logout. | Immediate undo for an accidental sale. | After logout or spending the money the problem can return. |
| [Stardew Valley 1.5 lost and found](https://www.stardewvalley.net/stardew-valley-1-5-update-full-changelog/) centralises recovery of tools and quest items. | A familiar place to ask for help. | Prove ownership and prevent a second copy. |
| [OSRS Woodsman tutor](https://oldschool.runescape.wiki/w/Woodsman_tutor), documented by the community wiki, can supply missing basic tools. | Help arrives at the lesson where it is needed. | The reference does not establish how Embervale should check storage, resale or outstanding drops. |

**Proposed first change.** Ask the authoritative inventory and equipment rules which usable tool of the required family is equipped, carried, banked or recoverable. Show the exact location and action. Check skill requirements on upgrades. Protect the last usable starter tool from a sale or discard during the lesson, with a clear explanation and a way to sell surplus tools. Apply the check again when the server commits the change.

For existing stranded characters, direct the player to a bank withdrawal, a recoverable pile, an affordable purchase or the available side task as appropriate. If none works, prototype a basic loaner through Mara. A loaner needs explicit non-sale, transfer, loss, expiry, replacement and save rules. Never grant a new saleable bronze item on every conversation. Recheck a full bag, outstanding ground items, simultaneous requests and reloads. Make both a missing axe and a missing pickaxe recoverable.

**Economy control.** The separate timber loop spent 30 and returned 24 per cycle. Three cycles took a balance from 100 to 82. No profitable cycle was seen in that test. It does not cover all recipes, buyback or a future loaner. Keep prices unchanged for this issue and test the new recovery route for repeatable profit.

## J3. The missing reward

**New reproduction.** On the short sword route at seed 1337, equip the axe, gather normal logs until the intended number of free slots remains, then equip the sword again. Verify free slots before combat. Start with zero coal and no ground items. Defeat the first Mossling without consuming food.

| Empty bag slots before | Empty after | Coal gained | Ground items after | Tutorial report |
|---:|---:|---:|---:|---|
| 0 | 0 | 0 | 0 | Loot added to bag |
| 1 | 1 | 0 | 0 | Loot added to bag |
| 2 | 0 | 1 | 0 | Loot added to bag |

The [reward table](../../../../src/Reward/DevelopmentRewardTables.cpp) guarantees one coal and [rolls](../../../../src/Reward/RewardTableRoller.cpp) one extra ore with weights 60 copper, 30 tin and 10 iron. [World](../../../../src/World/World.cpp) tries to add the whole bundle atomically. Failure leaves the bag unchanged. Even when nothing arrived, the [guide](../../../../src/Tutorial/StarterJourney.cpp) said “Monster loot is added directly to your bag.” An existing log can still be deposited to pass the bank step. A successful tutorial progression check therefore misses this loss.

**Proposed first change.** Before the introductory fight, use the same capacity rules as the actual inventory. In this fixture, advise freeing two slots. Recheck on delivery, keep the all-or-nothing operation and show a message derived from the committed result. If the bundle failed, say so plainly and direct the player to the bank. Never tell them that a claim exists until it does. Keep the kill, delivery and deposit as distinct facts.

**Proposed loss prevention.** For the first lesson, offer to bank first and avoid starting a reward-bearing encounter without capacity. Decide separately whether an unexpected full bag should create a recoverable entitlement. [Destiny 2’s Postmaster](https://help.bungie.net/hc/en-us/articles/360049199931-Destiny-2-Inventory-Management-Postmaster-Vault-and-Character-Inventory) illustrates both the convenience of deferred collection and the risk of finite storage. A durable claim would need an immutable rolled bundle, an owner, a unique event, capacity and expiry rules, and one atomic handoff into the bag. Save and reload the pending state without rerolling, duplication or double collection. That is a separate persistence decision.

**Pass conditions.** Repeat the three cases with every ore outcome, stack variations, a bag change during combat and a cancelled attempt. Check UI text, inventory delta, ground count and the next tutorial objective independently. If recovery is added, replay the same claim after a crash, death and reload. Total awarded items must equal the single committed roll.

## 12 December follow-up — story-chain source audit (J4)

**Status:** source candidate against [PR 50's reviewed baseline](https://github.com/Adzffs/GameEngine/commit/aad4cfaa9417199308292e3c44545c8e47769544). Parent milestone: [issue 52](https://github.com/Adzffs/GameEngine/issues/52), roadmap order 2 / GAME-005 and GAME-007. This does not close J1–J3, verify the final Windows package or supersede the separate C1 experiment. No lore from the unapproved worldbuilding proposal is assumed.

### Existing journey after the first equipment upgrade

The following is a source inventory, not an executed story playthrough. Locations are authored homes or station tiles in the [schema-4 map](../../../../content/worlds/river-crossing.blockout.json), not guaranteed live positions or interaction tiles. All quest counts, prerequisites and rewards were checked against the [quest definitions](../../../../src/Quest/QuestDefinitionDatabase.cpp), [quest event rules](../../../../src/Quest/QuestSystem.cpp) and [recipe definitions](../../../../src/Recipe/RecipeDatabase.cpp).

| Stage | Objective and reward | Authored route and design risk |
|---|---|---|
| Tutorial return | Gather 10 normal Logs after acceptance and claim 10 coins; a live return conversation is still needed if previously paid. Mining Basics separately gives 10 coins for 5 Copper. | Mara (14,25), normal tree cluster in the southwest, bank (33,27). The short sword route needs just one normal Log and three of each ore, so equipment readiness is not quest completion. |
| Tracks in the Ash | Accept from Mara, speak to Sera, return to Mara for 15 coins. | Mara (14,25) to Sera (80,24) and back, a west/east return trip. This is a candidate narrative introduction or recovery source, not repeatable funding. |
| Shield or Shelter | After Tracks is paid, accept from Torren and craft a new shield (6 Wooden planks). Claim either 25 coins from Torren or 3 Cooked meat from Nessa. | Torren (70,51), table (73,50), Nessa (16,51). A shield already made for the prepared tutorial cannot count retroactively. Avoid sending the player across the river for wood they already own. |
| Fangs at the Gate | After either Shield reward, accept from Sera; defeat 3 Ashfangs; return for 5 Cooked meat. | Sera (80,24), Ashfang home (84,82). There is one authored Ashfang spawn, so the player will need repeat kills in this snapshot. Assess wait time, travel and food demand before adding more spawns. |
| Heart of the Ash | After Fangs is paid, accept from Mara; defeat the Cinder Warden; choose 75 coins from Mara or 2 Steel bars from Brann. | Mara (14,25), Warden home (93,92), Brann (80,54). The elite is beyond the normal starter services; the source establishes no measured fresh-character readiness threshold. |

The suggested quest selector [prioritises ready rewards and accepted tasks](../../../../src/Quest/QuestPresentationState.h) before new offers. An unaccepted basic task does not hide the story lead, but an accepted Mining Basics task can take priority. Preserve the option to finish that task; check whether players understand how to resume the story.

### Corrected source finding: available timber was ignored

The active Shield or Shelter hint previously counted finished planks and normal Logs only. At Woodcutting 5, one Oak log produces six Wooden planks; at 10, one Willow log produces eight. Both are enough for one shield. A player with either usable log was incorrectly directed to the normal trees. The same issue existed when usable alternate timber was banked. The crafting table discovers recipes through valid patterns; normal gathering also records the corresponding discovery in the world.

The [guidance candidate](../../../../src/Tutorial/StarterJourney.cpp) counts complete batches from the three current plank recipes, checks their skill gates, and distinguishes carried (including the actor's crafting session) from banked quantities. Finished carried planks take precedence; enough carried usable timber points to the table; enough owned but not carried material points to the bank; otherwise the ordinary normal-Log route remains. The instruction when conversion is needed explicitly says to cut usable timber before crafting the new shield. No item, skill, recipe discovery, quest credit or reward is granted by this advice. The first sword tutorial and its normal-Log quest are unchanged.

| Source-level regression case | Expected guide outcome |
|---|---|
| One Oak or Willow log below the recipe level | Do not count the locked recipe; normal gathering remains an option. |
| Same carried log at a sufficient level | Crafting table, with conversion instruction. |
| Enough usable alternate timber only in bank | Bank withdrawal before crafting. |
| Six carried planks, alternate timber banked | Crafting table without unnecessary conversion or withdrawal. |
| One normal Log plus two finished planks | Crafting table: four plus two covers six. |
| Any of the above before a committed shield craft | Shield quest stays active at zero credit. |

These cases were added to [StarterLessonSafetyTests](../../../../tests/StarterLessonSafetyTests.cpp). They have **not been compiled or executed** against this candidate. Source inspection confirms the existing recipe, skill and bank interfaces; native build and playthrough evidence are still required. Test actual crafting-grid discovery and withdrawal with a fresh profile as well as these presentation fixtures. This is not a general crafting planner: capacity, intermediate material losses, and non-timber recipe extensions remain separate.

### 13 December follow-up — reward capacity before travelling

The ready-to-claim hint previously directed the player to a recipient even when the complete reward would not fit. This is especially costly when the two Shield or Shelter recipients are across the river. The tutorial's Gathering Basics return had the same omission.

The candidate now uses the existing non-mutating `Inventory::CanAddItem` (same single-item capacity semantics as the actual quest payout). When no offered reward fits, it directs to the bank and clears both map NPC targets; the quest and reward details remain available. If exactly one choice fits, the hint identifies it and explicitly tells the player to bank first for the other. Both recipient targets remain available: capacity is not a choice, and the player still decides. If both fit, existing guidance is unchanged. Only the bag counts; banked items do not receive quest payouts automatically. Stack overflow is treated as insufficient capacity even with free slots. The tutorial return similarly redirects only when Gathering Basics is ready but blocked.

Added source-level regression cases to the existing starter lesson suite: a blocked single reward, recovery after freeing space, six choice capacity combinations (including a saturated coin stack), preservation of both choices when one fits, unchanged journal/inventory on repeated previews, and the tutorial return. The fixture uses actual canonical reward amounts and inventory capacity calls; the native tests remain uncompiled/unexecuted due to checkout DNS failure. This is guidance only, not a reservation, change to NPC reward authority, or a fix for a late bag change during the journey. The existing quest reward integrity candidate in PR 59 is complementary and has no file overlap. Windows integration and live turn-in/reload evidence remain open.

### Remaining acceptance and priority

1. Rebuild the pinned PR 50 baseline; repeat save safety and J1–J3 with both starter routes. The pre-existing no-tools/no-funds/side-reward-spent case remains open and must not be described as recovered.
2. Run the focused starter lesson regression on this stacked candidate and a normal first-sword replay. No change to inventory authority, prices, loot, timing or saves is intended.
3. Run a full story replay using normal commands, including early shield crafting, both turn-in choices, insufficient reward capacity, restart before payment, repeat kill pacing and a return after death. Verify exact inventory, journal, payout and next target, not just quest completion.
4. Assess C1 separately via [issue 53](https://github.com/Adzffs/GameEngine/issues/53). Do not widen to global combat tuning, new lore, region expansion or additional enemy spawns without evidence.

No master roadmap or backlog status is advanced by this source candidate. The 30–60 minute complete-visit goal in issue 52 remains a design target, not an observed duration.

[Next chapter · First-fight experiments](combat.md)


## 13 December follow-up — earned tool-recovery funding (J2)

Source candidate on [PR 55](https://github.com/Adzffs/GameEngine/pull/55), under [issue 52](https://github.com/Adzffs/GameEngine/issues/52), roadmap order 2. The earlier recovery hint skipped ready-to-claim Gathering Basics and Mining Basics even though each pays ten coins. It also suggested selling logs/ore/coal when neither bag nor bank held them.

The revised read-only guidance prefers an earned, unclaimed basic reward when a required tool cannot be found or afforded. It checks actual coin capacity; a blocked reward directs to the bank. Existing affordable purchases, stored tools, ground/recovery piles and the Tracks in the Ash route retain their priority relative to the existing branches (ready basic rewards precede Tracks). Once those routes and usable other-family tools are exhausted, the fallback checks the shop's positive sell prices and actual bag/bank holdings for normal logs, copper, tin and coal. Bag sales are previewed atomically. No automatic sale, payout, new item, price or save change occurs. A sale or claim may only contribute part of the required price; no guaranteed recovery is implied.

Added StarterLessonSafetyTests fixtures for two ready rewards, full bag, already-paid rewards, actual affordable purchase, exhausted funds, a carried saleable resource and its banked equivalent. The exhausted case is an explicitly unresolved recovery state, not proof of a permanent deadlock: combat, other rewards, or other sellable goods may still exist. A durable non-saleable loaner remains a separate gameplay/persistence decision. The source candidate does not close J2 or #52. Native tests were not run: direct GitHub checkout still fails DNS in this environment. Verify both tool families and a real old save after integration.


### 13 December follow-up — alternate-tool funding and the stranded-character contract (J2)

The previous hint directed a player with the other gathering tool straight to Mara, even when they had nothing to sell. It could also prefer a banked lower-tier tool over an equipped or carried usable tool, suggest a withdrawal into a full bag, and continue suggesting gathering rather than selling the output already held.

The updated source candidate prioritises a feasible sale of held raw materials after the existing reward routes. Otherwise it directs an equipped pickaxe to Copper or an equipped axe to normal Logs, checks capacity for one gathered item, asks the player to equip a carried usable tool, or directs them to the bank for a stored usable tool only if withdrawal fits. The hint clears unrelated NPC markers when redirecting to a non-quest destination. Existing prices, eligible sale items, quest state and inventory authority are unchanged. A sale is still only a contribution toward the price. Added fixtures for both missing tool families (withdrawal, full bag, equip, resource destination, gather capacity, sale and read-only state). These are direct guidance fixtures, not a command-driven recovery replay. Native tests remain unexecuted because GitHub checkout fails DNS resolution.

#### Proposed guaranteed recovery (not implemented or accepted)

Source constraints: [fresh players](../../../../src/Player/Player.cpp) receive one Bronze axe and one Bronze pickaxe; [the shop](../../../../src/Shop/ShopDefinitionDatabase.cpp) sells each for 25 coins and buys each for 10. [World](../../../../src/World/World.cpp) rechecks last-tool protection on committed sales and drops during the lesson, but death moves the entire bag to an expiring owner recovery pile. Equipment is not moved by that death handler. A pile can expire even if it contains the last tools. [Save data](../../../../src/Persistence/PlayerSaveData.h) version 13 already stores bank, equipment, quest and recovery-pile data; it has no emergency loan state. Do not treat a paid quest as cash or an expired pile as ownership.

Prefer two bounded changes in order:

1. **Prevent new tutorial soft locks.** Evaluate retaining one usable item per family on death only while the existing last-tool protection is active. Count usable equipped and banked alternatives; leave surplus and other death losses under existing rules. Build retained inventory and recovery bundle before mutating either. Preserve pre-existing pile contents and expiry rules, and do not convert the protection into a reward. This alone cannot recover a legacy save already missing both families.
2. **Recover legacy/exhausted saves.** Prototype a distinct, non-saleable basic loaner per tool family, issued by an explicit Mara interaction, never by the guide or automatic load. Permit a request only when no usable normal or loaned tool of that family exists in bag, equipment, bank or recoverable actor-owned state (include active crafting holdings where applicable; define the policy for ground drops before release). Recheck actor, adjacency, capacity, ownership and any outstanding request at the authoritative commit. Loaners must support the same basic gathering requirements and not improve normal tool speed; no resale, trade, crafting conversion or dismantling value. If they can be lost and reissued, verify no recoverable duplicate can coexist; prefer a return/reissue rule that cannot create extra transferable property. Normal gathered goods remain ordinary goods so the player can fund a permanent replacement. Decide explicitly whether loaners remain available after tutorial completion; a completed tutorial should not become a loophole or an unrecoverable state. No item IDs, serialization changes, artwork, loan terms or dialogue are approved by this note.

Why not issue free ordinary Bronze tools? A bought/sold ordinary tool already has a positive shop resale value; repeated grants can become an income source once protection no longer applies, or when ownership is hidden in recoverable state. A once-only flag would not guarantee recovery after a second loss. A tool-less resource node would add a new repeatable economic loop and needs separate throughput and quest-credit analysis. A non-saleable loaner with explicit ownership rules is the preferred experiment, not a proof of exploit resistance.

| Acceptance case | Required evidence |
|---|---|
| Old save, both families absent, zero funds, all three rewards paid | Recover both gathering routes without replaying rewards or adding coins. |
| Only one family missing; usable gear banked/equipped; locked higher-tier tool only | Issue only the genuinely missing usable family. |
| Full bag, pending duplicate commands, invalid NPC/session, death or reload during request | No partial grants or duplicated ownership; retry after freeing capacity. |
| Ground drop, live/expired recovery pile, crafting session, bank deposit, equipment swap | No hidden transferable duplicates; document exact ownership/expiry policy. |
| Repeated death and recovery; tutorial completion/skip; shop sale and future trading | No loaner cash-out or conversion, no permanent lock after a legitimate loss. |
| Existing v13 save and a new save with loaner state | Explicit compatibility or migration tests; preserve old saves and verify round-trip. |
| Both starter routes and normal gathering economy | Measure time to fund a Bronze replacement and confirm no boosted XP or extra reward rolls. |

Keep the loaner and death-authority implementation separate from the guidance PR, with its own focused tests and documented save compatibility. J2 and roadmap order 2 remain open until normal commands and a real save/reload demonstrate recovery; the proposed contract is not a shipped mechanic.

### 15 December — guidance for oversized legacy recovery piles

The authority candidate in [PR #60](https://github.com/Adzffs/GameEngine/pull/60) now supports incremental claims **only** for valid old piles that cannot fit in an empty bag. This companion hint detects that condition with an empty inventory preview and directs the player to a recovery trip or to bank first if no entry can fit. It does not claim a tool, promise the tool will be collected on the first trip, extend expiry, mutate the bag or change normal whole-pile guidance. The runtime behavior requires the updated #60 and #55 to be integrated together; do not accept this guidance independently as evidence of a working mechanic. Added read-only fixtures for an oversized pile with space and with a full bag. Production tests remain unexecuted due to native checkout DNS failure. See the [authority evidence](../STARTER_COMBAT_RECOVERY_2026-11-20.md). J2 remains open for expired/absent tools and no-funds saves; no roadmap status changed.

### 15 December — recover the other tool family before declaring funding exhausted (J2)

The previous read-only hint considered a live pile or ground drop only for the currently requested family. If the character needed an axe but its only remaining pickaxe was in a recovery pile, the final fallback could report no known funding source even though gathering Copper could finance an axe (and vice versa). After the existing purchase, reward, carried/banked resource and carried/banked alternate-tool routes, the candidate now uses the same owner and capacity-aware recovery preview for the alternate usable family. It directs the player to the live pile or ground position, explains that the recovered tool can fund the replacement, and preserves the existing oversized-pile trip and full-bag guidance. Invalid zero/negative quantities are not considered tools. Ground items retain their existing single-world semantics; no ownership or expiry policy is added here.

The existing StarterLessonSafetyTests alternate-funding fixture now covers both families, own and foreign piles, ground drops, oversized piles, locked upgrades, zero quantities, full bags and no mutation. Native checkout was retried and still fails DNS; these added production fixtures are not compiled or executed. This is only guidance, not a loaner, automatic recovery, new reward or economy change. J2 / GAME-004 and GAME-005 remain open for truly absent/expired tools and combined acceptance; the updated #55 must be pinned alongside #60 before the next integrated build. No roadmap completion status is changed.

**Isolated QA evidence:** copied the exact 3,085-character recovery lambda into a C++20 probe with stand-ins for the inventory, item definitions, player and guidance. GCC with `-Wall -Wextra -Werror -fsanitize=undefined` passed 32 cases (two tool families × two funding modes × eight source/capacity scenarios). The tested lambda and the published source substring have matching FNV-1a fingerprints `eba5c1ff`. Cases include own/foreign piles, ground fallback, oversized piles, full bags and zero quantities. This checks the lambda's control flow and text only, not the actual Inventory/RequirementEvaluator, complete ToolHint ordering, World integration or save/reload. The native production tests remain unexecuted.

### 15 December 2026 — make the emergency recovery route discoverable

J2 / GAME-005 / GAME-007, [#52](https://github.com/Adzffs/GameEngine/issues/52). The [#60 loaner candidate](https://github.com/Adzffs/GameEngine/pull/60) now has an explicit Mara dialogue choice, but the #55 fallback still said that no free tool was granted. It also omitted crafting-held tools and several real shop-saleable funding sources that the authority considers. Replace that dead-end with a conditional instruction to talk to Mara and choose **I have lost both gathering tools** if offered; bank spare items first when the bag cannot hold a replacement. This wording remains truthful when #55 is reviewed without #60. It is not a grant or a promise of eligibility.

Check the actor's own crafting holdings for either usable tool family before the exhausted fallback; direct players to return those holdings to the bag. Existing purchases, earned rewards, alternate gathering, and raw resource sale hints retain priority. At the final fallback, recognise recoverable coins/shop-saleable supplies, crafting supplies and other carried/banked/equipped shop-saleable items. Keep sales voluntary, do not promise that an individual sale is sufficient, and do not direct players to another actor's recovery pile or crafting inventory. This is advisory only: the authoritative #60 interaction remains the source of truth for affordability and eligibility, including expiry and the total liquidation value of holdings. The guidance intentionally does not duplicate that calculation; it may suggest an optional sale even if the player could qualify for a loan. No changes to prices, XP, inventory, quest state, map or persistence.

Design rationale: [Nielsen Norman Group, Error-Message Guidelines (14 May 2023)](https://www.nngroup.com/articles/error-message-guidelines/) recommends a constructive resolution rather than a dead-end error. Here the recovery text names the next NPC and dialogue choice, and leaves the committed outcome to the game authority.

Source and existing test fixtures updated: exhausted player, own/foreign crafting tool, alternate crafting family, own/foreign recovery funds, voluntary sale and banked supplies. These are production test fixtures, not executed evidence. Native git checkout retried on 15 December and failed DNS resolution; no C++ compile or gameplay verification. Before acceptance combine #55 with latest #60, refresh #61 pins, verify both tool families, full bags, loaner grant and refusal, equipment usability and actual save/reload, and confirm the instructions fit the HUD. J2 and #52 remain open; C1 remains next after recovery acceptance. No CI or lore changes.
