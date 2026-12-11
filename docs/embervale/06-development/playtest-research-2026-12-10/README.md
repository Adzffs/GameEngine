# River Crossing playtest research

**10 December 2026** · [Windows character build source, e468b28](https://github.com/Adzffs/GameEngine/commit/e468b288e95141caab94473de2c78086591af01b) · [Character guide](../CHARACTER_APPEARANCE_2026-12-10.md) · [Handbook](../../README.md)

**11 December follow-up** — The [new Windows candidate](../PLAYER_SAVE_SAFETY_2026-12-11.md) addresses S1 and S2. The evidence below describes the earlier build. The later [launcher and starter candidate](../RIVER_CROSSING_LAUNCHER_2026-12-11.md) implements S3 and adds J1–J3 checks. Final Windows verification remains open.

**Protect the saved character first.** An idle window can undo another window’s progress. A separate recovery failure can discard the only readable copy. Both reproduced in disposable profiles. Resolve these before asking anyone to invest hours in a saved character.

For now, use **Play Embervale.cmd** for one saved session at a time. Close it before copying the whole `saves` folder. Keep the character and appearance files together. Use **Try without saving.cmd** to experiment with equipment.

This report covers the seven-page Windows playtest review, follow-up experiments and comparisons with other games. Everything under “proposed” or “test” is a recommendation. The experiments used isolated builds. **No gameplay changes, save migrations or package updates are included.**

## What to change and how to check it

The IDs below are local to this review. The [implementation backlog](../../02-roadmap/BACKLOG.md) keeps its existing task IDs and statuses.

| Order | Finding | Decision for the next build | Evidence and pass condition |
|---|---|---|---|
| 1 · S1 | An idle window restored an older save. | Give one session exclusive ownership of each slot. Reject stale writes. | [Two-window reproduction and conflict tests](saves-and-launch.md#s1-two-windows-one-slot) |
| 1 · S2 | A corrupt backup displaced a readable temporary file. | Validate first. Preserve every uncertain candidate and recover to a separate slot. | [Recovery cases](saves-and-launch.md#s2-interrupted-saves) |
| 1 · S3 | Opening the executable directly loads a different world and character. | Show the world, slot and save mode before entry. | [Launch matrix](saves-and-launch.md#s3-one-way-into-river-crossing) |
| 2 · J1 | One log advances the guide. Mara still needs ten credited logs. | Show equipment requirements beside quest credit, including acceptance. | [Short and prepared routes](starter-journey.md#j1-one-log-or-ten) |
| 2 · J2 | A player can sell both tools and get instructions to equip a missing axe. | Protect the last usable tool and tell existing characters how to recover. | [Verified recovery and economy checks](starter-journey.md#j2-when-the-tools-are-gone) |
| 2 · J3 | With zero or one free slot the first reward disappeared. The guide claimed delivery. | Warn before the fight and report the committed outcome. | [Three inventory tests](starter-journey.md#j3-the-missing-reward) |
| 3 · C1 | The first fight took a median 127.2 seconds. Most swings dealt zero. | Test a shorter introduction separately from repeat encounters. | [Six variants](combat.md) · [600 individual results](mossling-runs.csv) |
| 3 · U1–U2 | The Gear tab covered the bank. Small labels overflow or lose glyphs. | Dock collapsed tabs, share input bounds with drawing and fit text at each scale. | [Captured click and layout tests](interface-and-world.md#u1-a-click-on-the-bank-opens-gear) |
| 3 · U3–U4 | Dialogue discarded an F4 draft. Preview timing and equipment can differ from play. | Suspend interrupted edits and identify sample gear. Compare actual action frames. | [Editor and motion checks](interface-and-world.md#u3-keep-interrupted-edits) |
| 4 · W1–W2 | Routes lack landmarks. Most characters and several resources need distinctive art. | Make the existing journey legible before expanding the map. | [Location and artwork plan](interface-and-world.md#w1-make-the-existing-route-readable) |
| 4 · V1–V3 | Automated coverage leaves open questions about navigation, audio, hardware and scope. | Observe a first visit, protect existing tests and limit work in progress. | [Test script, evidence limits and roadmap](validation.md) |

## What the follow-up changed

- **Selling both tools is recoverable in one tested state.** A separate story reward makes the first purchase possible. A character who has already spent that reward needs a different answer.
- **A full bag exposes a separate tutorial failure.** Even with one slot free, the two-item reward failed as a unit. Depositing an old item still advanced the guide.
- **Five HP alone gave the expected median but left long stretches with no damage.** The strongest candidate in this sample was 10 HP with a minimum of one damage after a successful player accuracy roll. It put 91 of 100 runs inside the proposed 20–40 second window. It also halved damage-based XP per kill and left 16 prepared characters unharmed. Test the lesson and the economy together.

## How to read the evidence

**Reproduced** means a specific input sequence or fixture produced the outcome. **Inspected** means the result follows from code, data or a frame. **Comparison** describes a cited precedent. **Proposed** describes an Embervale choice that still needs validation. Timing targets are design hypotheses. No player preference, GPU performance or audio quality is inferred from a replay.

The chapters link the relevant code and 31 external sources at the point of use. For stable source locations, browse the [reviewed tree](https://github.com/Adzffs/GameEngine/tree/e468b288e95141caab94473de2c78086591af01b). No personal profiles, player identifiers or third-party artwork are included.
