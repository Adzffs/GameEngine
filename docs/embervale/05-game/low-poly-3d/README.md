# Embervale · Low-poly 3D art direction

**Selected direction · 16 December 2026** · [Build sequence](../../02-roadmap/LOW_POLY_3D.md) · [Proposed client architecture](../../07-decisions/ADR_022_LOW_POLY_CLIENT.md)

The player should recognise the same traveller and town at a glance, even in the rain. Use large angular shapes for navigation, local colour for jobs and materials, and small gold accents for the interface. Test the view in motion at gameplay zoom. These generated images are visual references. Production meshes, rigging, lighting and in-game UI remain to be built and reviewed.

## River Crossing

[![Daylight view of the bank, bridge, watermill and forge](01-River-Crossing.png)](01-River-Crossing.png)

The traveller's red scarf stays clear of the foliage. A blue roof and coin sign identify the bank. A warm canopy, chimney and open work area identify the forge. The bridge and wheel pull the eye across the river. Preserve the real [district map](../../../../content/worlds/river-crossing.districts.svg) and its distributed services. The composition brings distant buildings together for comparison. The teller remains indoors.

## Seven views to match

Open any reference at full size. Capture the same activity from the running game at near and far zoom for comparison.

| Reference | What to test |
|---|---|
| [Village centre](01-River-Crossing.png) | Can players find the right door without floating labels or a quest arrow? |
| [![Traveller working an oak by a stream](02-Woodcutting.png)](02-Woodcutting.png) | **Logging trail.** See the player, axe contact, notch, stump and route through trees from either side. |
| [![Copper seams and terraced quarry](03-Quarry.png)](03-Quarry.png) | **Quarry.** Warm embedded ore against cool slate. Verify that every apparent route agrees with actual elevation support. |
| [![Staffed indoor bank with a clear approach](04-Bank.png)](04-Bank.png) | **Bank.** Repeat blue and gold signage indoors. Make the clerk and counter one usable destination. Keep the customer's approach and exit clear. |
| [![Traveller facing Ashfang on the wilderness trail](05-Ashfang.png)](05-Ashfang.png) | **Wilderness.** Read Ashfang's outline, wind-up, distance and current target before effects. Pair an outline or marker with the meter. |
| [![Lanterns over the same bridge at night](06-Nightfall.png)](06-Nightfall.png) | **Night and rain.** Compare against daylight from the same camera. Keep lamps at turns, entrances, and the bridge. All important targets must remain readable with reflections off. |
| [![Inventory, outfit and five skills on one screen](07-Character.png)](07-Character.png) | **Character screen.** Carry the visual hierarchy into a responsive layout. Use the actual 28 bag positions, five gear slots, stats and five skills. Retain two-way keyboard navigation. |

## Production brief

| Element | First asset or implementation | Review rule |
|---|---|---|
| Shape and material | Flat-shaded facets, broad colour planes, modest bevels, restrained highlights and contact shadows. Share timber, plaster, stone, cloth, metal, water and soil materials. | Readable silhouettes in a greyscale capture. No shiny noise on every face or baked directional shadow that conflicts with dusk. |
| Ground and water | Build continuous terrain edges and varied verges from the same neighbouring cells. Lay irregular paving near doors and wear near the furnace. Use water motion, shallows, stones and reeds. | Check straight, inside, outside, diagonal and three-material joins on all headings. Keep the [path-corner regression](../../06-development/visual-review-2026-12-16/README.md#path-corner-fix) visible in review. No detached wedges, phantom steps or light through seams. |
| Buildings | Modular wall, post, floor, doorway and removable roof. Role-specific signs, windows, counter, bench, props and lamps. | Footprints match authored shells. Hide obstruction from the camera without changing collision. Mark decorative props clearly and keep service points accessible. |
| Characters | One rig with a stable root at the feet and compatible hair, tunic, trousers, colour variants, held-item and shield sockets. Use the scarf as a hero reference, keep custom appearances. | Inspect idle, walk, run, turns, gather, equip, combat, death, respawn and interruption from all sides. Test bare hands and every tool tier. Maintain grip, planted feet and readable silhouettes. |
| Cast | Mara's cape, Nessa's working clothes, Torren's apron, Elia's ledger, Brann's mining kit, Sera's watch gear and the bank clerk's spectacles are candidate visual cues. | Identify each by shape or prop with names off. Check Mossling, Stoneback, Ashfang and Cinder Warden at player scale. No accidental duplicate interactable clerk. |
| HUD | Oak-leaf seal, slim health and stamina, compass minimap, four shortcuts in teal and brass. Bring longer instructions up on demand. | Test 720p and 1080p, large text, pointer and keyboard, contrast, warnings and modal priority. Allow remapping. A shortcut never hides a required action. |
| Atmosphere | Establish sunny and overcast light first. Add night lamps, waterwheel, subtle chimney smoke, wildlife, rain, reflections and ambient audio in measured passes. | Compare at the same position and exposure target. Reduce effects and motion independently. Night and weather start cosmetic. |

## Asset handoff

1. Build one tree with stump, one wall with a door and one rigged traveller. Review in the bank demo before ordering full sets. Retain the existing sprite masters and their approval history.
2. For each asset record a stable logical ID, editable source, author, rights, tool and exporter versions, export settings, units, pivot, bounds, material references, rig version, sockets, clip names and gameplay object binding. Include the reproducible export, content hash and fallback.
3. Record measured triangles, materials, draw calls, decoded memory and visible instance counts on a representative frame. Agree budgets from the first native prototype. Check the same asset in authoring, standalone preview and game.
4. Keep generated concept PNGs out of runtime packages. Use a versioned model manifest independent from saves and world placements. Preserve source and export versions across revisions.

## Reference history

The first studies explored [pixel art](studies/A-Sunlit-Pixels.png), [low-poly 3D](studies/B-Carved-Low-Poly.png), [ink and watercolour](studies/C-Ink-and-Watercolour.png) and [gothic dusk](studies/D-Gothic-Dusk.png). The [illustrated village](studies/E-Illustrated-Village.png) refined the town before the owner selected low-poly 3D. The final set takes its architecture and oak-leaf identity into the low-poly treatment. Earlier studies stay here for traceability.

[Seven-scene prompts and illustrated village](Prompts.md) · [Original four prompts](studies/Prompts.md) · [2D comparison captures](../../06-development/visual-review-2026-12-16/README.md)

All reference images were generated with the built-in image generation tool. The prompts document the visual input order. They do not imply approval of particular assets, menu capacity, engine technology or a shipped feature.
