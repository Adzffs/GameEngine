# River Crossing character selection and the first visit

**11 December 2026** · [Source 64e0319](https://github.com/Adzffs/GameEngine/commit/64e03194397671b1d7b6b78d057caa3042d9b631) · [Pull request 50](https://github.com/Adzffs/GameEngine/pull/50) · [Player instructions](../05-game/CONTROLS_AND_RECOVERY.md) · [Research](playtest-research-2026-12-10/README.md)

**Source candidate. Final Windows build and ZIP verification pending.** The previous [save safety package](PLAYER_SAVE_SAFETY_2026-12-11.md#packaged-replay) has its own launch scripts and checksum. Keep its instructions with that archive.

## S3. One menu for River Crossing

The [entry point](../../../src/main.cpp) and [launch options](../../../src/Core/GameLaunchOptions.cpp) resolve installed playtests against the executable directory. Opening the packaged executable or using **Play Embervale.cmd** selects the same world. A package marker keeps a missing world from falling back to boosted development play. An unpackaged executable without arguments retains the development default. Explicit world and save arguments stay available.

| Action | Result |
|---|---|
| Open the [menu](../../../src/Tools/RiverCrossingLauncher.cpp) | Preview the selected outfit and inspect the saved position, health and tutorial step. A modification time, when available, is shown in UTC. It does not prove that a write finished. |
| Choose a slot | Slot 01 uses `saves/river-crossing.save`. Slots 02 and 03 use `river-crossing-2.save` and `river-crossing-3.save` in the same folder. Each has its own appearance file. |
| New character | Verify the slot is still unused after taking ownership. Save the fresh character before opening the appearance editor. Cancelling the editor keeps the new character. |
| Continue | Compare the selected player bytes again under ownership. If the slot changed or another client owns it, show the menu again. Refresh with F5. |
| Try without saving | Start a fresh temporary custom character. The separate equipment test script still grants a temporary shield. Neither session saves progress. |
| Recover | Inspect the existing recovered slot, backup, interrupted write and retained files. An eligible selection creates a separate verified copy. Select **Recovered slot** to play it. |

**Protect the original folder.** Close all game instances, back up the whole saves folder and test on a copy. The menu stages readable candidates in an isolated world. A character whose position needs the world’s spawn fallback is labelled accordingly. [Slot ownership](../../../src/Persistence/PlayerSaveSlot.cpp) protects cooperating clients. [Startup](../../../src/Persistence/WorldPlayerPersistenceLifecycle.cpp) checks the selection under the lock. A changed recovery source must be selected again. Recovery never overwrites an occupied destination. A valid committed backup with no primary can instead be restored to the original slot with **Restore and continue**.

Appearance and gameplay remain separate files. An unreadable look can leave the player in the default outfit. A gameplay conflict copy does not guarantee a copied look. Co-operating local sessions, external sync tools and sudden power loss have different failure modes. See the [earlier failure matrix](PLAYER_SAVE_SAFETY_2026-12-11.md).

## J1. What Mara counts

The [guide](../../../src/Tutorial/StarterJourney.cpp) derives crafting readiness from current possessions and quest credit from the journal. The main card and **H** share the quest summary. **Accept**, a fraction, **Claim** and **Paid** indicate the state of each basic quest.

| Decision | Equipment | Quest record |
|---|---|---|
| Leave the trees after one normal log | Enough timber for the sword. A second log covers the optional shield as well. | Gathering Basics counts ten normal logs gathered after acceptance. A credited log still counts after crafting or banking. |
| Take three copper and three tin to the furnace | Enough ore for the first sword. | Mining Basics counts five copper gathered while active. Its reward is separate. |
| Craft an optional shield | An early shield is still usable. | For Shield or Shelter, finish Tracks in the Ash and accept the quest from Torren before crafting. |

A deposit must commit while the bank lesson is active. Previous bank contents and a withdrawal cannot advance it. A completed Gathering Basics reward still requires a live conversation with Mara at the end. The [checkpoint tests](../../../tests/StarterTutorialCheckpointTests.cpp) cover both conditions.

## J2. Keeping tools available

During training the [world](../../../src/World/World.cpp) rechecks each sale and drop before changing the inventory. It protects the last usable axe and pickaxe, including the case where two sales are queued. A spare in the bank or equipment can count. An upgrade above the player’s level cannot. The shop marks protected items **KEEP**. Protection ends after the tutorial is completed or skipped.

For a missing tool the guide checks usable equipment, the bag, the bank, the player’s recovery pile and visible ground items supplied by the world. The purchase path uses the shop price, carried and banked coins, space for the transaction and the current state of Tracks in the Ash. No tradable replacements are created. The [original recovery route](playtest-research-2026-12-10/starter-journey.md#j2-when-the-tools-are-gone) is evidence for one starting balance. An older character with no tools, no funds and an already spent reward still needs a complete recovery playtest. No loan scheme was added.

## J3. Room for the first reward

Before the player starts a fight during the introductory combat step, the game checks the target’s guaranteed rewards plus each possible weighted result against a copy of the inventory. This leaves reward randomness untouched. The current Mossling requires two free bag slots. With fewer slots, the guide points to the bank.

Delivery still uses the atomic inventory operation. If space disappears during the fight the guide reports the failure. There is no stored claim. After a reload the guide asks for a deposit without claiming a previous delivery. The receipt exists only for the session. Player save version 13, appearance version 1, combat tuning, drop rates and prices are unchanged.

## Verification

The Windows workspace disconnected during the last rebuild. The source candidate was assembled against the reviewed GitHub parent. The final menu changes, including timestamps, retry selection and the reconstructed background, have not been checked in a complete build of this commit. The following observations apply to the interim local implementation.

| Check | Observed result |
|---|---|
| Windows Release with the client and graphics disabled | 104 of 104 CTest entries passed, including the new [starter lesson cases](../../../tests/StarterLessonSafetyTests.cpp). |
| Focused client configuration | [Launcher interactions](../../../tests/RiverCrossingLauncherTests.cpp), [save safety](../../../tests/PlayerSaveSafetyTests.cpp) and starter lesson tests passed before the last menu changes. The headless checks overlap the first row. |
| Disposable software-rendered sessions | Opening the menu created no saves. Slots 01–03 opened, including a mouse-selected slot. A damaged primary and readable interrupted save produced a playable separate copy. The two source files retained their original bytes. |
| Python discovery | 79 passed and two symbolic-link cases were skipped out of 81. |
| Final candidate | GitHub file hashes checked. Complete client suite, packaged relaunch, real hardware and an uncoached visit remain open. |

### Repeat on the pinned source

Use [Windows setup](GETTING_STARTED.md) with SDL 3.4 or newer. Run the following from the checkout root in a configured PowerShell session with the compiler, SDL runtime, CMake, Ninja and Python available. Use new build directories. The two CTest results overlap.

```powershell
cmake -S . -B build-menu -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DGAMEENGINE_BUILD_CLIENT=ON -DGAMEENGINE_BUILD_GRAPHICS_TESTS=ON -DGAMEENGINE_BUILD_CONTENT_TOOLS=ON
cmake --build build-menu --parallel 6
$env:SDL_VIDEODRIVER = 'dummy'
$env:SDL_AUDIODRIVER = 'dummy'
ctest --test-dir build-menu --output-on-failure
cmake -S . -B build-core -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DGAMEENGINE_BUILD_CLIENT=OFF -DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF -DGAMEENGINE_BUILD_CONTENT_TOOLS=ON
cmake --build build-core --parallel 6
ctest --test-dir build-core --output-on-failure
python -B -m unittest discover -s tests -p 'test_*.py'
python -B tools/check_documentation.py
```

After passing checks, use a new shell for visible play. The [package builder](../../../tools/package_character_playtest.py) requires an unused output path and the UCRT64 installation. Record the printed size and SHA-256 with the tested revision.

```powershell
python -B tools/package_character_playtest.py build-menu Embervale-River-Crossing-Windows.zip
```

1. Extract into a new folder with spaces. Start the executable from another working directory. Compare it with the Play script. Check that first entry and temporary play leave a separate development save unchanged.
2. Save a distinct look and location in each slot. Close normally. Relaunch through the other entry point and verify each look, location and journal. Retry a busy slot after its owner exits.
3. On disposable copies, change a selection between preview and entry. Test an orphaned look, damaged primary, missing primary with a readable backup, readable interrupted file and occupied recovery destination. Hash originals before and after explicit recovery. Reopen twice.
4. Repeat the [short and prepared starter routes](playtest-research-2026-12-10/starter-journey.md). Cover skipped acceptance, an unusable upgrade, two queued sales, a spent side reward and zero, one and two free slots. Fill the bag after a fight starts and compare the message with the actual inventory.
5. Record native rendering, sound, keyboard focus and an uncoached visit separately. The [remaining input issues](playtest-research-2026-12-10/interface-and-world.md) and [first-fight experiment](playtest-research-2026-12-10/combat.md) remain separate work.

### 12 December follow-up — standalone appearance persistence regression

Order 1 (S1–S3, QA-002 / GAME-011, #52): extend the existing [appearance profile tests](../../../tests/AppearanceProfileTests.cpp), not the runtime writer. The tests exercise external creation of a default look after an absent snapshot, deletion after a present snapshot, replacement with a directory containing foreign data, hard-linked and symbolic targets, dangling symbolic targets, and a fresh open after conflicts are resolved. They check that the original gameplay bytes, linked targets and foreign files stay intact and that the writer removes only its own staging directory. Link fixture failures print explicit skips on hosts without the capability.

The four original source/test blobs were reconstructed from the GitHub connector and checked against their Git blob IDs at `aad4cfaa9417199308292e3c44545c8e47769544`. On Linux, GCC 14.2.0 compiled the standalone writer and existing test harness with C++20, `-Wall -Wextra -pedantic`: the baseline passed 34 assertions and the extended suite passed 42 assertions, including all link fixtures (zero skips). The extended suite also passed with UndefinedBehaviorSanitizer and no reported undefined behaviour. The tested extended test blob is `b483ad75f48f84d8b10301a0168edfb0b3208ea0`.

Reproduce from the checkout root on a suitable Linux host:

```sh
g++ -std=c++20 -Wall -Wextra -pedantic -Isrc src/Persistence/AppearanceProfile.cpp tests/AppearanceProfileTests.cpp -o /tmp/embervale-appearance-test
/tmp/embervale-appearance-test
```

This is component evidence, not an end-to-end release gate. Full checkout was blocked by GitHub DNS resolution in the execution environment. Native Windows rename/link behaviour, the actual launcher and SDL tests, concurrent non-cooperating filesystem mutation during a write, power loss, and packaged relaunch remain unverified. No save format, runtime behaviour, roadmap task status or release decision changes. The existing order-1 verification remains open.
