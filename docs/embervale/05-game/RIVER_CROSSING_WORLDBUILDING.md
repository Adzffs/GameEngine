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


## 24 December — proposed clue production and acceptance brief

**Status: Proposed, not canon or runtime content.** This follow-up preserves the original history, six pins and open creative decisions above. It translates the first three cues into a reversible art/Studio review, independent of the runtime and terrain changes in [#74](https://github.com/Adzffs/GameEngine/pull/74) and [#82](https://github.com/Adzffs/GameEngine/pull/82). Do not commission assets or add a quest state yet.

### Reference and design rule

[Harvey Smith and Matthias Worch, GDC 2010: What Happened Here?](https://www.gdcvault.com/play/1012647/What-Happened-Here-Environmental-Storytelling) frames environmental narrative around players interpreting evidence rather than receiving exposition. [Steve Gaynor and Nina Freeman, GDC 2018: Designing for Non-Linear Story Discovery in Tacoma](https://www.gdcvault.com/play/1025178/Level-Design-Workshop-Designing-for) describes linking story segments to space while permitting self-directed discovery. Apply both at the starter scale: the player can notice one clue without visiting the others, miss all three without losing progress, and distinguish an observed fact from a character's inference. The environmental cues must first serve navigation.

### Pinned static review

Compared the 100×100 canonical map on this proposal and [#74 at 8891d0f](https://github.com/Adzffs/GameEngine/commit/8891d0faab330dbd3f71a659ac29331c892a207b) (identical blob `7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`) with the revision-3 [#82 landmark draft at 942c988](https://github.com/Adzffs/GameEngine/commit/942c98813d030056349a8a38fd945827738d7ec1) (blob `8f10150f74bc19f543e64a4483efcf6db0b2aa3a`). Direct JSON inspection in V8; no renderer or native importer executed.

| Pin | Canonical/draft ground at pin | Review finding |
|---|---|---|
| A (36,28) | grass / grass | Elia's anchor is two Manhattan steps away; bank anchor four. Keep frontage and bank apron uncluttered. |
| B (43,40) | grass / grass | Water begins at x=45 on this row; no placement within five Manhattan steps. Do not suggest walkable water or a crossing. |
| C (47,63) | dirt / dirt | Centre of three-tile southern road. No solid prop here. Use a verge or surface-only cue. |
| D (20,54) | grass / grass | Adjacent western dirt corridor, no placement within five steps. Keep real resource silhouettes distinct. |
| E (72,55) | dirt / dirt | Road directly south of the draft's paved frontage; keep station route and road open. |
| F (82,73) | dirt / dirt | On quarry path centre; only 11 Manhattan steps from Ashfang home (84,82), four beyond the leash radius of seven. Move the stand-in off the road and read it from farther north. |

The following six coordinates (three viewing points and three candidate ground-decoration tiles) were checked against both snapshots for exact terrain symbol, absence of a placement anchor, absence of a building footprint and distance outside all three hostile home leash diamonds. The margin is min(Manhattan distance to hostile home minus its leash radius), using #82's pinned radii Ashfang 7, Stoneback 6, Warden 8; positive means outside this static envelope, not proven safe in live gameplay.

| Cue | Viewing point / ground | Candidate one-tile decoration / ground | Margin at view / cue |
|---|---|---|---:|
| B | (42,40) grass | (43,40) grass | 77 / 76 |
| C | (47,63) dirt | (47,61) grass | 49 / 51 |
| F | (82,71) dirt | (81,73) grass | 6 / 5 |

All six positions satisfy the four static checks on both maps. These are sampling points, not new placement records; they do not establish route connectivity, prop occlusion, actual approach, default path choice, or safety under moving actors. Do not generalize the leash calculation to other snapshots.

### First pass art and text specifications

| Cue | Existing-kit stand-in intent (not an asserted asset ID) | Player should infer | Reject if |
|---|---|---|---|
| B | Low worn stone alignment and a short weathered post, no rope spanning the river. Keep silhouette on dry ground. | Something used to happen at this bank. | It looks like a harvest node, usable bridge, or mandatory route. |
| C | Short dark worn strip at the verge or a low repair detail. Preserve the existing dirt road and contrast with the maintained north crossing in #82. | The southern crossing is a working route. | It looks blocked, slower, or like an extra service/quest marker. |
| F | Low broken survey marker with a ground scuff pointing toward the old haul road, read from the north. | The maintained quarry route ends; proceeding is optional. | It requires walking into an encounter to read, or implies a guaranteed safe zone. |

Optional examine text candidates for a later supported, approved implementation (no new interactable assumed): B: “Worn stone faces the river. The marks stop at the water.” C: “The verge is worn where carts have passed.” F: “The old marker is weathered. Fresh tracks continue past it.” These are deliberately observational, do not assert an antagonist or Warden origin, and are independently understandable. Do not replace live tutorial directions, reward descriptions or quest acceptance text with them.

The first optional character follow-up remains conditional on the environmental pass: Elia may acknowledge a discrepancy without alleging a culprit; Sera may distinguish tracks from proof of their cause. Neither line introduces a ledger item, clue flag, mandatory interaction, alternate reward, or region exit. The [existing continuity record](../06-development/QUEST_CONTINUITY_2026-11-19.md) remains the authority for the story chain: report to Mara, craft and retain the shield, defeat Ashfangs, report the Warden defeat without a trophy. Ledger contents, cart authorisation, Warden origin and broader geography remain undecided.

### Review protocol (not executed)

1. Compare the canonical and #82 landmark draft in disposable fresh sessions. Record exact game/map revisions; do not overwrite either world or reuse persistent character progress across revisions.
2. Once a supported decoration workflow and suitable retained assets are confirmed, trial B/C/F one at a time in a separate sibling draft. No collision, new placement types, paid art, height changes or quest changes. If a safe non-interactive layer is unavailable, use review annotations only.
3. Validate with the native importer and existing #82 route audit. Require all 27 service/resource approaches with both crossings open and each individual crossing closed; both-closed remains a diagnostic, not a release requirement. Check actual click-to-move, station access and retreat from the quarry northward without forced aggro.
4. Capture player-scale screenshots from the listed view tiles, with identical renderer settings before/after. Reject misleading collision, target-like props and unreadable cues.
5. Observe an uncoached player without naming the clue locations. After the normal starter loop, ask where they would return to bank, how they distinguish crossings, and where they would stop before an optional fight. Record observed route, recognition, wrong turns and first unwanted aggro, separately from what the tester guesses about history. Missing a story clue is allowed; blocked progression or misleading danger guidance is not. Preserve a no-clue control and repeat after any revisions.

### Coordination and remaining gates

Reviewed default master `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap/backlog versions, 29 open PR summaries, issues #52/#53, the current consolidated and geography branches, and the original #51 proposal. Native GitHub checkout failed DNS resolution. This is a documentation-only increment on the existing proposal; runtime, map, quest, asset, CI and save files unchanged. R3/R4, GAME-002/003/005/007, W1/W2 and QA-002 remain open. Roadmap order 1 (fresh integrated runtime/save and Windows package acceptance) retains priority. The first visual comparison belongs with #82; any eventual approved narrative content should use a separately reviewed runtime change, not merge this proposal blindly into the consolidated branch.
