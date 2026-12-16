# River Crossing · From Mara to the Cinder Warden

16 December 2026 · Phase 2 · [Game plan](RIVER_CROSSING_REVIEW_2026-12-16.md)

## What changed

A real Ashfang kill left Fangs at the Gate at zero. The death handler looked for NPC, but Monster and NPC are separate entity classes. The first processed death now forwards the defeated monster's type to the killer's quest journal. The journal still requires the right active objective and matching monster. The same fix enables Heart of the Ash. Players already on these quests can continue with new kills. Past kills cannot be reconstructed from an old save.

The active Warden objective now recommends supplies, and the H guide suggests selling spare shields while keeping one equipped. After completing the catalogue, H shows River Crossing complete. Enemy statistics, prices, XP, reward values and save version 14 are unchanged.

## Play the route

1. Talk to Mara before gathering. Accept Gathering Basics and Mining Basics. Gather ten normal logs, five copper ore and three tin. Make planks and a shield at the table, then smelt bars and forge a bronze sword. Equip both, bank the spare logs and return to Mara for the two quest rewards.
2. Buy food. Defeat the practice creature, deposit an item after the victory and return to Mara.
3. Accept Tracks in the Ash from Mara, speak to Sera Flint and claim 15 coins from Mara.
4. Accept Shield or Shelter from Torren Ash before crafting another shield. Withdraw two logs and craft at the table. Choose Torren for 25 coins or Nessa Thorne for three cooked meats.
5. Accept Fangs at the Gate from Sera. Defeat three Ashfangs. Respawns count. Return to Sera for five cooked meats.
6. Accept Heart of the Ash from Mara. Prepare for a much longer fight. One tested route gathered 15 more logs, made ten more shields and sold the unequipped shields to fund healing tonics. This is one viable strategy, not a quest requirement.
7. Defeat the Cinder Warden. Choose Mara for 75 coins or Brann Deepwell for two steel bars. Visit Mara again if you chose Brann. Save, reopen the character and check the journal.

## Reproduce the evidence

Build the content tools, then run from the repository root. The command creates isolated temporary saves. No existing save path is accepted.

```powershell
./build-release/EmbervaleEconomyReport.exe --replay-river-story --world content/worlds/river-crossing.blockout.json
ctest --test-dir build-client -R RiverStoryReplayTests --output-on-failure
```

The [story replay](../../../src/Tools/StarterJourneyReplay.cpp) starts with an unfunded character. It branches from the saved tutorial return, then repeats one route from a separate save after the starter death and recovery exercise. The fifth route tests recovery before the story, not a death during the Warden encounter. All paths use gameplay commands and Aggressive style for the story fights. Each checks individual Ashfang credit, reward quantities, duplicate-claim rejection, return to town, canonical save round-trip and six completed quests after reload.

| Shield reward | Final reward | Starting checkpoint | Story ticks | Tonics bought / left | Return HP |
|---|---|---|---:|---:|---:|
| Torren | Mara | Tutorial return | 2,640 | 9 / 0 | 23 |
| Torren | Brann | Tutorial return | 2,665 | 9 / 0 | 23 |
| Nessa | Mara | Tutorial return | 2,731 | 8 / 0 | 26 |
| Nessa | Brann | Tutorial return | 2,756 | 8 / 0 | 26 |
| Torren | Mara | After recovery | 2,640 | 9 / 0 | 23 |

The ordinary paths took 604 tutorial ticks plus 2,640–2,756 story ticks. At 600 ms per tick, that is 32:26–33:36 of simulation. The run omits human decision time, dialogue reading and wrong turns. The branch reload restarts world RNG. One fixed seed demonstrates feasibility, not difficulty across the player population.

## Next playtest

Windows verification passed 140/140 client checks and 110/110 standalone headless checks, including RiverStoryReplayTests in both. The extracted executable matched the build. Default, recovery and temporary startup passed using dummy video and audio. ZIP SHA-256 `f53c9888a6888cf686be46f07d5fce333570376e5b71c85cebc294cdb6399118`.

Every successful route exhausted its tonics. A preliminary route with 13 cooked meats and no tonics died with the Warden at 43 HP. Test players who rely on quest rewards, use other styles or miss the shop hint. Measure how much time is spent making shields versus exploring. Check death during the final fight, recovery under enemy pressure, and an interrupted save before reward selection. Keep the original map for comparison during the next navigation pass.
