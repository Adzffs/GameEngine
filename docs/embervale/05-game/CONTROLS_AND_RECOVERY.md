# Controls and save recovery

**River Crossing · Windows character branch · 11 December 2026** · [Build from source](../06-development/GETTING_STARTED.md) · [F4 and appearance](../06-development/CHARACTER_APPEARANCE_2026-12-10.md)

## Start a session

Choose **one** way to start. Close any saved session before starting another for the same character. With the game closed, back up the **whole saves folder**, including the `.save` and `.save.look` files.

| Goal | Extracted Windows package | Configured Windows checkout |
|---|---|---|
| Create or continue the River Crossing character | `Play Embervale.cmd` | `Play-RiverCrossing.cmd --custom-character` |
| Try equipment on a fresh character without saving | `Try without saving.cmd` | `Play-RiverCrossing.cmd --character-playtest` |
| Try the ordinary fresh route without saving | See source instructions | `Play-RiverCrossing.cmd` without arguments |

**If your character looks missing**, check the launcher first. Running `GameEngine.exe` alone starts the development world and a different save. The saved River Crossing launcher selects `saves/river-crossing.save` under the package or checkout. Different extracted folders can hold different characters. Avoid moving individual files between them.

**If the character is already open**, close the other game and choose **Retry**. **Try without saving** starts a separate temporary character. A zero-byte `.lock` file can remain after exit. Leave it in place.

## Recover a character

These instructions apply to [the 11 December Windows package](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#packaged-replay). Extract it into a fresh folder. The 10 December build lacks these protections.

1. Close every copy of the game. Back up the entire original `saves` folder, including `.tmp`, `.bak`, `.retained`, `.look` and `.look.pending` files. Work on a copy inside the new installation.
2. Start **Play Embervale.cmd**. It checks a committed backup if the main save is missing. If a character cannot load, exit and keep every file.
3. Run **Recover Embervale.cmd**. Choose a listed backup or interrupted file. Prefer a usable committed backup. A temporary file can contain an unfinished checkpoint. The launcher checks your choice and writes only to a new character slot.
4. Run **Recover Embervale.cmd** again and press **P**. Check your position, inventory, quests and appearance. Keep using this launcher for the recovered character. **Play Embervale.cmd** continues to use the original slot.

If the recovered slot already exists, the launcher offers to play it. To preserve multiple alternatives use the [command-line instructions](../06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#recovery-from-the-command-line) with distinct destinations. A damaged or pending appearance can leave a recovered player in the default outfit. Keep the original files.

## First visit

1. Speak to **Mara Vale** near (14, 25). Accept Gathering Basics and Mining Basics before collecting for quest credit. Press **H** to check your plan.
2. Use normal trees. One log provides the wood for the first sword. Two cover both sword and shield. Mara’s gathering task counts ten normal logs gathered while active. You can finish gathering later.
3. Three copper and three tin cover the sword’s bars. Mining Basics asks for five copper. Use the table and furnace in the workshop yard east of the river. Keep a plank for the sword. The shield is optional.
4. Keep both starting tools. If you sold them, the [tested recovery route](../06-development/playtest-research-2026-12-10/starter-journey.md#j2-when-the-tools-are-gone) depends on an available side reward.
5. Leave two empty bag slots before fighting the first Mossling and check the actual inventory afterwards. The guide can report loot when none arrived. Deposit an item at the bank **after** the fight. Finish Gathering Basics and speak to Mara again, even if you claimed the reward earlier.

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

Fresh/imported-world persistent play requires an explicit save. Autosave normally
checkpoints every 60 seconds and retries transient failures every ten seconds. Failure text
stays visible until success, positioned above open bank/station/shop/help panels.

If the file changes outside the game, automatic saves pause. Close the game and choose **Save a copy and exit** to keep your live progress in `saves/river-crossing.save.recovered.save`. The original appearance stays with the original slot. Use **Recover Embervale.cmd** to play the separate copy. An occupied destination blocks the copy and returns you to the game.

If shutdown cannot save, **Return to game** is the Enter/Escape default. Restore
the writable save location or finish crafting/free bag space, then retry.
**Exit without saving** discards changes since the last successful checkpoint.
The process reports unsuccessful final saving. Temporary no-save playtests
do not create player saves.
