# Controls and save recovery

**16 December district build.** Start in a separate folder with an empty slot or **Try without saving**. Keep older saves separate. Click the current objective or press **H** for the longer plan. Look for blue banners east of Mara. Enter **BANK** at (33,25) and click the teller or counter at (33,21). Choose 1, 5, 10 or all. Select an item on the right to deposit or on the left to withdraw. **Deposit bag** moves eligible items. Type to filter, use Backspace to edit and Esc to leave. The furnace and workbench stand either side of **FORGE**. [See the route and windows](../06-development/visual-review-2026-12-16/README.md).

**River Crossing · Windows character branch · 11 December 2026** · [Build from source](../06-development/GETTING_STARTED.md) · [F4 and appearance](../06-development/CHARACTER_APPEARANCE_2026-12-10.md)

## Start a session

Close any saved session before opening the same character elsewhere. Back up the **whole saves folder** while the game is closed. Keep the original installation until you have checked the copy.

**Which version are you using?** The [new menu](../06-development/RIVER_CROSSING_LAUNCHER_2026-12-11.md) is in source review. The earlier `Embervale-Save-Safety-Windows.zip` still uses **Play Embervale.cmd** for saved play. Opening its executable directly starts a separate development character.

| Goal | New launcher | Configured Windows checkout |
|---|---|---|
| Create or continue | Open `GameEngine.exe` or `Play Embervale.cmd` in the new package layout | `Play-RiverCrossing.cmd` |
| Play a fresh character temporarily | Choose **Try without saving** | Choose the same option |
| Try the equipment test with a shield | `Try without saving.cmd` | `Play-RiverCrossing.cmd --character-playtest` |

Select **Slot 01** for `saves/river-crossing.save`. Slots 02 and 03 use separate files. Check the outfit, position and tutorial step before choosing **Continue**. **New character** saves immediately. Press **F4** to change your look later. Saves belong to the folder you opened.

Use the mouse or **1–3** to select a slot. **Up**, **Down** or **Tab** moves through actions. **Enter** selects, **R** opens recovery, **F5** refreshes and **Esc** goes back or exits. If the character is busy, close its other session, refresh and select it again. Leave the small `.lock` file in place.

## Recover a character

**New menu** — Close the game and back up the entire saves folder. Work on a copy. Choose the original slot. **Restore and continue** restores a verified committed backup when the primary is missing. For a separate copy choose **Recover**, select a readable source and then **Recovered slot**. Use that row to resume the copy on later visits. Check location, inventory, quests and appearance. An interrupted write may be incomplete. The date is a file modification time in UTC.

