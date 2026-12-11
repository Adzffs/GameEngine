# Protect the character before the next saved playtest

[Research index](README.md) · [Current autosave contract](../PLAYER_AUTOSAVE_2026-11-20.md) · [Save compatibility](../../03-engine/SAVE_COMPATIBILITY.md)

**11 December follow-up** — The [new Windows candidate](../PLAYER_SAVE_SAFETY_2026-12-11.md) addresses S1 and S2. The evidence below describes the earlier build. The later [launcher and starter candidate](../RIVER_CROSSING_LAUNCHER_2026-12-11.md) implements S3 and adds J1–J3 checks. Final Windows verification remains open.

The two failures below have different causes. A complete, valid file can contain stale progress. A crash recovery routine can destroy good evidence before it knows which file can load. Fixing either alone leaves the other risk.

## S1. Two windows, one slot

**Reproduced on Windows.** Use only a disposable slot with a known initial file. The two test clients were linked against the Windows build objects. They used the same path. No personal saves were touched.

| Step | Action | Persisted position |
|---|---|---|
| 1 | Start sessions A and B from the same fresh character. Leave A idle. | (5, 28) |
| 2 | Move east in B and close B normally. Read the file back. | (9, 28) |
| 3 | Close A normally. Both exits reported success. | (5, 28) |

The final bytes matched the original file. Only position was changed in this experiment. Inventory, quest and skill data share the file, so wider rollback is a risk. No item duplication was demonstrated.

[WorldPlayerPersistenceLifecycle](../../../../src/Persistence/WorldPlayerPersistenceLifecycle.cpp) loads or creates at startup, checks periodic saves and saves on exit. It has no session-long claim on this path. [PlayerSaveFileStore](../../../../src/Persistence/PlayerSaveFileStore.cpp) can replace a file successfully even when the incoming state is older. [AppearanceProfile](../../../../src/Persistence/AppearanceProfile.cpp) separately remembers whether its file existed and what it previously contained. That check does not protect the main player file.

### How other systems handle competing writers

