# River Crossing · Art review and production plan

**Later direction on 16 December.** Use the [low-poly migration plan](../../02-roadmap/LOW_POLY_3D.md) for new production work. The 2D captures, district data and story results below are the reference for regression comparison. The original visual work order remains here for context.

**16 December 2026 · Windows district playtest**

[District map](../../../../content/worlds/river-crossing.districts.svg) · [World data](../../../../content/worlds/river-crossing.districts.json) · [Master roadmap](../../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) · [Verification](after/verification.json) · [Story results](replay.json)

The biggest inconsistency was visible between Mara and the bridge. Fine-grained trees sat beside square paving, five residents had different proportions from the player, the bank was an object stranded out front, and the tutorial covered the road with several competing lines. Players had to remember which object did what. The first pass makes **the building, its entrance and the person or tool at the end of the path tell the same story**.

| Heading east from Mara · [earlier build](https://github.com/Adzffs/GameEngine/commit/9b4981d69bf9d03ff1cd33092af6d17035a707c6) | Same camera · this build |
|---|---|
| ![Chest outside the countinghouse and full tutorial](before/bank.png) | ![Marked bank entrance and compact objective](after/bank.png) |
| **Inside the bank** · [inspect at 1.5×](after/counter.png) | **Using the bank** · [inspect the full interface](after/ledger.png) |
| ![Teller behind the counter](after/counter.png) | ![Bank vault, bag and transfer controls](after/ledger.png) |

### A short walk to test

Start **Try without saving** in the new district package. From the west gate at (5,28), find Mara at (14,25). Follow the road east. At the blue banners turn north through **BANK** at (33,25). Walk to (33,22) and click the teller or desk at (33,21). Deposit one tool from the right, type a few letters, clear the filter with Backspace and withdraw it from the left. Esc closes the window. Leave by the same door. Elia remains outside at (35,27) for her conversations.

The counter is a single bank station. Its attendant shares the station target and has no separate dialogue, path or inventory. This preserves the bank session, quantities (1, 5, 10 and all), bag deposit, search and queued transfers. The chest is gone from play and its image is excluded from the ZIP. Earlier art files stay available for archival checks. No new currency, fees or item rules were introduced.

Cross the north bridge, visit Sera, then head south to **FORGE**. The furnace (67,49) and workbench (71,49) sit on opposite sides of the door (69,48). Torren and the central route stay clear. Both stations remain usable from the yard. The earlier district build had them at (68,50) and (73,50), with its bank at (33,27). The older blockout retains the old positions. The district package copies the new map to the launcher's established blockout filename. Keep older saves in their own folder. Migration between these layouts has not been validated.

### Path corner fix

The first pass trimmed dirt back on both sides of a bend and painted a separate wedge on the grass. The resulting gap made that wedge look reversed. In the corrected renderer the two edges narrow to the same point **inside the path**. The adjacent grass stays intact. Dirt and stone use the same rule. A diagonal contact by itself keeps two separate edges. This is a drawing change with no edits to movement, collision, saves or the map.

Compare the bends west and south of the [forge before the correction](https://github.com/Adzffs/GameEngine/blob/cb006b87714020188a2ccd0e58852eb1c4286f27/docs/embervale/06-development/visual-review-2026-12-16/after/forge.png) with the [corrected forge](after/forge.png) and [quarry approach](after/quarry.png). The [pixel regression](../../../../tests/DistrictLifeTests.cpp) reproduced 12 failed assertions before the change. It now checks all four rotations for dirt and stone. Each of the 21 updated views matched on three independent renders. The original comparison images in `before/` still show the build from before the visual overhaul.

## What to look for

Every pair uses the same 1280 × 720 focus and action settings. The camera shows part of each district. This is a sample of the game in motion, with separate checks across the whole map. Open the PNGs at 100% before judging pixel weight.

| View | Earlier | Current | Change and remaining issue |
|---|---|---|---|
| West gate | [Before](before/arrival.png) | [After](after/arrival.png) | One action and a plan key replace the instruction stack. Check if newcomers spot Mara without coordinates. |
| Bank square | [Before](before/bank.png) | [After](after/bank.png) | Smaller apron, entrance sign and indoor service. Make the street-facing wall more distinctive at distance. |
| Smithy | [Before](before/forge.png) | [After](after/forge.png) | Paired workstations, sign and chimney. Add a shared canopy and soot only where the furnace sits. |
| Bridge | [Before](before/river.png) | [After](after/river.png) | Planted banks break up the seam. Right-angle water turns are still obvious. |
| Logging trail | [Before](before/forest.png) | [After](after/forest.png) | Dirt wears into grass at the edges. Check repeated tree silhouettes and the path behind crowns. |
| Quarry | [Before](before/quarry.png) | [After](after/quarry.png) | Connected mineral ground replaces isolated grid patches. Ore needs a clearer value difference against stone. |
| Watch post | [Before](before/watch.png) | [After](after/watch.png) | Sera now fits the player's proportions. Give her a distinctive silhouette at normal scale. |
| Hall | [Before](before/interior.png) | [After](after/interior.png) | Compare rug, furniture and character scale. Furniture remains decorative and walk-through. |
| Ashfang | [Before](before/ashfang.png) | [After](after/ashfang.png) | Check the layered player and impact at frame 033. A selected target suppresses the objective. Enemy pixels still read coarser than the player. |
| Warden | [Before](before/warden.png) | [After](after/warden.png) | Keep the ceremonial ring deliberate. A stronger visual warning belongs on the approach. |
| Mining | [Before](before/mine.png) | [After](after/mine.png) | The activity meter shares the HUD fittings. Review contact and recovery over the whole loop. |
| Woodcutting | [Before](before/chop.png) | [After](after/chop.png) | Compare the tool arc against bark. Test both trouser lengths and all directions before accepting poses. |

Also inspected the [guide](after/guide.png), [skills](after/skills.png), [six quests](after/quest.png), [inventory](after/bag.png), [equipment](after/gear.png), [recipe book](after/book.png) and [settings](after/settings.png). The tab icons, names, frames and selected state now agree. Quest lines and equipment statistics fit these fixtures. The starter axe and pickaxe have separate inventory silhouettes. Small captions, thin strokes and mixed type remain conspicuous in the secondary panels.

## Art direction for the next assets

Use **the layered traveller and the woodland trees** as scale and detail references. Aim for a weathered river town in warm daylight, with dark timber, slate shadows, soft moss and a few vivid textiles. Reuse local materials inside the HUD. A new region can change the foliage and cloth colours while retaining the same silhouettes, light direction and interaction cues. This is a working direction for comparison. Owner acceptance is still open.

| Decision | How to draw or implement it | Why |
|---|---|---|
| Scale | Design against 32 px ground cells at normal zoom. Anchor actors at tile offset (16,24). Existing 80 × 80 character frames use a (40,70) pivot and 0.6 display scale. Compare the actual 48 px box beside a door and the player. Check nearest sampling at 1× and 1.5× and while panning. | A shared apparent pixel size matters more than equal sheet dimensions. [Pixel density and snapping reference](https://docs.unity.com/en-us/engine/6000.3/manual/unity2d/2d-urp/2d-pixelperfect/ref) informs the SDL review. Fractional scales can still shimmer. |
| Light and texture | Use upper-left light, cooler lower-right shade and short contact shadows. Group highlights into readable masses. Reserve single bright pixels for sparks, eyes and metal catches. | [Cure's pixel art tutorial](https://pixeljoint.com/forum/forum_posts.asp?TID=11299) explains how isolated noise, outlines and inconsistent light weaken form. |
| Ground transitions | Preserve passability and tile centres. Sample neighbouring materials along exposed edges. Carry dirt into inside corners. Keep bridges, foundations and carved rings deliberate. Use fixed world coordinates for variation. | [Tiled terrain sets](https://doc.mapeditor.org/en/stable/manual/terrain/) distinguish sides and corners. The current renderer treats edges and some bends. Full inner and outer water masks remain open. |
| Value hierarchy | Quiet soil, grass and water first. Give the silhouette, doorway or current threat the strongest local contrast. Reserve bright trim for things the player can use. Check a greyscale view as well as colour. | [Thinking in Color](https://finalbossblues.com/thinking-in-color/) connects colour grouping and contrast to where the eye lands. |
| Placement | Give every service an identifiable facade, an approach tile, a visible use point and an unobstructed exit. Repeat a banner colour in the interior and add a sign or distinct shape. | [Level design landmarks](https://www.gamedeveloper.com/design/level-design-tricks-of-the-trade) help people orient themselves on a return journey. The bank and forge are the pilot. |
| Information | Show health, movement, location and the next action. H or a click on the objective opens the longer plan. Give combat, recovery and modal decisions priority. | [Simple language guidance](https://gameaccessibilityguidelines.com/use-simple-clear-language/) supports short action-first prompts. The objective box drops from 560 × 104 to 368 × 70, about 56% less area for that box alone. |
| Text | Draw original bitmap headings and icons. Migrate remaining debug text to a scalable body face, with wrapping, keyboard focus and layout growth. | SDL describes [debug text](https://wiki.libsdl.org/SDL3/SDL_RenderDebugText) as a development aid. [XAG 101](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101) gives an 18 px PC target at 1080p and discusses scaling. Measure actual glyph height. |

**HUD colours.** The [shared renderer](../../../../src/Graphics/RiverHud.h) uses enamel `#17282B`, ink `#15161C`, timber `#815638`, brass `#C38B51`, ivory `#FFEFD0`, gold `#FFCF80` and mint `#A8E5CC`. Solid ivory, gold and mint on enamel calculate to 13.5, 10.5 and 10.7 to one using relative sRGB luminance. Use [XAG 102](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/102) as a reference for testing actual states, including 4.5 to one for ordinary text. These samples exclude disabled, hover, transparent and world-space colours. The bitmap letters are 14 logical pixels high at double scale and just 7 at single scale. High contrast alone cannot make the smaller text comfortable.

## Animation and rendering decisions

- Elia, Nessa, Torren, Brann, Sera and the attendant now use the player's south-facing idle source, clothing layers and hair palettes on the layered client. Each look has a cached composition. The residents have staggered timing. Dressing them leaves the player's equipment and appearance alone. Their jobs still need stronger silhouettes. Mara keeps her separate art, planted motion and matching hit test.
- The [character compositor](../../../../src/Tools/CharacterFitPreview.cpp) and [client renderer](../../../../src/Graphics/Graphics.cpp) retain the current player walk, idle, gathering and combat paths. No legacy player atlas returns. The basic renderer and missing-art fallback remain less detailed. The counter draws even without a resident texture.
- [Ground and entrances](../../../../src/Graphics/ForestSprites.cpp) use deterministic variation. [Room and counter art](../../../../src/Graphics/DistrictLife.h) is drawn in code. Ambient rabbits, butterflies, glints and combat effects keep their existing presentation clock. No save, loot, movement timing, hit timing or audio changes were needed.
- Keep the [earlier animation record](../DISTRICT_LIFE_2026-12-16.md) as the player baseline. Its villager timing and live texture count describe that earlier build. The new package loads 24 of the 32 historical world textures plus separate character layers. Preserve editable masters and compare motion at game size before signing off any replacement.

## Production order and exit checks

These passes refine the [existing backlog](../../02-roadmap/BACKLOG.md). The order below applies to the district visual work. Save protection and release checks still apply throughout. The targets are proposed acceptance checks, with no completion credit for an unobserved playtest.

| Order | Work and ownership | Evidence to move on |
|---|---|---|
| 1 · Establish a baseline | Design and QA · GAME-005, QA-003, REL-002. Give five new players the tasks “put a tool away”, “get it back”, “make something” and “find help”. Keep coordinates, guides and coaching out of the starting instructions. | Record first wrong turn, search time, misclicks on Elia vs teller, door visibility, help discovery and successful return. Proposed target is four of five finding both services unaided, with no item loss or blocked exits for any player. Test save, quit, reload and recovery using disposable slots. |
| 2 · Finish the surfaces | Environment art and renderer · ART-001, ART-002. Build a small test map with straight, concave, convex, diagonal and three-material joins for grass, dirt, stone, water and deck. Author eroded shore silhouettes, shallow depth bands, bridge abutments and quarry cut faces. Keep water collision legible. | Capture each join in motion at 1× and 1.5×. No clear cracks, frame-dependent speckle, grass through planks or misleading walkable water. Compare normal, low-detail and editor views. Re-run approach checks and measure render time before extending to another region. |
| 3 · Make every screen readable | UI and input · ART-003, QA-003. Start with scalable body text, wrapping and input geometry. Then migrate dialogue, shop, furnace, crafting, guide, bag, equipment, book, skills, quest, settings, bank, launcher, appearance and recovery. Use one priority order for save errors, death, combat, rewards, hints and hover. | Test 720p and 1080p, window changes and 100%, 150% and 200% text where supported. Exercise long item names, full bags, empty and filtered banks, failed transfers, long objectives, disabled actions, keyboard focus, modal dismissal and click-through. Vital warnings remain readable without obscuring the main action. |
| 4 · Give people and buildings identities | Character and environment art · ART-002, ART-006, ART-007, ENG-007. Try a smith apron, gatherer's pack, watch cloak and clerk's cuff before adding more colours. Vary roof pitches, eaves, workshop soot, door recesses and local ground wear. Keep Mara's existing art until a replacement is reviewed. | At normal zoom, identify each role with the name hidden and each service with banner colour removed. Compare all six villagers, the attendant and player together. Check feet, shadows, entrances, transparent picking and roof cutaways from all approaches. |
| 5 · Complete the journey | Animation, encounter design and QA · ART-005, QA-005, GAME-005. Compare creature scale, wind-up, contact, hit, block, miss, death, loot, return and recovery. Check walk, run, idle, tools, equipment, clothing, hand tracking, furniture depth and cues with sound on and off. | Preserve editable masters. Record actual frame times, missing-art fallback, visual/audio alignment and an uncoached run from a clean launch to the Warden and back after a reload. Keep owner judgement of fit and motion separate from the automated checks. |

**Coverage boundary.** The ledger and seven help/tab states above use the actual presentation paths. The launcher, appearance editor, recovery selection, dialogue options, shop, furnace, crafting, deaths, error messages, hover combinations and post-quest states are follow-up visual checks. The [station menus and overlay order](../../../../src/Graphics/Graphics.cpp) still mix inset styles and debug typography. There are 117 lines containing `SDL_RenderDebugText` in that file, down from 142. This count tracks migration work only. Old world fixtures, Studio thumbnails, native GPU rendering, audio quality and large-scale or high-DPI input also need visual or device review. The client changes affect shared screens while station moves apply to the districts map.

## Verification record

1. **Geometry and rules.** The world validator accepted all 238 placements. From spawn, treating water, walls and every occupied home as blocked, a four-way flood reaches 8,242 tiles, an adjacent approach for every placement and the inside of all 11 doors. This static check does not model crowd movement or click priority. The district bank integration test exercises the real queue, deposit, filter, withdrawal, Escape and closure. [Five deterministic story runs](replay.json) finished all six quests including the recovery variant. Seven checkpoint round trips preserved canonical bytes, items and live state. The two reward branches returned with 23 or 26 HP and no tonics. Recheck that margin in play.
2. **Images and regressions.** Three fresh software-render passes across 21 scenes produced 63 captures. Each scene matched its own SHA-256 across all passes and all 21 final images were distinct. [Hashes and navigation counts](after/verification.json) accompany the PNGs. The first full run flagged the older grey panel expectation. The test now samples the corner outline and shared teal interior separately. All 143 CTest entries passed on rerun, including layered player, district, panel and bank checks. Matching frames demonstrate repeatability. They cannot establish comfort, smoothness or visual approval.
3. **Delivery.** The isolated Windows package opened the launcher, recovery and temporary character paths under the software driver for six seconds each. All 92 ZIP members matched the extraction. Its executable, district map and 72 assets matched the checked build or source. It contains 57 PNGs and 15 WAVs, with no saves, old player sheets or chest. Seven standalone package tests passed. Four symlink cases skipped on this Windows host. The path correction changes only the executable in that package. Its updated ZIP SHA-256 is `ead8b13d03093e6598c280db5a695805469298a8ca0febe5649e889c8733739b`. Fresh rebuilds can produce different executable and archive hashes.

### Reproduce from the repository root

Use a [configured build](../GETTING_STARTED.md) with the SDL 3.4 character client and the headless report target. Substitute your build directories. Output paths must be new. The comparison tool reads this dated snapshot. The review tool produces a separate candidate folder, leaving the reference images untouched.

```powershell
build/EmbervaleWorldValidate.exe content/worlds/river-crossing.districts.json
build/EmbervaleEconomyReport.exe --replay-river-story --world content/worlds/river-crossing.districts.json
python tools/review_river_visuals.py build/EmbervaleRenderPreview.exe review-candidate
python tools/river_review_gallery.py River-Crossing.html
cmake -E env SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy ctest --test-dir build --output-on-failure
python -m unittest discover -s tests -p test_playtest_package_assets.py
python tools/check_documentation.py
python tools/package_character_playtest.py build River-Crossing.zip --districts
```

[Scene definitions and route check](../../../../tools/review_river_visuals.py) · [Offline comparison generator](../../../../tools/river_review_gallery.py) · [Bank test](../../../../tests/ClientBankIntegrationTests.cpp) · [Quest panel test](../../../../tests/QuestGraphicsTests.cpp)

Action sequences advance by 40 ms per frame. Use the matching client and preview together. PNG encoding, SDL version and line endings can differ on other systems. Compare changed views at native size before accepting a new reference.
