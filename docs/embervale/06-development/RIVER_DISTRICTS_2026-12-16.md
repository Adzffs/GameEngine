# River Crossing districts · Phase 3

Historical layout. The [later district visual build](visual-review-2026-12-16/README.md) moves banking indoors, repositions both forge services and revises paths and the quarry. See the [updated map](../../../content/worlds/river-crossing.districts.svg) when testing the current package.

Start in an empty slot in the separate Phase 3 Windows folder. Choose **Try without saving** for a temporary character. Keep the earlier playtest folder and saves intact. The new map changes terrain under some old positions, and migrating a character between maps has not been tested.

## Finding your way

Open **River Crossing.svg** beside the game. Its markers come from the shipped map. Hover for names and tile coordinates. North is up.

| Area | Landmark | What to do |
| --- | --- | --- |
| Village | Red banners at Mara's hall (14, 25) | Take both gathering quests before collecting anything. |
| Bank | Blue banners above the chest (33, 27) | Talk to Elia to the east of the chest. |
| Logging trail | Green banners near Nessa (16, 51) | Look for normal trees near (8, 55) and (12, 58). Use the bright lime dots on the map for starter logs. |
| East watch | Purple banners near Sera (80, 24) | Cross the northern timber bridge and follow the road northeast. |
| Forge and quarry | Rust banners near Brann (80, 54) | Find Torren west of Brann. Head southeast from Brann for ore. The southern bridge leads back to the logging trail. |
| Broken rings | Stone arcs beyond the quarry | Look for Ashfang at (84, 82). Prepare for the Cinder Warden at (93, 92). |

The [six-quest walkthrough](RIVER_CROSSING_STORY_2026-12-16.md) still applies. The map has 11 enterable buildings and 238 placements including 225 gathering nodes. The added buildings serve as landmarks with unfurnished interiors. Villagers and monsters use static artwork. No new quests, enemy stats or save format changes are included.

## Reproduce the playtest

Use a Windows client build with content tools, tests and SDL enabled. From the repository root, replace `build` with the build directory.

```powershell
build/EmbervaleWorldValidate.exe content/worlds/river-crossing.districts.json
build/EmbervaleEconomyReport.exe --replay-river-story --world content/worlds/river-crossing.districts.json
ctest --test-dir build -R "RiverDistrictStoryTests|RiverStoryReplayTests|MiningGraphicsTests" --output-on-failure
python tools/package_character_playtest.py build Embervale-Phase3.zip --districts
```

The packager copies the districts snapshot into the launcher's usual map location inside the ZIP. Omit `--districts` to package the original map. Neither command edits the source maps. Both maps share the updated rendering code.

## Replay findings

| Shield reward | Final reward | Story ticks | Tonics used | HP on return |
| --- | --- | ---: | ---: | ---: |
| Torren | Mara | 2,659 | 9 | 23 |
| Torren | Brann | 2,684 | 9 | 23 |
| Nessa | Mara | 2,751 | 8 | 26 |
| Nessa | Brann | 2,776 | 8 | 26 |
| Torren after recovery | Mara | 2,659 | 9 | 23 |

All five deterministic routes completed six quests. The ordinary story segments took 19–20 more simulation ticks than on the original map. Every route exhausted its tonics. Human navigation time, audio and difficulty still need a hands-on playtest. Check whether first-time players can find normal trees among the higher-level trees and recognise the stone rings before entering combat.