| Approach | What the reference establishes | Use in River Crossing |
|---|---|---|
| Session ownership | [Roblox player data guidance](https://create.roblox.com/docs/cloud-services/data-stores/player-data-purchasing) describes the danger of loading a second session before a previous one has finished saving. | Claim the slot before any recovery, load or creation. A second writer must stop before it can touch sibling files. |
| Version precondition | [Unity Cloud Save write locks](https://docs.unity.com/en-us/cloud-save/concepts/write-locks) compare a value returned by a read against the version on a later write. A conflict requires reconciliation. | Remember the expected bytes or digest and existence state. Recheck before replacement and refresh after each successful commit. |
| Local file exclusion | [Microsoft’s CreateFileW contract](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) defines the effect of opening without sharing. The project’s [Studio writer lock](../../../../src/Content/Edit/StarterWorldDraftFile.cpp) already uses a stable sibling handle on Windows and a nonblocking lock on POSIX. | Reuse the local ownership pattern. A lock on the save file itself can be left behind by replacement. No cloud service is needed. |

### Proposed write path

1. Resolve the intended slot consistently, including relative paths and case aliases. Reject unsupported aliases or unsafe file types. Acquire a stable sibling lock before reconciliation. Keep the handle alive until the final write succeeds or the player explicitly leaves without saving. A leftover filename alone does not prove a live owner. Never unlink an active lock inode.
2. If busy, show the slot name and offer **Retry**, **Choose another character** or **Try without saving**. A temporary session must not create, repair, autosave or update appearance in that slot. Studio’s temporary playtests stay separate.
3. Under ownership, inspect the candidates below. Record the baseline only after a valid load or confirmed empty slot. Compare before each write, including expected absence for a first save. A changed or missing file is a conflict. Preserve the live session, explain the conflict and offer an explicit new copy. Retrying the same stale state on a timer would repeat the risk.
4. Keep the existing monotonic 60-second autosave after a committed tick, 10-second retry for transient I/O, crafting projection, due-death deferral and exit retry or cancellation. Failed startup must never arm saving. Keep the version 13 player format and separate version 1 appearance profile.

A check followed by replacement still has a race against an unrelated process which ignores the lock. The ownership guarantee covers cooperating local writers. Network drives, cloud sync and power-loss durability need separate evidence.

**Pass conditions.** Run two real processes in both close orders. Test concurrent first creation, same path under aliases, two independent slots, an autosave crossing the second launch and a killed owner followed by restart. Simulate an external edit, deletion or new file between checkpoints. Verify the later committed bytes survive, the blocked instance never cleans up files and a genuine transient write failure can still be retried.

## S2. Interrupted saves

**Reproduced on Windows.** Remove the primary from a disposable fixture. Place a valid 1,299-byte player file at its `.tmp` path and a deliberately damaged 25-byte file at `.bak`. Start the saved client. It removed the temporary copy, moved the damaged backup to the primary and then failed to load. The only readable candidate was gone.

[Existing file-store tests](../../../../tests/PlayerSaveFileStoreTests.cpp) cover a valid committed backup taking priority over an uncommitted temporary write. Preserve that rule. The missing check is whether the candidate is usable **before any destructive cleanup**. Earlier protection for a failed primary and the periodic autosave work address separate cases.

### Proposed recovery decisions

Read bounded regular files without modifying them. Record each path, length, fingerprint, format, decoder result and whether the player can be staged in the selected world. Validate older supported versions through the normal loader in isolation. A well-formed record can still fail to restore into a specific world. A permission failure is different from an absent file.

| What was found | Safe next action | What must survive |
|---|---|---|
| No primary, backup or temporary player data | Allow a new slot only after checking for orphaned companion files. | Any unrelated data and other characters. |
| Usable primary | Load it. Explain discrepant recovery copies if present. | Unresolved side files until their status is clear. |
| Missing primary, usable committed backup and a temporary file | Prefer the verified backup. Stage and reopen the restored result before retiring any copy. | The backup and any distinct candidate until verification. |
| Missing primary, bad backup, usable temporary file | Offer **Recover copy** with a new, unused name. Label it as an interrupted write. | Both original files, including the bad one. |
| Bad primary, lone temporary file, multiple ambiguous copies or unsupported version | Keep the originals. Show which candidates validate and let the player choose an eligible copy. Block silent reset. | All uncertain files. A timestamp alone cannot establish a committed state. |
| No usable candidate, access error or failed recovery write | Explain the issue and allow a retry or another slot. | Every original. No automatic empty replacement. |

Keep the optional `.save.look` companion independent. An absent look can use a default. Protect an unreadable or externally changed look and any `.look.pending` evidence from overwrite. Check the six appearance choices before copying. Do not silently attach another character’s cosmetics. If the player copy succeeds but appearance recovery fails, report that separately.

### Why keep a recovery choice

- [The Sims 4 recovery flow](https://help.ea.com/en/articles/the-sims/the-sims-4/how-to-restore-a-previous-saved-game/) lets a player choose an earlier recoverable state. Show slot, world, progress summary and time before the user chooses.
- [Stardew Valley’s troubleshooting guide](https://www.stardewvalley.net/missing-corrupt-save-file-troubleshooting-guide/) recommends preserving a copy and describes a previous-day fallback. [Valheim’s dedicated server guide](https://www.valheimgame.com/support/a-guide-to-dedicated-servers/) describes recent and more widely spaced backups. A later enhancement could keep a bounded history so repeated autosaves cannot immediately displace every good point. Measure size and retention separately.
- [SQLite’s atomic commit article, section 8](https://www.sqlite.org/atomiccommit.html) describes injecting failures and reopening after simulated crashes. Borrow that test approach for the existing files. A database migration is unnecessary for this finding.

**Pass conditions.** Exercise each row with empty, truncated, incompatible and valid inputs. Inject a process exit during temporary write, after close, between each rename, after promotion and before cleanup. Reopen twice. Check original hashes, retained candidates, player state and that exactly one verified recovery copy is selected. Test a destination collision, a full disk and an inaccessible directory. A process interruption test cannot establish power-loss safety.

## S3. One way into River Crossing

**Reproduced and inspected.** A different launch path can make progress look lost even when both save files are intact.

| Entry point in the reviewed package | Current result | Proposed player-facing behaviour |
|---|---|---|
| `Play Embervale.cmd` | Custom character in River Crossing, `saves/river-crossing.save`. | **Continue** names the world and character. **New character** must create a fresh slot and refuse collisions. |
| `GameEngine.exe` without arguments | Development world, `saves/development-player.save`, debug gear and 2,000 Woodcutting XP. | Open the same player front door in the distributed build. Keep a deliberate developer entry point and compatibility for development scripts. |
| `Try without saving.cmd` | Fresh temporary equipment test with a shield. | Clearly label the session as temporary throughout, including F4. Leave saved files untouched. |
| Existing data cannot load | A normal start can fail. | **Recover** displays the inspected choices above. Disable accidental creation over an unreadable slot. |

See [launch parsing](../../../../src/Core/GameLaunchOptions.cpp), [engine startup](../../../../src/Core/Engine.cpp) and the [Windows package builder](../../../../tools/package_character_playtest.py). Keep explicit world and save arguments. Display the selected slot before continuing, following the distinction between resuming, selecting and starting a game in [EA’s save guide](https://help.ea.com/en/articles/the-sims/the-sims-4/how-to-restore-a-previous-saved-game/). Test both launchers from a clean extraction, a different working directory and a path with spaces. Verify the character, location, appearance and unchanged development save after relaunch.

[Next chapter · Mara, tools and inventory](starter-journey.md)
