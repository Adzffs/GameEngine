# Playable world candidates

## Current district playtest

[District snapshot](river-crossing.districts.json) · [District map](river-crossing.districts.svg) · [Placement review](../../docs/embervale/06-development/visual-review-2026-12-16/README.md)

Pass `--districts` to the Windows packager to use this map. It is staged under the launcher's existing blockout filename. Walk in through (33,25) to the counter (33,21). The forge yard has its furnace at (67,49) and workbench at (71,49). Use a fresh slot in a separate folder. The following geography belongs to the older blockout.

## River Crossing

[World snapshot](river-crossing.blockout.json) · [Map overview](river-crossing.overview.svg) ·
[Geography and placement plan](../../docs/embervale/05-game/RIVER_CROSSING.md)

This first flat starter blockout has two land causeways, connected service loops,
walkable building pads, a woodland, workshop, quarry and optional encounter trail.
It contains 18 resources, three stations, six named NPCs and four monster homes.
Arrival is `(5,28)`. Mara is at `(14,25)`, the bank at `(33,27)`, and the workshop
stations at `(68,50)` and `(73,50)`. The existing compiled world remains available.

On Windows, double-click **Play-RiverCrossing.cmd** for temporary fresh play. For a saved character on the character branch, use [the saved launcher](../../docs/embervale/05-game/CONTROLS_AND_RECOVERY.md).

The repository launcher builds the current checkout into a separate `build-river-crossing` directory,
sets the matching UCRT64 DLL path for that process and launches this map with a
temporary fresh character. It works from any working directory, skips test
targets, and does not update Git or select an old executable from another build.
The default toolchain is `C:\msys64\ucrt64\bin`; set `GAMEENGINE_UCRT64_BIN` when
MSYS2 is installed elsewhere. `Play-RiverCrossing.cmd --build-only` builds without
opening the game.

The current source is required: an older checkout/executable does not gain the
new map or `--profile` support simply by receiving command-line arguments.

For an already updated/built checkout, the manual command from its root is:

```powershell
.\build-client\GameEngine.exe --world content\worlds\river-crossing.blockout.json --profile fresh --no-save
```

Open the same file in Studio:

```powershell
python tools\embervale_world_editor.py content\worlds\river-crossing.blockout.json --tool build-client\EmbervaleWorldMove.exe
```

Studio defaults to **Fresh player** for **Play this draft**. Edits save to a new
sibling draft. Choose a separate map-specific save explicitly only when keeping
progress is wanted; `--profile fresh` never resets an existing selected save.

The checked-in world uses **schema 4** and the bounded `embervale.development_starter` identifier. It has a 9 × 5 workshop shell at (65, 44), an open south doorway at (69, 48) and a connected yard. Its walls affect collision. Other reserved pads are walkable. Both causeways are passable land. Regions and elevation remain separate work.

The [building record](../../docs/embervale/06-development/BUILDING_RENDERING_2026-11-19.md) explains the kit, collision and roof. Use a schema-4-capable client and editor.

## Authoring source

**To edit the playable map, open the checked-in JSON in Studio and save a new sibling draft.** The exporter is useful for comparison. It cannot recreate the later workshop by itself.

| Source | Schema | Result |
|---|---:|---|
| `EmbervaleWorldExport` | 1 | Original compiled development baseline with 20 placements |
| `EmbervaleWorldExport --river-crossing` | 2 | [Earlier layout generator](../../src/Tools/RiverCrossingBlockout.cpp) with 31 placements and no workshop shell |
| [river-crossing.blockout.json](river-crossing.blockout.json) | 4 | Playable candidate with the same placement coordinates, later terrain, actor settings fields and the separate workshop |

To inspect the older layout, use an unused filename in a shell preserving native UTF-8 output. Never redirect onto the checked-in file.

```sh
./build-client/EmbervaleWorldExport --river-crossing > river-crossing-draft.json
```

The overview is rendered directly from the checked-in terrain and placements:

```sh
python tools/render_world_overview.py content/worlds/river-crossing.blockout.json content/worlds/river-crossing.overview.svg --title "River Crossing"
```

The current canonical candidate SHA-256 is
`72c9d565ad1db11fc4e27eb8e512ef0dd23b5a902ef18da6a486a3c2ed28297f`.
The [original blockout report](../../docs/embervale/06-development/RIVER_CROSSING_BLOCKOUT_2026-11-19.md) predates the workshop. [December verification](../../docs/embervale/06-development/DOCUMENTATION_REVIEW_2026-12-10.md) checked both exports, validated the current map and reproduced this overview. Uncoached navigation, pacing and hardware acceptance remain open.
