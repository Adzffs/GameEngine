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

[Next chapter · First-fight experiments](combat.md)
