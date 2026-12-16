# Audio feedback identity safety — 14 December 2026

Tasks: ART-004, QA-002; supporting #52 / roadmap order 4. This is a focused presentation-engine correction, not audible acceptance. Base: `aad4cfaa9417199308292e3c44545c8e47769544` (#50). Default master at review: `756d207d2715360289841c0b59c1b92e35f62670`.

## Findings and implementation

- Recipe completion was filtered by actor and action type but not by completion tick, unlike combat and gathering. Synthetic prior/future completions could produce incorrect craft cues. Require completionTick == tick. This does not introduce action IDs or deduplicate independent completions in the same tick.
- TrackCommand erased the lowest pending ID whenever the 64-entry map was full, even for an update of an existing key. Updating IDs 2–64 evicted an unrelated confirmation; updating ID 1 reinserted it. Evict only for a new identity. Existing last-cue-wins and lowest-ID eviction policy remain unchanged.

No gameplay timing, reward, RNG, asset, save, settings or mixer changes. No reachable live-user defect has been established: these are reproducible boundary failures in the public routing interface. Existing per-tick cue budget and actor reset are preserved.

## Evidence

Reconstructed exact router and all 13 transitive/direct production headers from the pinned repository source; verified Git blob hashes, no replacement types. An isolated harness ran 4,103 assertions (five recipe tick offsets, all 64 duplicate IDs × all 64 confirmations, and two genuine-new-ID eviction checks) with GCC 14.2.0, C++20, -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all. Before: 67 failed; after: zero failed. Baseline router blob 209e50af4bd0cf73b4ae3965d7297832886162e6; fixed router blob ebc7eeed689eec42bcd2b20406de1a862a125495. The same scenarios are added to the existing AudioFeedbackTests target; the full target has NOT been executed. Native GitHub checkout failed DNS again.

## Coordination and next gate

Reviewed both master and #50 roadmaps, all 12 open PRs and issues #52/#53; no overlap with the 11 sibling PRs' changed paths. #51 remains proposed lore, not runtime canon. #61 combined candidate evidence predates #63 and this contribution, so repin and verify before claiming combined acceptance. Run AudioFeedbackTests with the full headless build, AudioPlaybackTests and AudioGraphicsTests with SDL, then physical-device listening during the fresh starter route. ART-004 and QA-002 remain in progress. Emergency tool recovery and combined gameplay acceptance remain higher overall milestones; this increment is independent of #60 World.cpp and needs no paid assets. No CI changes or releases.

See [original audio evidence](ACTION_AUDIO_2026-11-20.md), [roadmap](../02-roadmap/MASTER_ROADMAP.md) and [starter milestone](https://github.com/Adzffs/GameEngine/issues/52).
