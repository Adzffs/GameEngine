# Keep the player, controls and destination visible

[Research index](README.md) · [Renderer and input](../../../../src/Graphics/Graphics.cpp) · [Current character controls](../CHARACTER_APPEARANCE_2026-12-10.md) · [River Crossing design](../../05-game/RIVER_CROSSING.md)

## U1. A click on the bank opens Gear

**Reproduced at 1280 × 720.** From the starting camera, click (1080, 320) where the bottom of the chest meets the collapsed tabs. Gear opens and the player stays at spawn. This demonstrates a partially covered target. Other approaches to the bank remain possible.

| Before the click | After the click |
|---|---|
| [![The bank chest is immediately above and partly behind the Gear tab at spawn](bank-before.png)](bank-before.png) | [![The Gear tab is highlighted and the equipment panel is open](bank-after.png)](bank-after.png) |

The six tabs start at x = 930 and y = 318 in this layout. The fourth begins at x = 1071 with a 45 × 30 rectangle. The tested point is inside it. `GetSidePanelLayout` already supplies drawing and input. `HandleSidePanelClick` is doing what the visible bounds request. Sending the same click through to the world would risk two actions at once.

**Proposed.** Dock closed tabs at the bottom edge. Let expanded tabs attach to their panel. Reserve the bottom hint line or move it as a unit. A single layout calculation should drive drawing, hover state, pointer capture and picking. Route the topmost active control first, consume the closing click and reject coordinates outside the rendered viewport. [SDL’s coordinate conversion notes](https://wiki.libsdl.org/SDL3/SDL_ConvertEventToRenderCoordinates) explicitly allow converted coordinates outside the display area.

[Final Fantasy XIV](https://na.finalfantasyxiv.com/uiguide/know/know-hud/hud-layout.html) lets players change HUD position and size. [World of Warcraft’s Edit Mode](https://news.blizzard.com/en-gb/article/23837944/get-into-the-grid-of-things-with-the-updated-ui-and-hud) exposes movable UI elements. For River Crossing, begin with a reliable default dock and text scale. Add movable profiles only if observed conflicts remain after that change.

**Pass conditions.** Replay the captured point from the original camera. With the tabs docked, the chest should receive the intended world interaction. With a visible control under the pointer, only that control should act. Test the edges and gaps of each tab, right-click, open and close, shop and bank Escape, queued movement, zoom extremes, quarry, dialogue, minimap and window focus changes. Check the four edges of a letterboxed viewport after resizing support is added.

## U2. Readable labels and consistent navigation

**Inspected.** The starter HP panel begins at x = 18 and is 190 pixels wide, ending at x = 208. The ten debug cells of `HP 100/100` start at x = 143 and reach x = 223. That is a 15-pixel overrun even before adding padding. The area map heading uses an em dash with [SDL_RenderDebugText](https://wiki.libsdl.org/SDL3/SDL_RenderDebugText), whose documented character support is limited to ASCII. The broken separator and small hints are visible in the starting capture.

**Proposed.** Measure the actual glyphs and wrap before positioning panels. Move labels below bars when there is insufficient room. Use a legible font with the required character coverage. An ASCII separator can fix the immediate symbol issue. Support a larger text option independently of world zoom, preserve focus through reflow and give the focused option a shape as well as colour.

[Microsoft XAG 101](https://learn.microsoft.com/en-gb/gaming/accessibility/xbox-accessibility-guidelines/101) gives PC reference heights of 18 pixels at 1080p and 36 at 4K. Try 12 pixels at 720p as a proportional starting point. Verify rendered glyph height and legibility on-screen. [XAG 112](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112) informs predictable focus order and navigation.

**Pass conditions.** Check the current 1280 × 720 default and proposed 1080p and 4K layouts at normal and increased text sizes. Capture 100/100, changed maximum health, long objectives, item counts, errors and a line containing non-ASCII punctuation. Verify no clipping or overlapping interactive rectangles. Complete the guide, editor, inventory and shop with keyboard focus where supported. Record missing keyboard and controller paths separately instead of assuming support.

## U3. Keep interrupted edits

**Reproduced.** Click Mara from a distance. While walking, open F4 and change the skin option. When the queued conversation starts, the editor disappears. Reopening loses the draft. The previously committed appearance remains safe. The [current character guide](../CHARACTER_APPEARANCE_2026-12-10.md) documents that higher-priority interactions close without applying.

In `Graphics::ProcessEvents`, an ineligible panel is cancelled. [AppearancePanel](../../../../src/Tools/AppearancePanel.cpp) distinguishes a draft from a committed appearance, but forced closure and explicit cancellation can discard the same work. Movement and earlier actions may finish while the panel is visible.

| Event | Proposed behaviour | State allowed to change |
|---|---|---|
| Enter or Apply | Validate and commit. On failure keep the draft and show the reason. | Only the chosen character’s appearance |
| Explicit Cancel, Escape or F4 | Keep the documented discard action. Make its consequence visible for changed drafts. | Draft only |
| Incoming conversation, shop, station or recovery | Yield to the higher-priority interaction. Retain an interrupted draft for manual resume. | In-memory draft and focus only |
| Reopen after interruption | Offer Resume or Discard. Recheck the character and committed appearance version. | Never silently apply changes |
| New character, changed slot or temporary session ends | Clear private in-memory edits for the previous character. | No cross-character inheritance |

Retain the six choices, facing, preview motion and focused row in memory. Do not store preview equipment. A death or recovery screen takes precedence. Do not block it with a confirmation. If suspension proves too complex initially, block opening during a pending interaction and explain why.

[Guild Wars 2 fashion templates](https://help.guildwars2.com/hc/en-us/articles/48855819746963-Feature-Explanation-Fashion-Templates) make saving an explicit commitment. [Final Fantasy XIV](https://na.finalfantasyxiv.com/uiguide/faq/faq-cbkup/bkup_looks.html) allows previously saved looks to be reused. [XAG 115](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/115) covers error prevention and consequences of discarding changes. Draft suspension is a proposed local solution. These sources do not establish that either game implements that interruption policy.

**Pass conditions.** Repeat the Mara sequence using mouse and keyboard. Try a station, shop, death, focus loss, a failed write, externally changed profile, deliberate cancellation and a switch to another slot. Confirm no appearance write before Apply, no input leaking to the world and no draft from another character. Keep [panel tests](../../../../tests/AppearancePanelTests.cpp) and add the queued interaction at the client level.

## U4. Preview the same movement the player will see

**Inspected.** F4 supplies sample props for actions. Its melee preview uses an eight-phase cycle lasting 1,200 ms. Live play uses [MeleePresentationState](../../../../src/Combat/MeleePresentationState.cpp) and the committed action. The preview and live pose may therefore differ even with the same outfit. Gathering uses [shared durations](../../../../src/Animation/PlayerAnimationTiming.h). The preview props do not grant equipment.

**Proposed.** Label sample gear and offer the currently equipped look when applicable. Use a common read-only function from action profile and elapsed time to phase and transition substep. Label any deliberate slow loop. Preview playback must remain unable to send a gameplay command, consume a resource, award XP or replay world audio. [Epic’s animation notification documentation](https://dev.epicgames.com/documentation/unreal-engine/animation-notifies-in-unreal-engine) illustrates how presentation markers can align sounds with motion. Keep the game’s committed events authoritative.

**Visual acceptance checklist**

- Compare live and preview frames at the same facing, phase and substep. Check all eight directions, both trouser lengths, idle, walking, chopping, mining and melee, with and without a shield where supported. Include a mid-walk equip or swap. A character must never revert to an older skin.
- Retain the current 60% world-scale reference, foot pivot and modular clothing. Inspect the top shoulder ridge, jaw, hems and exposed leg pixels. Review near and far hands, carried item depth, grip continuity, head clearance and shield overlap against light and dark ground. Compare diagonal turns and reversals at normal speed.
- Check the four transition samples in [CharacterMotion](../../../../src/Tools/CharacterMotion.cpp), especially south-east. Clear endpoints can hide a face crossing in the middle. Confirm that an item behind a character stays behind until a deliberate depth change. Extend [held-item tests](../../../../tests/CharacterHeldItemTests.cpp) with frame captures.
- Keep compatible items on the existing shared pose and attachment pipeline. Use original PixelLab artwork and editable masters for distinct silhouettes. Avoid multiplying complete body sheets for every material. Review genuinely different movement families individually. Passing a coverage or pixel comparison cannot decide whether a pose looks natural.

## W1. Make the existing route readable

The [playable world file](../../../../content/worlds/river-crossing.blockout.json) contains a flat 100 × 100 region, **31 placements** comprising 18 resources, six friendly NPCs, four creatures and three stations. A single building is recorded separately. The stone pads are reserved space. Preserve the spread-out settlement, both crossings and the existing functional routes.

| Place in the current world | Proposed cue | How to test it |
|---|---|---|
| Spawn (5, 28) to Mara Vale (14, 25) | A distinct warden marker and a visible approach from the first path. | From spawn, can a first-time player identify whom to approach without being told where to click? |
| Bank (33, 27), Elia Reed (35, 27) | Staffed frontage, a consistent chest symbol and a clear tile to interact from. | Approach from both directions and repeat the original click test. |
| River around x = 49, y = 29–31 and 62–64 | Timber crossing to the north, shallow ford with worn banks to the south. Give each a different approach silhouette. | Ask players to return by the other crossing. Confirm both routes on the minimap and in pathfinding. |
| Workshop (65, 44), furnace (68, 50), table (73, 50), Torren Ash (70, 51) | Connect the 9 × 5 building, central door and work yard with paving, a material rack and a recognisable furnace edge. | Find both stations. Enter and leave through the door. Inspect interior wall faces, corners, roof reveal and foreground occlusion. |
| Mossling (27, 68) | Break up the square clearing with an irregular vegetation edge and a clear creature silhouette. | Identify the creature before approaching. Keep target, retreat and item locations visible. |
| Sera Flint (80, 24), Nessa Thorne (16, 51), Brann Deepwell (80, 54) | Reuse distinct path and profession cues that make later directions meaningful. | Follow the side story and return to Mara without relying on raw coordinates. |

| Current workshop and yard | Current clearing |
|---|---|
| [![The workshop roof, separated furnace and table, and Torren’s marker](workshop.png)](workshop.png) | [![Player and creature marker overlap in a square patch of ground south of the road](clearing.png)](clearing.png) |

[Sucker Punch’s account of building Tsushima](https://blog.playstation.com/2020/07/09/crafting-the-world-of-tsushima/) describes guiding exploration with natural and constructed features. [Riot’s discussion of visual clarity](https://www.leagueoflegends.com/en-us/news/dev/clarity-in-league/) explains why recognisable silhouettes and visual hierarchy matter under competing effects. In this top-down game, test a small number of cues at gameplay scale. A sign that works only when zoomed in fails its purpose.

## W2. Replace placeholders in encounter order

**Inspected.** Mara has dedicated artwork. The other five friendly characters and creatures still rely on simple shapes in the current scene. [ForestSprites](../../../../src/Graphics/ForestSprites.cpp) and the renderer need more distinctive treatment of oak, willow, iron and coal.

1. Give Elia, Torren and the Mossling recognisable silhouettes first. Recheck the bank frontage, workshop yard and clearing at normal zoom. Continue with Sera, Nessa, Brann and the remaining three creatures.
2. Separate normal trees, oak and willow by canopy and trunk. Separate ores by rock shape and markings as well as colour. Show remaining versus depleted resources. Keep protected click targets and collision footprints aligned.
3. Add worn paths, repaired timber, older masonry and deliberate plant clusters. Concentrate leaves under trees and heavier growth away from foot traffic. Keep walkable tiles, shorelines and doors readable. Avoid filling reserved building pads with permanent scenery.
4. Re-run the actual paths after each pass. Verify unobstructed approaches, cardinal and diagonal corners, station adjacency, roof cutaways, interior wall direction and return routes. Elevation and a new hub are unnecessary for these changes.

[Next chapter · Verification and work order](validation.md)

## 12 December follow-up — bounded U1/U2 source candidate

Commit `5bc311e26710d28027caab941a03fedbfc329581` docks collapsed tabs at y=666–696 on the 1280×720 logical viewport, preserving the bottom hint at y=700 and the expanded layout. The same GetSidePanelLayout continues to supply input and drawing. The original bank click (1080,320) is outside the collapsed tab rectangles. Health panel width now accounts for the actual ASCII cell count plus 12 pixels of right padding (217 pixels for HP 100/100); the minimap separator is ASCII. No gameplay, save, world or combat rules change. Source inspection and exact replacement checks only; native build, screenshots, click replay, edge cases and existing test compatibility remain unverified. U1/U2 remain open pending those checks; larger text and reflow are not implemented. Based on #50, tracked by #52. No owner playtest required to start the next source task.

### U4 partial clarity improvement

Action previews now label Chop, Mine and Melee as Sample rather than Preview, distinguishing demonstration props from actual equipment. Idle and Walk retain Preview. No timing, equipment or gameplay changes. Source-only; visual fit and live/preview timing parity remain open. U3 draft interruption is unchanged.

### U3 interrupted draft source candidate

Higher-priority UI now suspends the private appearance draft rather than cancelling it. F4 explicitly reopens it if the live appearance still matches the captured baseline; otherwise a fresh draft is created. Resume retains selection, facing and animation, resets elapsed preview time, and displays an Apply/Esc notice. Explicit cancellation still discards. Existing per-session panel replacement clears the draft on character changes. No profile writes occur during suspension. Added a bank interruption/resume/apply regression to AppearancePanelTests. This is a source candidate, not a verified fix: native build and test execution, queued Mara interaction, external profile changes and other interruption cases remain unverified. The resume policy is direct F4 resume rather than a separate choice dialog; Esc discards after reopening.

### 31 December 18:00 — appearance option hit regions

QA-003 / GAME-012 / ART-003, #52. Source inspection on #54 at `1f6e1b57f43fb0a48cb9fe2e52d6cf86261afb56` (same panel, test and chapter blob identities on #74 at `0fdd9ed1bf73c2479ea2621643157d98cd336eb1`) found that the forward action accepted every x at or beyond the left arrow's right edge inside a row. The drawn right arrow is only 39 by 41 logical pixels; the old input included value text, swatches and the vertical/right padding. Clicking to focus a field could therefore change the draft unintentionally. Use the same half-open `Inside(Arrow(i,true),x,y)` bounds as the right button's hover state. Row clicks still focus the field; arrow clicks and keyboard controls still change it. Apply/Cancel, saved format, preview timing and world authority are unchanged. This is a deliberate interaction policy: values are not invisible cycling buttons. See [XAG 112](https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-112-ui-navigation) for consistent navigation and predictable focus; the precise hit policy is local to Embervale.

Evidence: isolated C++20 probe with the copied Row, Arrow and Inside functions, original/new branch expressions and a stand-in SDL_FRect, compared against explicit rectangular bounds for all six rows at integer logical coordinates including the surrounding edges. 150,012 cases per build, 69,354 original mismatches per build, zero corrected mismatches at -O0 and -O2 with fatal UBSan (300,024 corrected case executions total). No native checkout: git ls-remote failed DNS. This probe is geometry-only, not the compiled SDL input path. Added two assertions to the existing AppearancePanelTests covering non-arrow clicks, saved appearance and keyboard focus; the complete executable, render scaling/letterboxing, actual mouse behavior and Windows remain unverified. Existing test clicks on the real right arrows are preserved.

Next: run AppearancePanelTests in the pinned native review build; verify pointer mapping at the logical viewport and window-size boundaries. #54 remains a draft, and the follow-up is not yet on #74. Do not replay the earlier #54 changes already present in #74; incorporate only this new delta after integration review. U1/U2/U3/U4, QA-003, GAME-006 and release acceptance stay open. No gameplay balance, canon, assets or CI changes.
