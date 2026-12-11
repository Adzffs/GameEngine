# Development Player persistence

**11 December 2026** · [Autosave implementation](https://github.com/Adzffs/GameEngine/commit/fa5e0e93efa71ac60519287cfd9a35b328ec6270) · [Autosave policy](embervale/06-development/PLAYER_AUTOSAVE_2026-11-20.md) · [Character saves](embervale/05-game/CONTROLS_AND_RECOVERY.md)

**Saved sessions** — [The 11 December implementation and failure matrix](embervale/06-development/PLAYER_SAVE_SAFETY_2026-12-11.md) cover cooperating local clients. Reserve a stable `.lock` sibling before load, recovery or creation. Reject a competing writer. Hold the claim across checkpoint and shutdown retries and release it on a successful final write, failed startup or destruction. An empty file can remain when the handle closes.

The saved River Crossing launcher supplies `saves/river-crossing.save`. Its version 1 appearance profile appends `.look` and commits separately on Apply. Player data remains version 13. A temporary look never writes either file.

A direct launch selects `saves/development-player.save` relative to the working directory. Imported-world and fresh-profile launches are temporary by default. `--no-save` stays temporary. `--save` opts into the same lifecycle. Launch validation separates the save, lock and recovery files from selected world content. See [launch examples](embervale/06-development/GETTING_STARTED.md).

EngineConfiguration::developmentPlayerSavePath controls this application policy. Its default nullopt preserves the nonpersistent Engine path. World neither selects a path nor starts a timer. Runtime entity IDs are assigned afresh and are not persistent identities.

Startup can create a parent directory and lock before the first save. A new player requires an empty slot without orphaned companion data. A valid primary wins. When it is missing, a committed backup must pass the decoder, player reconstruction and spawn checks before being copied and reopened. A temporary write alone never becomes live automatically. Use [explicit recovery](embervale/06-development/PLAYER_SAVE_SAFETY_2026-12-11.md#recovery-from-the-command-line) for an unused destination.

After each completed World tick, Engine polls WorldPlayerPersistenceLifecycle. The first steady-clock deadline is 60 seconds after successful startup. Successful checkpoints reset that interval. Catch-up produces one current snapshot. Ordinary storage or crafting failures leave the lifecycle active and retry after ten seconds.

A due save waits while the player is dead and runs on the first committed living/respawn tick. Crafting cursor/grid items are projected into saved inventory without live mutation or closing the session. Insufficient capacity rejects before writing and preserves the old save and live items.

A changed, newly created or missing primary fails the exact-byte precondition and pauses retries. Shutdown offers a separate verified copy, return to the game or explicit unsaved exit. No timer can overwrite a conflicted slot. Normal saves refresh the expected bytes. A successful shutdown disarms saving. See the [player instructions](embervale/05-game/CONTROLS_AND_RECOVERY.md#saving-and-closing).

The synchronous store uses bounded text reads, verified temporary output and replacement with rollback. Process interruptions were exercised before, during and after replacement. Changes after the last completed save can be lost. Slow ticks, death or storage failures can extend that interval. Power loss, noncooperating writers, cloud sync and network filesystems require separate evidence.

[November autosave policy](embervale/06-development/PLAYER_AUTOSAVE_2026-11-20.md) records the earlier timing and gameplay boundaries. [December playtest findings](embervale/06-development/playtest-research-2026-12-10/saves-and-launch.md) explain the two additional regressions.
