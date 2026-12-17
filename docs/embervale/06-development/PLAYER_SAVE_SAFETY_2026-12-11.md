# Protecting saved characters in River Crossing

**11 December 2026** · [Source and tests](https://github.com/Adzffs/GameEngine/commit/5d1c91417c7b9b708a4fd59cf9ced03454b4d783) · [Player instructions](../05-game/CONTROLS_AND_RECOVERY.md#recover-a-character) · [Original reproductions](playtest-research-2026-12-10/saves-and-launch.md) · [Current status](../01-current-state/CURRENT_STATUS.md)

**Version note** — This report describes the save safety ZIP. The later [character launcher candidate](./RIVER_CROSSING_LAUNCHER_2026-12-11.md) changes the launch and recovery menus. Its verification is tracked separately.

The 10 December Windows build could lose a character’s newer progress in two ways. An idle session could save over a later session’s work. A damaged backup could displace the only readable temporary file. The new Windows candidate blocks a second saved session, checks the original bytes before saving and can recover a separate character while preserving the source files.

## What changed for players

| Situation | Result in this build |
|---|---|
| Same slot is already open | **Retry** after closing its owner, **Try without saving**, or exit. A different slot remains available independently. |
| The file changed, appeared or disappeared between saves | Automatic writes pause. Closing offers **Save a copy and exit**, **Return to game** or **Exit without saving**. The separate copy contains live gameplay progress. Appearance stays with the original slot. |
| Original save is usable | The game uses it. A different backup or interrupted write is kept under an appended `.retained` name after verification. |
| No primary, valid committed backup | The game stages the backup in the chosen world, creates the missing primary, reopens it and compares its bytes. A different temporary file remains recoverable. |
| Broken primary, damaged backup without a primary, or only a temporary file | No automatic reset or promotion. Preserve the folder. Use **Recover Embervale.cmd** in the new package to choose a candidate. |
| Only a look, pending appearance or retained record is present | Creation stops so another character cannot inherit orphaned data by accident. |
| No character or companion data | A saved session reserves the slot. The player file is written at the first successful checkpoint or normal exit. |
| Destination already contains data, a retained name is occupied by different bytes, or a file is inaccessible | Existing files stay in place. A conflicting transaction file blocks new writes until it can be preserved safely. Use an unused destination or move the obstructing file to a separate backup with the game closed. |

Close the game and copy the **whole saves folder** before attempting recovery. Older clients do not honour the new ownership rule. Keep installations separate. Do not delete lock files to force access.

## Implementation

- [Slot reservation](../../../src/Persistence/PlayerSaveSlot.cpp) resolves an absolute parent and holds a stable `.lock` sibling. Windows uses an unshared handle. POSIX uses a nonblocking exclusive `flock`. Process exit releases ownership. The empty file stays in place across restarts. Nonempty locks, reserved suffixes and linked save files are refused. [Launch checks](../../../src/Core/GameLaunchOptions.cpp) also separate recovery paths from the selected world.
- [Session lifecycle](../../../src/Persistence/WorldPlayerPersistenceLifecycle.cpp) obtains ownership before loading, pins the exact bounded bytes or confirmed absence, and refreshes them only on commit. A failed startup drops the claim. A failed shutdown retains it for retry. A successful final save or verified progress copy releases it. Temporary sessions bypass this lifecycle.
- [File store](../../../src/Persistence/PlayerSaveFileStore.cpp) separates file inspection, selection and completion. [World](../../../src/World/World.cpp) reconstructs the candidate and checks the spawn before completing recovery. A new write checks the expected revision before staging and again before replacement. Unknown transaction files block replacement. On failed rollback both candidates survive.
- [Engine](../../../src/Core/Engine.cpp) and [renderer](../../../src/Graphics/Graphics.cpp) distinguish a persistent conflict from transient errors. The ordinary 60-second checkpoint, ten-second retry, death deferral, crafting projection and controlled exit remain. A stale session cannot use a later timer or repeated shutdown to overwrite a changed slot.
- The player schema stays at **version 13**. The optional [appearance file](../../../src/Persistence/AppearanceProfile.cpp) stays at **version 1**. On explicit recovery, `--custom-character` requests the source slot’s current saved appearance. All six choices must validate. A pending or invalid look is preserved and reported separately. A historical player file cannot establish the exact outfit worn at that earlier time.

## Recovery from the command line

Run these commands from an extracted **11 December** package. The first command checks an interrupted write against River Crossing and exits. The second plays the verified copy. Use an unused destination. In a source build, point to the built executable and run from the repository root.

```powershell
.\GameEngine.exe --world content\worlds\river-crossing.blockout.json --custom-character --recover-copy saves\river-crossing.save.tmp --save saves\river-crossing.save.recovered.save
if ($LASTEXITCODE -ne 0) { throw "Stop here and preserve the original files." }
.\GameEngine.exe --world content\worlds\river-crossing.blockout.json --custom-character --save saves\river-crossing.save.recovered.save
```

Only run the second command after successful recovery. Replace the source filename with the exact candidate you want. A committed `.bak` normally takes precedence over a `.tmp`. Omit `--custom-character` on the copy command to recover only player data. Never use the interrupted file as a live `--save` slot.

## Windows verification

| Check | Observed result |
|---|---|
| Release client with SDL dummy video and audio | **132/132** CTest entries passed, including 103 headless, 11 client and 18 graphics |
| Independent Release with client and graphics disabled | **103/103** passed. These overlap the first run. |
| Python discovery | **81 run**, 79 passed, two skipped because symbolic links were unavailable in the editor recovery and world art suites |
| [Two-process ownership](../../../tests/PlayerSaveOwnershipTests.py) and [session regressions](../../../tests/PlayerSaveSafetyTests.cpp) | Second launch before first write, relative and case aliases, independent slot, checkpoint, clean exit, kills before and after saving, and repeat opens. External creation, deletion and same-length valid edits preserved, retries suspended, live copy verified. |
| [Interruption matrix](../../../tests/PlayerSaveCrashTests.py) and [test probe](../../../tests/PlayerSaveCrashProbe.cpp) | Nine abrupt exits. First save and replacement at partial write, close, promotion and before cleanup, plus replacement after moving the original to backup. Two independent reopens per case checked coins and exact files. Injection code is confined to the separate probe. |
| [File-store tests](../../../tests/PlayerSaveFileStoreTests.cpp) and [world staging](../../../tests/WorldPlayerPersistenceTests.cpp) | Empty, damaged, truncated, oversized and unsupported backups, lone temporary files, failed spawn validation, retained-name collisions and committed backup precedence |
| [Real client recovery](../../../tests/PlayerSaveRecoveryCliTests.py) | Verified bytes and appearance, double reopen, incompatible looks, pending evidence, occupied targets, live source and live destination in River Crossing |
| [Engine](../../../tests/EnginePlayerPersistenceLifecycleTests.cpp) and [SDL feedback](../../../tests/PlayerSaveGraphicsTests.cpp) | Post-tick checkpoint, retry after a storage obstruction, persistent conflict warning, shutdown refusal and unobscured bank panel |

Use the configurations in [Testing](TESTING.md). To repeat the focused checks after building all targets, run the following from the repository root with the appropriate build directory.

```powershell
ctest --test-dir build-client -R "PlayerSave|PlayerAutosave|WorldPlayerPersistence|EnginePlayerPersistence|GameLaunchOptions" --output-on-failure
```

### Packaged replay

[The packager](../../../tools/package_character_playtest.py) produced `Embervale-Save-Safety-Windows.zip`, **4,551,274 bytes** and **98 files**. SHA-256 for this particular archive is `d4a35e88c94da091e5a4a4c0de85c52c426190ced49a8f44503293b68bfd1def`. A rebuild can differ in archive metadata. The archive contains no player saves or test executables.

A clean extraction into a path with spaces used the packaged DLLs, dummy video/audio and a separate event driver linked to the client objects. The driver applied a look and wrote a 1,299-byte save at (5, 28). A live owner blocked recovery and a temporary session left player data intact. After walking east to (9, 28), the test moved that save to `.tmp`, placed a damaged 25-byte `.bak` beside it and left the primary absent. The packaged **Recover Embervale.cmd** copied the interrupted file and valid 24-byte look. The recovered character reloaded at **(9, 28)**. The original temporary, backup and appearance files remained byte-identical. The test driver stayed outside the archive.

## GitHub integration review

The comparison is pinned to [the pre-fix character branch](https://github.com/Adzffs/GameEngine/commit/b14dcb24a92ca5c443691cc2a1d58982f489f3a2). The [default branch](https://github.com/Adzffs/GameEngine/commit/756d207d2715360289841c0b59c1b92e35f62670) was twelve commits behind that snapshot with no additional commits on its side.

| Pull request | Finding and disposition |
|---|---|
| [#49 · Eight-way walk](https://github.com/Adzffs/GameEngine/pull/49) | [Comparison](https://github.com/Adzffs/GameEngine/compare/42058f63c25213ba93b3ba8a441d14c7ad078301...b14dcb24a92ca5c443691cc2a1d58982f489f3a2) shows its tip is an ancestor. The character branch already carried all its work and three further commits. Supersede this draft with the combined character review. |
| [#48 · PixelLab and modular animation](https://github.com/Adzffs/GameEngine/pull/48) | [Comparison](https://github.com/Adzffs/GameEngine/compare/b14dcb24a92ca5c443691cc2a1d58982f489f3a2...2c7b9155ec7dc561046aeb0613a88375041f6393) shows seven commits unique to the draft and eighteen on the character side. Preserve the [original tip](https://github.com/Adzffs/GameEngine/tree/2c7b9155ec7dc561046aeb0613a88375041f6393) and [verified archive branch](https://github.com/Adzffs/GameEngine/tree/archive/pixellab-walking-2026-11-21) separately. Its older engine, renderer and planning changes overlap newer work. |

Of 181 paths in the #48 comparison, 159 were absent from the character tree. They comprise 111 [walking pilot files](https://github.com/Adzffs/GameEngine/tree/2c7b9155ec7dc561046aeb0613a88375041f6393/assets/embervale/pixellab-pilot), 26 [modular equipment files](https://github.com/Adzffs/GameEngine/tree/2c7b9155ec7dc561046aeb0613a88375041f6393/assets/embervale/equipment-modular-pilot), 16 reports and evidence files, five [authoring tools](https://github.com/Adzffs/GameEngine/tree/2c7b9155ec7dc561046aeb0613a88375041f6393/tools/art) and one [regression suite](https://github.com/Adzffs/GameEngine/blob/2c7b9155ec7dc561046aeb0613a88375041f6393/tests/test_modular_equipment.py). The other 22 paths already existed. No historical art was copied over the [active held-item implementation](../../../src/Tools/CharacterHeldItems.cpp).

Keep the [rejected masking experiment and pose correction](https://github.com/Adzffs/GameEngine/blob/2c7b9155ec7dc561046aeb0613a88375041f6393/docs/embervale/06-development/MODULAR_AXE_OCCLUSION_FIX_2026-11-22.md), [production plan](https://github.com/Adzffs/GameEngine/blob/2c7b9155ec7dc561046aeb0613a88375041f6393/docs/embervale/05-game/MODULAR_EQUIPMENT_ANIMATION_PLAN.md) and [equipped-walk handoff](https://github.com/Adzffs/GameEngine/blob/2c7b9155ec7dc561046aeb0613a88375041f6393/docs/embervale/06-development/PIXELLAB_EQUIPPED_HANDOFF_2026-11-21.md). The last record mentions local-only material. The archive covers committed files only. Reassess source compatibility, grip-clearance tests and visual acceptance before any future port.

The documentation check covered 155 Markdown files and 2,214 links, found all pages reachable and confirmed agreement on 102 backlog tasks. It checks local destinations and anchors. It does not validate the contents of external sites.

## Remaining limits

These checks cover cooperating local clients and simulated process exits on Windows. An older client or third-party writer can ignore the lock and race a filesystem replacement. Cloud sync, network filesystems, malicious path changes, full-disk behaviour, power loss and native POSIX execution remain unverified. The SDL checks used software rendering. Native dialog interaction, hardware rendering, audio playback and an uncoached playtest still need human review.

The [next roadmap step](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order) is S3. Direct executable launch still selects the development profile. The package launchers identify the original, temporary and recovered routes. A unified character selector and a full recovery browser remain open.


## 17 December 2026 — revalidate staged save selection

Roadmap order 1 / QA-002, REL-002; #52 and #53 remain open. Reviewed default branch 756d207d2715360289841c0b59c1b92e35f62670, both roadmap versions, thirteen open PRs and two issues, including the latest #56 comparator coverage and #61 combined pin da740f14d41131b7ebf6eb1a47a371062427d674. Burger's #51 remains proposed lore. No other sibling changed-file list contains the three paths in this increment. This focused draft is stacked on #56 at fde8741879932933284a9403d1c35cf40c836c40; the existing integration snapshot is not modified.

World selects save bytes, reconstructs the player, validates spawn, then calls FinishLoad before registering the player. Previously FinishLoad skipped primary verification if no sidecars existed, so a sequential external replacement or deletion between these calls was accepted. It also copied a selected backup before checking that the bytes still matched; a different backup could become the primary even though FinishLoad returned failure. The change always rechecks primary bytes and rechecks a selected backup before copying; a stale selection fails with SAVE_CONFLICT, without retiring evidence. Unchanged primary and unchanged backup still succeed. This is not a filesystem lock or protection against an adversarial writer racing between the new check and copy.

Seven deterministic filesystem scenarios were run in a disposable Linux directory with GCC 14.2.0, C++20, -Wall -Wextra -Wpedantic -Werror (misleading-indentation suppressed for the compact harness), fatal UBSan. The extracted old FinishLoad function (Git blob cbf78b3a69c1794f31bd5cad590a6be713ee635d, final LF included) passed 18/23 checks, incorrectly accepting replacement/deletion of the primary and creating a primary from the changed backup. The extracted corrected function (blob 4c076daf8d2eff32164bda080287d81e547ee36b) passed 23/23. The probe uses real filesystem operations, stand-in result/Inspect/Retire helpers and plain test bytes, not the production codec, full store or World. New production regression cases in PlayerSaveFileStoreTests exercise the actual Select/FinishLoad interfaces with valid canonical saves, including both successful controls and preservation of a distinct pending file. They are source-reviewed, not compiled or executed: native checkout still fails DNS resolution.

Reference: https://en.cppreference.com/cpp/filesystem/rename (logical filesystem replacement does not guarantee physical durability). Next: run the full PlayerSaveFileStoreTests and WorldPlayerPersistenceTests targets on the pinned integrated build, review this draft into #56 and refresh #61 before claiming integrated acceptance. No schema, lore, CI or release gate change.
