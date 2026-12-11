# Fresh-player profile

**10 December 2026** · GAME-001 · [Launch matrix](../06-development/GETTING_STARTED.md#5-understand-saves-and-development-boosts) · [First visit](CONTROLS_AND_RECOVERY.md)

The table below describes an ordinary new fresh character. The temporary equipment test adds a wooden shield. The [character menu](CONTROLS_AND_RECOVERY.md#start-a-session) starts a fresh player only in a confirmed empty slot. Continue resumes the selected character. Keep a single session open for that path.
Human pacing and a full independent visit still need review.

## Starting state

Use the fresh-player profile to author and assess the starter journey without
the development character's initial XP grants or developer weapon.

| State | Fresh character |
|---|---|
| Attack, Defence, Woodcutting, Mining, Smithing | Level 1, 0 XP each |
| Inventory | One bronze axe and one bronze pickaxe |
| Equipment, bank, coins and food | Empty; no developer godsword |
| Health | Full normal health: 100 under the current player stat rules |
| Running | Off; stamina full at 100 |
| Combat style | Accurate, the normal starting style |
| Tutorial | Meet Guide; neither completed nor skipped |
| Quests | Catalogue initial availability, zero progress, no claimed rewards |
| Known recipes | Bronze bar, wooden planks, wooden shield, bronze axe, bronze pickaxe, bronze sword |
| Location | The selected world's player spawn; `(0,0)` in compiled starter content |
| Progression | Existing gameplay XP/reward rules; no initial development XP grants |

This preserves the engine's existing health, tutorial, recipe and quest defaults.
The profile itself does not change enemies, rewards, shop prices or travel. The bronze tools
allow the existing woodcutting/mining and tutorial production loop to begin.

## Launch the game

From the repository root on Windows:

```powershell
.\build-client\GameEngine.exe --profile fresh
.\build-client\GameEngine.exe --world path\world.json --profile fresh --no-save
```

A fresh launch has no implicit player save, even with the compiled world. Each
temporary run begins again from this starting state. Studio's **Play this draft**
now defaults to **Fresh player**, with a **Development** option next to the button.
Both Studio options use temporary progress and a private validated world copy.

To deliberately keep progress, select a separate save:

```powershell
.\build-client\GameEngine.exe --world path\world.json --profile fresh --save saves\river-crossing-fresh.save
```

Choose a new filename for a new persistent character. If a valid selected save
already exists, its skills, items, quests, tutorial and other progression are
restored. The profile controls missing-save/new-character initialization; it
never resets an existing character. An invalid save fails through the existing
load path instead of being replaced with a fresh character.

## Development and compatibility

An ordinary unpackaged build retains the development profile and save when started without arguments. A packaged playtest opens character selection. Use `--compiled-world --profile development` to select the configured skill XP grants and developer equipment for a new development player. `--no-save` can make that development run temporary too.

Fresh initialization is a distinct `PlayerInitializationMode::FRESH_START`.
The existing `EMPTY` mode remains dedicated to reconstructing saves. The selected
new-character mode is passed through launch options, engine configuration, World,
EntityManager and missing-save creation in the persistence lifecycle. The engine
only grants development equipment for a newly created development character.

No global development switch is changed. No profile field is added to player
saves or world snapshots; their formats are unchanged. Existing saves preserve
their own state regardless of the selected new-character profile.

[Implementation and deferred acceptance](../06-development/FRESH_PLAYER_PROFILE_2026-11-19.md).

## First upgrade budget

The starter-economy revision prices a Wooden shield at twenty coins, matching the
combined Gathering Basics and Mining Basics rewards. The existing crafting route
for one Bronze sword and one shield needs two normal Logs, three Copper ore and
three Tin ore, leaving one plank. The [economy record](../06-development/STARTER_ECONOMY_2026-11-19.md)
sets the material budget. [Scripted timings](../06-development/playtest-research-2026-12-10/validation.md) and uncoached player times are separate measures. First-time human pacing is still open.

The next-step card and **H** guide now show recipe-derived material counts,
equipment/tool instructions and destinations from the loaded map. Left-clicking
the card opens the plan. Sword preparation needs three Copper/Tin pairs and three
Bronze bars; the equipment lesson requires the Bronze sword. Banked and processed
materials are recognised, with withdrawal instructions before use. The shield
remains optional. [Journey implementation and reference simulation](../06-development/STARTER_UPGRADE_JOURNEY_2026-11-19.md). The current prompt can advance after one log even though Gathering Basics needs ten. See the [quest, tool and capacity cases](../06-development/playtest-research-2026-12-10/starter-journey.md) before using this route as an acceptance test.

After completing or skipping the tutorial, the objective card recommends a quest
from the current journal: ready rewards first, then accepted work, then an
available story lead before optional unstarted basics. H opens its full details;
hovering a Quest-tab row previews that quest's rules and reward choices. Guidance
does not accept or complete tasks for the player. [Quest continuity](../06-development/QUEST_CONTINUITY_2026-11-19.md).
