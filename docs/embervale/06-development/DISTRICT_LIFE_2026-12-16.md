# Phase 4 · District life and player consistency

The [later resident and banking report](visual-review-2026-12-16/README.md) supersedes the five villager idle descriptions and texture count below. Keep this record for the original player regression and Phase 4 results.

Baseline [331febb](https://github.com/Adzffs/GameEngine/commit/331febb6dc7d3095dd3c666fcb68b6ceff7e92ae) on the River Crossing playtest branch. Use the [district guide](RIVER_DISTRICTS_2026-12-16.md) for the map and packaging command. Extract the new ZIP into a separate folder. Older packages retain their original executables.

## Player regression

The Ashfang capture showed the retired brown-haired body during combat. The preview previously opted into the layered player only with `--fit-outfit`. Ordinary launches and the art failure path could also reach legacy rendering. The SDL 3.4 client and preview now use the layered actor by default. Eight directions retain the current walk and idle strips, held-item animation, action timing, clothing and ground pivot at tile offset (16, 24). The basic display and missing layers use a simple marker. An appearance profile failure leaves the layered renderer available if the art loaded.

The Windows package excludes the four former body sheets and the axe, pickaxe and melee equipment animation sheets. A small inventory shield icon no longer depends on the equipment atlas. Historical editable sources and isolated atlas tests remain available. The shared build directory still carries their fixtures. The live client loads 25 of the original 32 world textures plus the separate layered character files.

Reproduce with a new output directory from the repository root.

```powershell
build/EmbervaleRenderPreview.exe content/worlds/river-crossing.districts.json ashfang.png --focus 83 82 --zoom 1.5 --melee 84 82 --weapon bronze-sword --shield --frames 48 --frames-to ashfang
```

Review frame 033 at 1.32 seconds. It originally showed the old body and now shows the green tunic. The comparison test freezes scenery to isolate the player and checks the default against explicit full-length trousers through movement, gathering and combat. Knee-length trousers must remain distinct. Animated previews retain the 25 Hz presentation clock.

## District rendering

- Mara raises her shoulders by a pixel for 1.3 seconds every 3.5 seconds. Her sprite hit test follows the shifted rows. The other villagers breathe on staggered 3.2 second cycles and blink for 120 ms every 4.78 seconds. Their shoes remain planted.
- The room layer sits between the back wall and actors. Step inside the hall, bank or workshop to see the woven rug, furniture, role-specific objects and candle. The furnishings are decorative and can be walked through.
- Butterflies, hopping rabbits and river glints use tile coordinates and presentation time. They have no collision, rewards or interaction targets.
- Each confirmed result starts a 360 ms effect identified by defender, attacker and completion tick. Orange sparks show damage, blue sparks show blocks and pale streaks show misses. The effect expires or disappears with the feedback. Combat logic, event timing, saves and audio are unchanged.

The editable procedural details live in `DistrictLife.h`, `DistrictSprites.h` and `ForestSprites.cpp`. No player art masters changed. DistrictLifeTests check movement, planted feet, candle and river changes, and distinct combat outcomes. Software-rendered captures and dummy video/audio startup checks leave hands-on pacing and audio review open.

## Windows verification

The final client passed 141 of 142 checks on the first full run. The remaining test still expected the retired idle atlas. After binding PlayerAnimationTests to the same character layers as the game and comparing against the eight current idle poses, its focused rerun passed. No game code changed for the rerun. In the districts map with scenery active, all 48 default Ashfang frames matched the explicit full outfit byte for byte. The extracted executable matched the build, and the ZIP contained none of the seven retired sheets. Default, recovery and temporary launches stayed running for six seconds each under dummy video and audio.
