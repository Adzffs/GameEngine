# Character appearance and shared actions

10 December 2026 · River Crossing for Windows · based on [42058f6](https://github.com/Adzffs/GameEngine/commit/42058f63c25213ba93b3ba8a441d14c7ad078301)

## Start playing

**Save advisory from the [follow-up playtest](playtest-research-2026-12-10/README.md).** Keep only one saved session open. Close the game before backing up the whole `saves` folder. The [recovery tests](playtest-research-2026-12-10/saves-and-launch.md) found two remaining risks to player progress. [Interrupted editor changes](playtest-research-2026-12-10/interface-and-world.md#u3-keep-interrupted-edits) can also discard an unapplied draft.

Extract the Windows package. Choose **Play Embervale.cmd** to create or resume a character. The editor opens when you start a new character. Press **F4** during play to return to it. Use **Try without saving.cmd** for a temporary equipment test with a wooden shield. These two modes keep their data separate.

![The appearance panel open in River Crossing, showing the copper hairstyle, blue tunic and knee-length trousers](character-fit/2026-12-10/editor.png)

| Control | Effect |
|---|---|
| Up, Down, Tab or Shift+Tab | Move focus between six appearance choices, facing and motion |
| Left or Right | Change the focused choice |
| Q or E | Rotate through all eight directions |
| Space | Cycle through idle, walking, chopping, mining and melee previews |
| Home or Reset | Restore the default draft |
| Enter or Apply | Commit the draft and return to the world |
| Escape, F4 or Cancel | Discard the draft |
| F7 | Toggle trouser length only in the temporary equipment test |

Mouse controls use the same draft. The editor blocks new world clicks, movement keys and inventory input. The world still runs. Existing movement and actions may finish. A higher-priority interaction or death recovery closes the editor without applying the draft. A preview item remains a display prop. Gameplay equipment continues to come from the player.

![The saved character after reopening River Crossing](character-fit/2026-12-10/reloaded.png)

## Appearance and saves

The profile has five skin tones, a shaved head and two hair silhouettes, five hair colours, six tunic dyes, five trouser dyes and two lengths. Hair colour is retained when the head is shaved. The wardrobe uses the original body, fitted top and trouser layers. Hair silhouettes and action arms are native pixel overlays built in code. The approved walk and original PixelLab files are unchanged.

The packaged persistent launcher selects `saves/river-crossing.save`. Apply writes `saves/river-crossing.save.look` immediately. The existing player lifecycle handles normal progress, autosaves and shutdown. Back up **the whole saves folder** with the game closed. Copying only the gameplay file leaves the character with the default look. Starting from a copied profile without the original gameplay save does not restore progress.

The optional profile contains the ASCII signature `EMBERVALE_LOOK_1`, one space, six single-digit IDs and a final line feed. The order is skin, hairstyle, hair colour, tunic, trousers, length. The all-zero descriptor reproduces the original colours and full trousers. Append new choices without renumbering existing IDs. A larger descriptor requires a new signature and migration. Earlier version 13 saves work without conversion.

The [profile writer](../../../src/Persistence/AppearanceProfile.cpp) rejects out-of-range IDs, unrecognised versions, oversized or malformed data, links and conflicting changes. An unreadable profile uses the default appearance and stays protected. Apply reserves an adjacent staging directory, writes and reads back the entire candidate, then renames it into place. A failed write keeps the old character and the pending edit. A pre-existing staging directory blocks replacement. After an interrupted write, close all clients, back up the directory and investigate the old staging contents before moving them aside. The client never promotes an interrupted write. Gameplay and appearance are separate transactions.

## Add an item or palette

1. Use the [held-item guide](CHARACTER_HELD_ITEMS_2026-11-26.md) and [catalogue](../../../assets/embervale/custom-character-pilot/held-items/catalogue.json) for the existing shapes, material ramps, views and grip positions. A compatible metal variant needs a gameplay item entry and a material mapping. It reuses the same body motion.
2. For a different silhouette, supply a compatible item cell and verify its pivot, all facing assignments and near/far order. A different grip or action type requires its own reviewed motion. Changing the cosmetic profile cannot grant an item.
3. Keep source colour IDs separate in [CharacterPalette.h](../../../src/Tools/CharacterPalette.h). The body recolour uses an explicit list of skin shades. Neutral underclothes, eye whites, cloth and metal have distinct rules.
4. Run the [asset check](../../../tools/art/check_character_layers.py), test both lengths and inspect the turn, lift, contact and return at actual game scale. Review new silhouettes during both diagonals and side views.

### Motion review

The previous fitted renderer moved a grid over the entire body. The current [pose calculation](../../../src/Tools/CharacterMotion.cpp) uses per-facing shoulders, projected wrists, bent elbows and separate sleeves with planted feet. The main and second grips share one transform during heavy actions. Existing gathering and melee phases still own contacts and rewards. Only the final part of anticipation adds intermediate display poses.

Review exposed two errors. Moving the arm revealed a stripe where the side-view hand had covered the trousers. The action now restores the hidden fabric. A south-east intermediate and the long item's return also crossed the face. The corrected arc leads with the elbow and holds the return farther forward. Regression tests check the projected centreline independently of the rendered hand. The centreline check does not prove that every future silhouette will clear the face.

### Cost

The original 75 pose cells occupy 33 checked PNGs including the item sheet. They total 92,795 encoded bytes. The shared decoded body and clothing layers use 7,680,000 logical RGBA bytes. The fitted texture estimate peaks at 5,969,920 bytes with the current 75 poses, three outfits during replacement, a shared action cell and four item inks. Standing-pose CPU copies use another 204,800 bytes per complete outfit. These figures exclude normal world textures, driver and allocator overhead.

A local Release software-renderer measurement on this PC timed the character draw and flush, excluding the map, presentation and frame pacing. Median and 95th percentile times were 0.129 and 0.210 ms over 4,096 equipped walk draws, 0.134 and 0.236 ms over 4,096 changed action poses, and 5.86 and 8.36 ms over 100 draft changes. These are measurements from the initial pose build. The subsequent correction adjusts the final south-east recovery angle. GPU performance and other hardware remain unmeasured.

## Reproduce

Use the [Windows prerequisites](GETTING_STARTED.md), SDL 3.4 or later, Python 3.10 or later and a configured UCRT64 shell. The repository launcher accepts `Play-RiverCrossing.cmd --custom-character` for a saved character and `--character-playtest` for the original temporary playtest. No-argument engine startup retains the existing development profile.

```powershell
cmake -S . -B build-client -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DGAMEENGINE_BUILD_CLIENT=ON -DGAMEENGINE_BUILD_GRAPHICS_TESTS=ON
cmake --build build-client --parallel 6
ctest --test-dir build-client --output-on-failure
python tools/art/check_character_layers.py
python tools/check_documentation.py
python tools/package_character_playtest.py build-client Embervale-Character-Update-Windows.zip
```

The packaging script checks each published image and sound against its source, includes the runtime dependencies and licences, excludes saves and refuses to replace an existing archive.

## Verification and scope

The final Windows Release run passed 128 of 128 tests. A separate build with the client disabled passed all 100 headless tests. Those tests also run in the full suite. The packaged build passed the clean extraction check after the south-east motion correction.

| Windows playtest | Value |
|---|---|
| Archive | `Embervale-Character-Update-Windows.zip` |
| Size | 4,519,028 bytes |
| SHA-256 | `ed34d1e53df476da8c93be18e2e5c82c92604c6d8cea53ce8999bf36ea2f8433` |

The profile suite covers valid and malformed files, competing writers, interrupted staging, old-save defaults and temporary isolation. The panel suite uses SDL events for mouse and keyboard editing, restore, Apply, Cancel, repeated opening, bank priority, previews and failed writes. The item suite checks all facings and walk phases, articulated motion, material isolation, grip geometry, foot stability and cache invalidation. The full world tests exercise turns, shield combinations and gathering and melee through the renderer.

The package check uses a clean extraction with the packaged DLLs and a software SDL renderer. A test driver linked to the same client objects exercised fresh play, Apply, shutdown, reload, Cancel, temporary play and a missing item sheet in a disposable copy. The game selected its standard player on missing art. The previously saved look and gameplay bytes remained unchanged on those return visits.

A longer uncoached River Crossing playthrough, visual approval of the new poses and hairstyles, and hardware audio and graphics review remain open. Further fit families and new kinds of equipment need their own compatible art and testing. The character branch remains separate from the default release.
