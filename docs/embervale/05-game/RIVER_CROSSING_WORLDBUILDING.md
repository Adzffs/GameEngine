# River Crossing: the old ferry and the haul road

**12 December 2026 · Proposed worldbuilding** · [World guide](WORLD_GUIDE.md) · [Existing geography](RIVER_CROSSING.md) · [Starter cast](../../StarterCharacters.md)

**Map baseline:** [100×100 playable blockout](../../../content/worlds/river-crossing.blockout.json). This proposal does not move services, edit collision, add a quest, or change the playable map.

![Map showing the existing River Crossing terrain and six proposed story-clue locations, with the original north and south routes unchanged.](../assets/river-crossing-story-overlay.svg)

[Open the labelled clue map](../assets/river-crossing-story-overlay.svg) · [Compare the existing playable overview](../../../content/worlds/river-crossing.overview.svg)

## History and present-day tension

| Relative time | Author-side proposal | What the player can see or hear |
|---|---|---|
| Before the flood | Ferry crews moved people and cargo between the working banks. Ore and timber moved through the same landing. | Worn mooring holes and an old landing line on the west bank. |
| After the flood | The ferry went out. The settlement rebuilt along two ground crossings. The northern route carries people and records; the southern route serves timber and workshop carts. | Squared stone on the public road, mismatched repairs and wheel wear on the work route. |
| Before the player arrives | Brann believed the old southeast haul road had closed. The missing ledger may show that a few carts still used it afterwards. The date is the clue. Who approved those trips and what they carried are intentionally undecided. | A closed-route marker with wheel ruts still visible beyond it, plus Elia's optional mention of an unfinished reconciliation. |
| Now | Sera has found Ashfang tracks on the wrong side of the former haul route. The Cinder Warden is the current elite encounter; its origin and any link to the carts remain open. | Tracks away from the safe loop. A prepared player can pursue the existing quest chain. |

None of this assumes an ancient catastrophe, a secret ruler or a chosen protagonist. The first mystery is local: why did carts keep going down a road someone had closed?

## Geography as evidence

Coordinates are **proposal pins**, not exact prop footprints. `x` increases east and `y` south. Review the surrounding tiles in Studio before choosing the final footprint.

| Pin | Area and tile | Proposed cue | Placement rule |
|---|---|---|---|
| A | Records frontage, `(36,28)` | A high-water line on a reused stone marker. | Visible on the north road without crowding the bank approach at `(33,28)`. |
| B | West riverbank, `(43,40)` | A worn line of stones and a half-rotted mooring post at the old ferry landing. | Ground props only; never imply a third crossing or block the western return route. |
| C | South crossing approach, `(47,63)` | Mismatched repair timber and darker wheel wear. | Paint or place beside the path. Preserve all three route tiles and both river connections. |
| D | Managed woodland, `(20,54)` | Stacked cut wood and cleared edges near work; fallen leaves and wildflowers on the outer ground. | Keep interactive trees distinct from foliage. Leave Nessa's approach and target tiles open. |
| E | Workshop yard, `(72,55)` | A patch of soot, scrap and a newer brace on the workshop shell. | Keep movement and both station approaches clear. Do not add collision for the first pass. |
| F | Beyond the quarry, `(82,73)` | Old survey post and ruts continuing past it, with animal tracks further down the trail. | Make the optional danger route readable before the first possible aggro. Validate the actual detection and leash behaviour. |

Use building age to distinguish districts. Mara's frontage should look maintained; the bank can reuse older squared stone; the workshop should show repairs in the parts a worker actually uses; the old landing should look abandoned. Don't dress every wall with a different asset just to create variety. Put tidier grass near buildings, spare wildflowers farther out, and leaves mostly below established trees. Keep shapes and contrast readable at player zoom.

## Characters and reveals

| Character | Proposed angle | Where it fits |
|---|---|---|
| Mara Vale | Wants arrivals to remember the routes that bring them home. Knows the road closure was reported. | Keep current tutorial directions. Optional examine text or one post-instruction line. |
| Elia Reed | Knows a date in the records doesn't add up. Doesn't make a public accusation. | Optional bank conversation; no new journal task or required item. |
| Nessa Thorne | Remembers why the work crossing was repaired and notices carts coming back empty or not at all. | An optional explanation beside the working woods; preserve existing gathering guidance. |
| Torren Ash | Talks about repair quality, not village politics. Treats a real shield as more useful than theories. | Keep Shield or Shelter's crafting requirement and alternate hand-ins. |
| Brann Deepwell | Thought the haul road was closed and would rather argue about ore than admit he was wrong. | Optional context after the player has seen the quarry. Don't reveal the Warden's origin. |
| Sera Flint | Treats fresh tracks as evidence, not proof of what drew the animals. | Tracks in the Ash and Fangs at the Gate already give her the gameplay reason to get involved. |

**Reveal order:** See the place first; hear a local version second; find a contradiction after choosing to look. The final ledger investigation is **Later**. The existing quest objectives, prerequisites and rewards stay authoritative in the [continuity record](../06-development/QUEST_CONTINUITY_2026-11-19.md). The player keeps the crafted shield; Heart of the Ash is a victory report, not a trophy delivery.

## First implementation pass

1. Walk the north arrival/bank route, working loop and quarry boundary in a disposable Studio draft before placing anything. Log any blind turns or clutter already present.
2. Prototype **B, C and F** first: the old landing explains the past, the work crossing explains the current economy, and the quarry marker tells the player where safety ends. Use temporary decoration or stand-ins before commissioning art.
3. Validate routes to Mara, the bank, Nessa, both processing stations and the starter rocks. The imported map must still pass validation, and a quarry trip must not force combat. Add no new collision, elevation or quest state.
4. Run an uncoached fresh start. After the first loop, ask the tester to point back to the bank, tell the two crossings apart and show where they would stop if unprepared. Record wrong turns, unnecessary backtracking and the first unwanted aggro. Clear the route or improve the marker before adding more props.
5. If that works, add the optional Elia/Sera lines and the remaining prop pins. If the clues don't draw interest on their own, improve the environmental read before expanding the story.

**Review first:** Does an ordinary working town with a modest local mystery feel like Embervale? If so, keep the Warden's origin and the missing ledger's full contents undecided until this small pass proves the tone.
