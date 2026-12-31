# Visual starter-world editor shell (STUDIO-030 first slice)

**10 December 2026** · [Run the editor](#run) · [Play a draft](#play-this-draft) · [Undo](BOUNDED_UNDO_REDO.md) · [Recover a draft](EDITOR_RECOVERY.md) · [Publish](WORLD_PUBLICATION.md)

The current map uses schema 4. Open the [checked-in world](../../../content/worlds/river-crossing.blockout.json) for the workshop. Studio preserves building shells during supported edits. The game and editor tools should come from the same checkout.

**20 November current follow-up:** [Private editor recovery](EDITOR_RECOVERY.md) now records accepted edits and offers validated restore to a new draft. The [recovery verification](../06-development/EDITOR_RECOVERY_2026-11-20.md) passes 113/113 Linux SDL checks, 94/94 standalone headless and 53/53 Python units per interpreter, plus a native changed-original restore. The phase notes below retain their original dates; deferred automated-test statements describe those historical snapshots, not the current suite. Full accessibility/Windows acceptance remains open.

**Current publication follow-up:** **Versions…** now validates the saved draft, publishes a fresh named version, verifies selected versions and starts the selected map in an isolated temporary game process. Choose an earlier version for the next rollback launch. See [world publication](WORLD_PUBLICATION.md) and [publication verification](../06-development/WORLD_PUBLICATION_2026-11-20.md). The preceding recovery counts belong to that historical source; current checks are 116/116 SDL, 96/96 headless and 64/64 Python units per interpreter.

## Run

For the current River Crossing world, open `content/worlds/river-crossing.blockout.json`
instead of the baseline fixture below. The [world pack](../../../content/worlds/README.md)
contains the launch command and actual-data map overview. Studio uses the same
shared terrain/placement/history workflow, with **Fresh player** selected for play.

Build the content tools, then from the repository root run:

```sh
python3 tools/embervale_world_editor.py tests/fixtures/content/development-starter.snapshot.json --tool build-headless/EmbervaleWorldMove
```

On Windows, use `python` and the path to the built `EmbervaleWorldMove.exe`.
Python 3 and its standard-library Tk desktop module are required; no Python packages are installed by the tool. The snapshot must be a valid existing development starter-world JSON file.

The viewport displays the complete terrain grid with scrollbars and placement markers. Use the **− / + / Fit** toolbar controls or **Ctrl+mouse wheel** to zoom (Ctrl+0 fits the map). The tile coordinate under the pointer is shown in the toolbar. Zoom preserves the authored tile under the mouse cursor, or the viewport centre for toolbar/keyboard zoom; scrollbars and tile selection continue to use world coordinates. Very small tiles display the player spawn as a white square rather than an unreadable @ glyph. Click a placement or select it from the sidebar to inspect its stable ID, definition and tile. Click an empty destination tile to propose a move. The shared C++ `MovePlacement`, runtime validator and `History` determine whether it succeeds; invalid destinations leave the source and current editor state unchanged. Use Ctrl+Z / Ctrl+Y or the buttons for undo / redo. **Save new draft** opens a filename chooser and publishes only a fresh sibling JSON file through the existing guarded C++ writer. Filenames containing spaces are supported by the terminal session. The original snapshot and player saves are never changed by the GUI.

## Move existing NPC and enemy homes

**Select / move** also moves existing NPC and monster spawn/home
points. Select a character in the list or map, then click a clear destination.
Undo/redo, validation, overlays and save/reopen use the same shared C++ command.
The inspector shows **Spawn / home**; removing actors remains disabled.
Character identity and quest/dialogue/shop bindings remain fixed. Monster behaviour
settings can be edited separately through **Spawn settings…**, as described below. Home movement alone does not change the world schema or allocate an
object ID. Use the editor and C++ tool from the same branch.

See the [original home movement record](../06-development/STUDIO_SPAWN_MOVE_REVIEW_2026-11-19.md) for what was built then. [Current checks](../01-current-state/CURRENT_STATUS.md#executed-checks) include the editor bridge. A specific manual workflow still needs its own evidence.


## Configure existing monster spawns

Select a monster and press **Spawn settings…**. Edit its wander radius/interval,
spawn cap, respawn checkbox and respawn delay, then press **Apply settings**.
Set radius and interval to 0 for a stationary monster. A delay of 0 uses the
enemy type's normal timing; positive ticks override it for this spawn.
Disabling respawning clears its unused delay. Named NPC settings are read-only
because the current runtime keeps them unique, stationary and non-respawning;
their homes can still be moved on the map.

The cap is an upper limit for authorized runtime creation, not a population
target: raising it does not add extra enemies. The accepted settings appear in
the inspector and share undo/redo, save/reopen and isolated draft launch with
other edits. An invalid setting leaves the current draft and history intact.

An actual spawn setting change raises older drafts to at least schema 3. A schema-4 map stays at 4 and keeps its building shells. Undo retains the newer format and reserved IDs. Use matching game and editor binaries. Player save version stays unchanged. See the [edit implementation](../../../src/Content/Edit/StarterWorldEdit.cpp).

The terminal equivalent is `spawn <id> <radius> <wander-ticks> <cap> <0|1> <delay-ticks>`.
For limits and timing semantics see [ADR-019](../07-decisions/ADR_019_BOUNDED_SPAWN_SETTINGS.md).
See the [original spawn settings report](../06-development/STUDIO_SPAWN_SETTINGS_2026-11-19.md) and [later test results](../01-current-state/CURRENT_STATUS.md#executed-checks). Interactive editor acceptance remains separate.

## Create and remove resources/stations

Choose a type in **Place a resource or station**, press **Place selected type**,
then click a free map tile. The palette includes normal/oak/willow trees,
copper/tin/iron/coal rocks, a furnace, crafting table and bank. Select an object
and press **Remove selected**, or Delete while the map/placement list has focus.
NPC/enemy homes can be moved as described above; monster settings have their
own dialog while actor bindings remain fixed. Return to **Select / move** to move an existing
placement. Rejected edits preserve the world, allocator and history.

Creation, removal, moves and terrain paint share Ctrl+Z/Ctrl+Y history. Saving,
reopening, collision/access overlays and **Play this draft** use the same C++
candidate. The editor checks the complete canonical snapshot, including new
definition bindings, before accepting a reply or saved draft.

Creating or removing a placement raises a version-1 draft to schema 2 and preserves any higher schema. New IDs use a persisted
sequence that never rewinds on removal or undo. Undo can therefore restore the
visible map while leaving unsaved format/ID reservations; save a new draft to
preserve those reservations. Existing version-1 files retain their historical
rules, and player-save formats are unchanged. See [ADR-018](../07-decisions/ADR_018_BOUNDED_OBJECT_PLACEMENT.md).

The terminal session exposes the same operations:

```text
place resource.normal_tree 40 20
place station.furnace 42 20
remove resource.authored.000001
undo
redo
snapshot
save new-placement-draft.json
```

`snapshot` returns the complete authoritative JSON between explicit delimiters.
All commands still target a named source revision; saving only creates a fresh
sibling. [Executed checks and visible tree-gathering acceptance](../06-development/STUDIO_PLACEMENT_VERIFICATION_2026-11-19.md).

The remaining sections retain the earlier implementation/verification history;
the dated placement record supersedes their older scope limitations.

## Inspection overlays

**Reachability** adds green stippling to tiles connected to player spawn and
yellow highlights to reachable cardinal approach tiles for the selected
resource/station. The inspector reports their count. This static preview uses
the current verified terrain and placements: water and resources/stations
block access; NPC/monster spawn markers do not. Cardinal flood fill matches
the starter importer's connectivity rule and prevents diagonal corner cutting.
The C++ validator still accepts or rejects every edit. This display does not
predict moving actors or runtime combat/path changes. Toggle it off for an
unshaded map; selection, edits and undo/redo recompute the preview on repaint.

Toggle **Static collision** to mark water and resource/station tiles with red
outlines and diagonal strokes. This matches the starter importer static-blocking
rules; it does not predict moving actors or prove route reachability. Toggle
**Spawns** to mark the player, NPC and monster starting tiles in cyan, with text
labels at larger zoom levels. Both overlays use the current verified terrain
and placement response, so moves, paints and undo/redo update them on repaint.
They are read-only display options and do not enter history or saved content.

## Play this draft

Build the SDL client and launch Studio with `--tool build-client/EmbervaleWorldMove.exe`
on Windows (omit `.exe` elsewhere). **Play this draft** prompts to save unsaved
changes, validates a private temporary snapshot through the C++ importer, then
launches the adjacent `GameEngine` with `--world <private-copy> --no-save --profile fresh`
by default. Select **Development** next to the button to use the boosted
development character instead. **Fresh player** starts at level 1 with bronze
tools, the normal tutorial and no developer godsword. See the [fresh-player
contract](../05-game/FRESH_PLAYER_PROFILE.md). The selector affects the next
launch and neither profile reads or writes a persistent save.
Use `--game <executable>` when the game lives elsewhere. Closing or cancelling
the save dialog keeps editing without starting a game. The private snapshot
remains available until the game exits, then is removed. A running playtest
disables another launch and Studio asks you to close the game before exiting.
Player progress is temporary; the source world and player saves are untouched.

Use the [fresh profile](../05-game/FRESH_PLAYER_PROFILE.md) to assess progression. The earlier button test below predates the profile selector. Manual review of a newer workflow needs its own record.

On 19 November 2026 the button was exercised visibly on Windows against the
real SDL client: it launched the saved world, showed the moved tree, disabled
duplicate launch, and returned to its ready state after normal game exit.
The seven real bridge regression scenarios and 36 Python contract/viewport
tests passed. The new scenario verifies C++ validation of the private copy,
exact launch arguments, dirty-state rejection, duplicate rejection, stale
saved-world rejection and temporary snapshot cleanup. The actual game launch
is mocked only in that regression; the visible button smoke used the real game.

## File state and reopening

The title shows an asterisk and the toolbar says **Unsaved changes** when the
current authoritative world differs from the last verified save. Undoing back
to that world clears the indicator. A failed or cancelled save does not clear
it. Closing or opening another draft offers Save / Discard / Cancel; cancelling
the save keeps the current world open. **Open draft…** validates a selected
world before replacing the editor session. **Reopen last saved** starts a fresh
session from the verified draft, with the same unsaved-change protection.
Draft saves remain create-only sibling files; reopening starts a new history.

Visible Windows acceptance on 19 November 2026 at `14a062a`: moving a tree
set the title asterisk and unsaved indicator; Cancel in the close warning
preserved the edit, and undo to the original world cleared the indicator.
Open draft loaded the earlier user-saved world with its tree at (22,11).
The native Save dialog published `file state acceptance.json`, and Reopen
last saved loaded that file with the placement preserved and zero history.
After another move, choosing Yes in the close warning opened the Save dialog;
cancelling that dialog kept the editor open, dirty, with the moved tree intact.
The 36 Python contract/viewport tests and six real bridge cases also passed.

**Scope of evidence** · The earlier acceptance sessions apply to the versions they tested.
**Scope:** Terrain, current resource/station placement, actor homes and bounded monster settings with history, guarded drafts and isolated launch. Broader STUDIO-030 acceptance remains open.

## Authority, revision and boundaries

This is a deliberately thin standard-library Python/Tk shell. It reads the source JSON to draw *base terrain and metadata only*. It neither edits JSON nor determines authoritative validity. Every edit, undo, redo and save is passed as commands to `EmbervaleWorldMove --session`; the entire bounded command history is replayed in a short-lived process and the GUI re-reads both the C++ placement list and the **actual terrain rows at its history cursor** before repainting. Python never guesses inverse terrain from recorded commands. A rejected command does not get appended to the history. To avoid a fragile streaming-text subprocess protocol, the first shell uses a bounded history of 256 commands with a 20-second invocation timeout.

A new optional `--expected-hash <sha256>` flag on `EmbervaleWorldMove --session` compares the **exact source bytes** with the initial snapshot revision before *any* replayed command can execute. On a conflict the session returns exit code 4; the user must reopen the source rather than silently editing a different revision. The C++ draft writer independently rechecks the same exact source hash under its cooperative lock, and continues to reject existing files. This does not make the filesystem lock mandatory for outside writers or guarantee power-loss durability.

The UI now has a click-to-paint Grass/Dirt/Stone/Water brush. Accepted brush actions use the C++ session's paint command and share history with placement moves; rejected brush actions never modify the displayed map. The UI supports existing actor homes/settings and isolated draft launch. The editor journals accepted edits for [recovery to a new draft](EDITOR_RECOVERY.md). It does not automatically replace the source or persist a general cross-session undo stack. Multiple regions remain outside this workflow. It uses a simple logical grid, not game sprites. This initial desktop client is intended to exercise STUDIO-030's selection/inspection/move path and reuse of shared command authority; the broader acceptance criteria remain open.

## Navigation and coordinate safety

The map viewport uses the same pure pixel-to-tile, clamped-scroll and fitted-scale functions for mouse selection and zoom. Scale is bounded to 4–64 pixels per tile. Selecting a placement and moving it still use only stable IDs and the C++ move validator; zoom cannot alter the underlying content or command history. A 100×100 map can be fitted into a typical desktop viewport without changing its JSON dimensions. Zoom and navigation do not alter the brush or the validated terrain-editing operations.

## Verification and remaining gate

The [latest regression results](../01-current-state/CURRENT_STATUS.md#executed-checks) include executable bridge, recovery and publication checks. For manual acceptance, move a tree, undo and redo, reject a blocked tile, save a new sibling draft with spaces in its name, reopen it and launch the exact content in a temporary session. Record results and any required assistance.

<details>
<summary>November implementation history and limits at each checkpoint</summary>

The following entries are historical. Early restrictions and pending-test notes apply to their respective revisions.

On 18 November 2026, source for this branch was developed and checked in a local isolated workspace:

- `python -m py_compile tools/embervale_world_editor.py` passed.
- `python -m unittest discover -s tests -p 'test_world_editor_bridge.py' -v` passed **6/6**. These are mocked-backend contract tests, not actual C++ or gameplay tests: they cover move/undo/redo replay, rejected operation rollback, source revision conflict, space-containing output paths, save protection and bounded history.
- A Tk window was launched under `xvfb-run` against the mock tool without startup errors, then terminated by a 4-second smoke-test timeout. This is not a human interaction or rendering-quality test.
- The **full repository build, real `EmbervaleWorldMove` integration, client playtest and Windows Tk experience were not executed** because repository cloning is not available in this execution environment (GitHub DNS resolution).

A subsequent navigation slice adds 3 pure viewport-math regression tests. The pixel/tile boundary, scroll clamping and fit-scale cases passed in an isolated Python 3 run; they are not a GUI interaction test. The complete updated bridge module and real game have not been run as a combined build in this environment. See [navigation evidence](../06-development/STUDIO_VIEWPORT_NAVIGATION_VERIFICATION_2026-11-18.md).

The original gate was to compile the complete stacked branch, run `ctest --test-dir build-headless --output-on-failure -R StarterWorld`, run the six Python bridge checks from repository root, and manually open the real fixture with the built mover. Move a tree, undo/redo, reject a blocked tile, save a sibling path containing spaces, validate and playtest the exact saved content with an isolated player save. Keep draft status until all gates are satisfied.

See [the history design](BOUNDED_UNDO_REDO.md), [guarded drafts](GUARDED_DRAFT_REVISIONS.md) and [editor workflow acceptance](EDITOR_WORKFLOWS.md).

## Terrain brush stabilization (18 November 2026)

The first brush push contained a Python indentation defect in the initial terrain-history setup, which prevented importing the graphical editor module. This follow-up restores that initialization inside the snapshot parsing block. The mocked command-session fixture now models real terrain paints, undo, redo and branch truncation, with three focused bridge tests for accepted/no-op paints, interleaved moves and paints, and transactional rejection. The source snapshot remains read-only, and the C++ editing session remains authoritative.

**Evidence limitation:** The updates were reviewed against the checked-in Python and C++ session source, but the full Python test suite, actual desktop interactions and combined C++ executable were not executed from this environment because repository checkout is unavailable. These checks remain required before merging PR #16.


## Authoritative terrain viewport follow-up (18 November 2026)

The graphical editor no longer maintains a parallel Python terrain history. The C++ session now exposes a read-only `terrain` command, delimited by `Terrain rows (GDSW):` and `End terrain rows`. After every successful command, the Python bridge requests and validates the complete row grid, updates the viewport from those rows and rejects missing, truncated, invalid-glyph or source-disagreeing data. Undo/redo and a new branch after undo are displayed from the C++ history cursor, not a guessed inverse. The source file, stable IDs, player data and draft protections remain unchanged.

The new Python mock cases cover missing/malformed/mismatching terrain responses, and the C++ interactive-session script now requests and checks terrain output. This stack remains draft until combined C++ and Python tests and a real graphical playtest are completed. No complete checkout/build or actual game execution was available in this run.

## Placement parity safeguard (18 November 2026)

The graphical bridge treats the C++ editor's placement list and terrain rows as authoritative, but the initial source file must agree with the backend *before editing starts*. The source's stable IDs, kinds and coordinates are now matched exactly against the C++ startup listing. Subsequent edits must preserve each ID and kind, keep every placement in bounds, and leave read-only NPC/monster spawn coordinates unchanged. Backend output that violates these invariants is refused before it changes the visible map or the Python replay list. This is a fail-closed view consistency check, not an alternative content validator. Resource/station moves and painting are still validated by the C++ runtime rules.

Five mocked protocol regressions were added for mismatched startup placement coordinates/kinds and unexpected spawn/out-of-bounds positions after a command. Small isolated Python checks passed, but the complete committed bridge tests and the real C++/Tk integration are not yet executed in this environment. See [the dated evidence record](../06-development/STUDIO_AUTHORITATIVE_TERRAIN_VIEW_2026-11-18.md).

## Real-executable / Python bridge integration gate (18 November 2026)

When Python 3 is present at CMake configuration, the optional local test
`StarterWorldVisualBridgeIntegration` runs the actual built
`EmbervaleWorldMove` through `StudioBridge`, rather than the fake command
backend used by the existing Python contract tests. Each case copies the
real 100×100 starter fixture into a private temporary directory.

The test checks initial stable-ID and terrain parity, tree movement,
terrain painting and mixed undo/redo, rejected water at spawn/occupied
objects, fresh sibling draft saving with spaces in the filename, runtime
hash validation and reopening of that draft, existing-file protection
and stale exact-byte source rejection. It does not touch the canonical
fixture, user player saves or any live game world.

After building locally, execute:

```sh
ctest --test-dir build-headless --output-on-failure -R StarterWorldVisualBridgeIntegration
```

Missing Python means the optional test is *not registered*, not that it
passed. This is not a GUI interaction test or an actual game playtest.
The test source passed local Python syntax checks, but the combined
executable test remains unrun until a full repository checkout is
available. See the dated evidence record in 06-development.

## Response-state contract hardening (18 November 2026)

Successful move/paint responses must agree with the requested stable ID,
coordinate and ground glyph, without changing unrelated placements or terrain.
Undo/redo must advance or rewind the backend history cursor by exactly one
entry and must change world state. Unexpected backend replies are rejected
before the visual editor commits the new view or command. This is a protocol
consistency check on top of C++ runtime validation, not a Python validator.
Four new mocked backend regressions are checked in, with an isolated extracted
checker test passed; full integrated Python/C++/GUI verification is still open.

## Protected draft receipt verification — 18 November 2026

After the C++ editing session reports a successful create-only sibling save, the
Python bridge now requires exactly one acknowledgement for the **requested**
absolute target path and exactly one valid `draft-sha256` receipt. It checks
that the target is a regular file, is not a symlink, remains within the 2 MiB
editor input limit, and that its actual bytes match the C++ SHA-256 receipt.
A missing, malformed, unexpected or mismatched saved artifact is reported as
a failed save, not displayed as success. The bridge does **not** delete or
rewrite a suspect draft; inspect that file before retrying with a fresh name.

Mock-backed regressions cover mismatched hashes, wrong acknowledgement paths,
and files the backend claims to save but does not create. No player or live
world persistence path is changed. The complete checked-in Python tests,
real C++ executable integration and desktop GUI validation still need to run
before merging this stacked feature.


## Saved draft semantic readback — 18 November 2026

A matching receipt hash proves which bytes were written, **not** that the bytes
represent the world currently visible in the editor. On a successful guarded
save, StudioBridge now compares the **same bytes** used for receipt verification
against the original snapshot plus the current authoritative C++ terrain rows
and stable-ID placement coordinates. It preserves the original player spawn,
definition bindings, initialization/spawn properties, region and other metadata.
Canonical placement ordering is ignored; unexpected metadata or map changes
cause a failed save. Suspicious drafts are left on disk for inspection rather
than silently deleted.

Four new fake-backend regressions cover correct move+paint readback and
self-consistently hashed drafts containing wrong terrain, placement or player
spawn. The targeted eight-case standalone pure-helper exercise passed under
local Python, but the checked-in regressions and real-executable/GUI paths
remain unrun pending a complete checkout. See the dated integration evidence.


## Replay-command boundary (18 November 2026)

The Python Studio bridge has two deliberately separate backend entry points:
`perform` accepts only canonical resource/station `move`, terrain `paint`,
`undo` and `redo` commands, while `save` alone is allowed to issue a
`save <new-sibling.json>` command. This prevents untracked terminal commands
from being stored in the replay history or bypassing draft receipt/readback
verification. Raw status, list, map, help and quit commands cannot be used as
history edits. Two new regressions exercise the boundary with fake and real
backends; only the isolated four-method guard check has actually run locally.
The complete Studio integration gate remains open.

## Complete Windows integration follow-up (19 November 2026)

The stacked branch now builds cleanly on Windows and the complete registered
headless/content suite passes **84/84**, including the real executable-backed
bridge gate. That gate passes **6/6** cases against `EmbervaleWorldMove.exe` and
the real starter fixture; the mocked bridge/viewport suite separately passes
**35/35**. The run corrected Windows create-only draft publication, case-only
temporary-path receipt comparison and portable Python mock-tool launching.
Player-save tests passed in the full set, and the bridge continued to operate
only on temporary fixture copies. A visible Tk interaction and SDL client
playtest remain outside this verification. See the [Windows integration
record](../06-development/STUDIO_WINDOWS_INTEGRATION_VERIFICATION_2026-11-19.md).

</details>

## 29 December — bounded snapshot reads (review candidate)

STUDIO-021/030, QA-002 and #52: the editor's 2 MiB input limit previously
checked file size before opening but read the whole file during source open and
saved-draft receipt verification. A file growing between those operations could
bypass the Python memory bound. All three snapshot read paths (open, saved draft
receipt, isolated playtest) now share a size precheck and a read of at most the
limit plus one byte. Exact-limit input remains eligible for the existing schema,
revision and hash checks. An oversized receipt is not accepted as a saved
checkpoint; an uncertain output file is left untouched. No C++ write authority,
world format, gameplay or file-size policy changes. This is a byte-count bound,
not a general race-free filesystem or hostile-file replacement guarantee.

Evidence: six isolated native Python 3.13.5 checks of the shared helper and
receipt function passed in both normal and optimized mode: exact limit,
pre-open oversize rejection, simulated growth, matching receipt, mismatched
receipt hash and oversized content even with a matching hash. Three permanent
bridge tests exercise the boundary, growth during open (no backend invocation)
and growth during receipt (dirty state retained, file not deleted). Existing
playtest tests use the shared helper. Native checkout DNS failed; the full
bridge test module, actual C++ session, GUI and integrated acceptance have not
been executed on this pin. Run the bridge, recovery and publication tests
before accepting STUDIO-021/030 or REL-002. #51 proposed lore and the frozen
#74 acceptance baseline are unchanged. This is a narrow review-only child of
#84, not a new integration baseline.

## 30 December — world JSON depth parity (review candidate)

STUDIO-011/021/030 and QA-002, issue #52: Python's display, backend
response and saved-draft parity readers now apply the existing C++
[bounded JSON reader](../../../src/Content/Json/BoundedJson.cpp) value-depth
limit (root depth zero, maximum depth 12). A quote/escape-aware container
scan rejects excessive nesting before decoding, then a bounded tree walk
checks scalar children and empty containers at the precise value-depth
boundary. Non-object roots and decoder recursion errors also become ordinary
validation failures. The C++ session remains authoritative for the full
schema, keys, values, references and edits; this is not a replacement
validator or a general subprocess memory bound.

Opening an invalid world does not invoke the editor backend; a malformed
backend snapshot cannot enter edit history; an invalid saved draft remains
unaccepted and is not deleted. Draft playtest shares the saved-world parity
reader. The existing 2 MiB file read bound, save hashes, format, runtime
content and gameplay remain unchanged.

Evidence: six isolated native Python 3.13.5 helper test methods passed in
normal and optimized mode (12 executions). Covered value depth 12/13,
empty containers, arrays/objects, 5,000 nested arrays rejected before decoder
invocation, quote/escape handling, non-object/malformed JSON and simulated
decoder recursion. Python 3.13.5 accepted the deeply nested input in the
unrestricted decoder; a subsequent deepcopy of that value raised
RecursionError. Do not interpret this as a reproduced C++ validator failure.
Six permanent test methods cover the helper and open/edit/save paths; the
full bridge suite and actual C++/Tk integration remain unexecuted in this
environment (native Git DNS resolution failed). Run bridge, recovery and
publication suites, then exact native acceptance and Windows recovery.
ENG-002/QA-002 remain in progress; GAME-006 and REL-002 remain pending.

This is an update to the existing #85 Studio review lane, not a new release
or frozen acceptance pin. Downstream #86–#88 must reconcile this delta and
the later #84 audio work during deliberate integration, rather than
assuming branch ancestry covers moving heads. The #51 lore proposal is
unchanged. No CI, master, spending, deployment, canon or roadmap-gate change.

## 31 December — reject ambiguous snapshot JSON (review candidate)

STUDIO-011/021/030, QA-002, issue #52: the Python snapshot reader previously
accepted repeated object keys (last value wins), floating-point tokens,
non-finite constants and integers outside the C++ reader's signed 32-bit
range. An identical duplicate could disappear before the semantic parity
comparison, including on backend responses and saved-draft receipts.
Use JSON decoder hooks to reject these representations at each of the three
existing decode call sites, retaining the pre-decode nesting scan, exact
hash checks and C++ schema authority. This is targeted key/number parity,
not a complete reimplementation of the C++ parser or a general subprocess
output bound. No world format, gameplay or file-write authority changes.

Evidence: reconstructed the exact previous decode helper from parent
`a17b97ddf3818762b6cb7014bf7438bf16bec264` (1,744 characters, FNV-1a 46ee6726). The old helper accepted all
11 malformed key/number fixtures; the changed helper (2,583 characters,
FNV-1a 81c19b66) rejected all 11 and accepted four valid controls. Two
excess-depth cases still reject. Three isolated unittest methods passed
normally and under Python -O (six method executions; 34 case executions).
Five permanent tests cover helper boundaries and duplicate-key rejection
on open, edit and save. Full bridge, C++/Tk and Windows tests remain pending;
native repository access failed DNS. This is not an observed production
C++ parser failure. Run the bridge/recovery/publication suites on the
integrated candidate before acceptance. STUDIO-021/030 and QA-002 stay in
progress; ENG-002, GAME-006 and REL-002 remain unverified on this candidate.

Reviewed master 756d207, both roadmap/backlog versions, 35 open PR summaries,
two open issues, and changed-file inventories for #51, #74, #81, #82,
#84–#89. #74 contains the inherited bridge work; no overlap in the reviewed
other incremental lanes except #85 itself. #88 does not yet include #85's
30 December depth delta. Reconcile the current #85 head with the downstream
stack deliberately; leave the frozen baseline and #51 proposed lore intact.
No master, CI, deployment, paid credits or canon changes.