**Earlier save safety ZIP** — The following numbered steps apply to [the previous Windows package](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#packaged-replay). The 10 December build lacks these protections.

1. Close every copy of the game. Back up the entire original `saves` folder, including `.tmp`, `.bak`, `.retained`, `.look` and `.look.pending` files. Work on a copy inside the new installation.
2. Start **Play Embervale.cmd**. It checks a committed backup if the main save is missing. If a character cannot load, exit and keep every file.
3. Run **Recover Embervale.cmd**. Choose a listed backup or interrupted file. Prefer a usable committed backup. A temporary file can contain an unfinished checkpoint. The launcher checks your choice and writes only to a new character slot.
4. Run **Recover Embervale.cmd** again and press **P**. Check your position, inventory, quests and appearance. Keep using this launcher for the recovered character. **Play Embervale.cmd** continues to use the original slot.

If the recovered slot already exists, the launcher offers to play it. To preserve multiple alternatives use the [command-line instructions](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#recovery-from-the-command-line) with distinct destinations. A damaged or pending appearance can leave a recovered player in the default outfit. Keep the original files.

## First visit

1. Speak to **Mara Vale** near (14, 25). Accept Gathering Basics and Mining Basics before collecting for quest credit. Press **H** to check your plan.
2. Use normal trees. One log provides the wood for the first sword. Two cover both sword and shield. Mara’s gathering task counts ten normal logs gathered while active. You can finish gathering later.
3. Three copper and three tin cover the sword’s bars. Mining Basics asks for five copper. Use the table and furnace in the workshop yard east of the river. Keep a plank for the sword. The shield is optional.
4. During training the new build protects your last usable axe and pickaxe. You can bank them or sell spares. Follow the guide to find a missing tool. If you sold both in an older version, the [tested recovery route](../06-development/playtest-research-2026-12-10/starter-journey.md#j2-when-the-tools-are-gone) depends on an available side reward.
5. Leave two bag slots free before fighting the first Mossling. Check your bag after the fight. If it filled during combat, a reward can fail. Deposit a spare item at the bank **after** the fight. Finish Gathering Basics and speak to Mara again, even if you claimed the reward earlier.

The new quest counters show **Accept** before you start a quest, a count while it is active, **Claim** when the reward is ready and **Paid** after collection. Crafting or banking materials preserves credit. For **Shield or Shelter**, finish Tracks in the Ash and accept the quest from Torren before crafting the shield.

## Controls

| Context | Control | Behavior |
|---|---|---|
| World | Left click | Move or interact |
| World | Right click | Resolve the current object and open its actions |
| World | R | Toggle walking/running when gameplay owns the keyboard |
| World/stations outside bank | H | Open help |
| Help | Enter, Space, Escape, H or click | Dismiss the overlay without a world action |
| Dialogue | Tab / Shift-Tab, Down / Up | Select next / previous control; > identifies focus |
| Dialogue | Enter / Space | Activate selection; initial focus prefers Continue/Close or an authored choice |
| Dialogue | Escape | Queue authoritative close, or dismiss terminal text locally |
| Bank | Text / Backspace | Filter / delete search; h is literal text |
| Panels | Escape | Close the top help/context menu, dialogue/shop/station, or side panel |
| Character mode | F4 | Open appearance when the world is available. Apply commits the look. Escape, F4 or Cancel discards the draft. |
| Temporary equipment test | F7 | Toggle trouser length outside the appearance panel |
| Anywhere | Ctrl+Q or window close | Attempt normal guarded shutdown |
| Audio | F8, F9 / F10 | Mute, lower / raise effects volume |
| Art comparison | F6 | Toggle current world art |

Dialogue stays locked while its command awaits the server; **Waiting for server...**
explains the 600-ms tick delay. Rejection unlocks the same node safely. Escape
preserves queued/in-flight crafting work; shop closure respects its in-flight guard.
Queued station mouse-close and bank Escape cases now pass the [Windows verification](../06-development/WINDOWS_USABILITY_2026-11-20.md).

Losing focus cancels an unfinished crafting drag/context menu. It does not pause
the authoritative world or discard accepted commands. Inventory, crafting and
bank item selection still need wider keyboard access; fonts remain fixed-size.

A queued conversation or another higher-priority interaction can interrupt the editor and discard unapplied changes. Finish the interaction before editing. Apply saves a persistent look immediately. Gameplay progress uses separate checkpoints.

## Saving and closing

Choose a saved slot in the menu or supply an explicit save for fresh or imported command-line play. Autosave normally
checkpoints every 60 seconds and retries transient failures every ten seconds. Failure text
stays visible until success, positioned above open bank/station/shop/help panels.

If the file changes outside the game, automatic saves pause. Close the game and choose **Save a copy and exit** to keep your live progress in a file ending in `.recovered.save`. For Slot 01 this is `saves/river-crossing.save.recovered.save`. The original appearance stays with the original slot. Open **Recover** for the matching slot to play the separate copy. If a conflict occurs inside an already recovered character, the nested copy needs an explicit `--save` path. An occupied destination blocks the copy and returns you to the game.

If shutdown cannot save, **Return to game** is the Enter/Escape default. Restore
the writable save location or finish crafting/free bag space, then retry.
**Exit without saving** discards changes since the last successful checkpoint.
The process reports unsuccessful final saving. Temporary no-save playtests
do not create player saves.
