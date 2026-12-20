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

## 19 December — preserve the original effect mix headroom

The current SDL loader checked size, sample format, channel count and rate, but accepted a valid-format clip with any amplitude. A substituted loud clip could therefore violate the original generator's source peak budget. Six full-scale samples at 0.45 gain sum nominally to 2.7, rather than the intended approximately 0.756. This is a source-mix risk, not evidence of audible clipping in the current assets.

Reject decoded S16LE samples outside [-9207, 9207] (floor of 0.281 × 32768) before storing the optional clip. Decode bytes explicitly and widen before signed conversion; -32768 must not overflow. Preserve the existing format and size gates, alternate selection, mute, gain and nonfatal missing-asset behavior. Do not silently normalize modified sounds. No assets or gameplay values changed. The nominal six-source bound is 6 × 0.45 × 9207 / 32768 = 0.759, not a guarantee about resampling, device output, perceived loudness or true peaks.

Primary API references: [SDL_LoadWAV](https://wiki.libsdl.org/SDL3/SDL_LoadWAV), [SDL_AudioFormat](https://wiki.libsdl.org/SDL3/SDL_AudioFormat). SDL's WAV loader is intended for trusted assets; this post-decode amplitude check does not make arbitrary WAV input secure.

Evidence:
- Read actual bytes of all 15 original WAV files from #50's pinned source, checked the canonical RIFF/data layout and lengths, and scanned all 142,320 signed samples. Every clip peaked at 9175 and matched the manifest peak; all pass the new limit.
- The exact new helper and standalone test blobs (fcfdfabf482614b8089e3c0558c923548a57186b and 6cd2f9adef3ff938ba29e4921449bc076b4e3043) passed all 65,536 possible sample encodings plus six buffer checks on local GCC C++20, both UBSan and optimized NDEBUG.
- Existing AudioPlaybackTests now adds a valid-format over-budget substitute to its temporary optional-asset directory; the valid alternate must still play and the loud block cue must not. This SDL fixture has not been compiled or executed here (native Git DNS failure). The standalone check is deliberately not a new CTest target, to avoid concurrent CMake changes in #62/#68; the existing SDL target exercises runtime integration when rebuilt.

Standalone reproduction from the repository root:

~~~sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all tests/AudioPcmPeakTests.cpp -o /tmp/embervale-pcm-peak
/tmp/embervale-pcm-peak
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/AudioPcmPeakTests.cpp -o /tmp/embervale-pcm-peak-opt
/tmp/embervale-pcm-peak-opt
~~~

Reviewed master 756d207d, both roadmap versions, all 19 open PR path lists, #52/#53 and latest #59/#61/#70/#51 records. No sibling changes the new four code/test paths; this extends the existing audio branch rather than adding a competing PR. #51 proposed worldbuilding remains untouched. #59's native Warden proof is valid for its recorded pins; new style experiments and balance remain outstanding. Next include this audio change in the combined build, run the existing SDL playback/graphics suites, and obtain physical-device listening during the continuous starter journey. ART-004, QA-002 and the #52 release gates remain open. No CI, paid assets, deployment or master changes.


## 20 December — register the PCM regression in the integrated review candidate

QA-002 / ART-004, supporting #52. The earlier #64 change deliberately left the exhaustive PCM test standalone to avoid concurrent CMake changes in #62 and #68. The new review-only story/audio candidate `110fc118d413a6cbca7759439a42806764afa664` already contains their integrated CMake work and both PCM files, but still had no CTest registration for the peak test. Thus a normal headless sweep could pass without executing it.

Add a standalone executable and CTest entry labelled `headless;audio` under the existing BUILD_TESTING guard; do not link SDL or GameEngineCore for a header-only check. Existing targets, labels, audio assets, gameplay and CI are unchanged. The previous review candidate and historical receipts remain pinned; this branch is a review delta against that candidate, not a second audio implementation or a proposed direct merge to master.

Evidence: reproduced both existing PCM source files locally, verifying their exact Git blob IDs (fcfdfabf482614b8089e3c0558c923548a57186b and 6cd2f9adef3ff938ba29e4921449bc076b4e3043). In a minimal independent CMake/CTest fixture with the same three registration statements, C++20 Debug and Release each passed the registered headless test (65,536 encodings plus six buffer checks per execution). The audio-labelled JSON inventory included precisely this test with both labels; BUILD_TESTING=OFF registered no tests. This is native fixture evidence, not a complete Embervale configure/build, SDL run or new acceptance receipt. Fresh git ls-remote failed DNS.

Next, on a fresh checkout of the reviewed successor, configure with BUILD_TESTING=ON, build normally and verify AudioPcmPeakTests appears exactly once in the headless inventory before running the full headless sweep. Run the SDL playback/unavailable/graphics targets and actual listening separately. Keep the earlier #70 receipt pinned to its original core. #59 larger-batch combat experiment and continuous journey remain outstanding; neither balance nor release gates are closed.

Reviewed master 756d207d, both roadmap versions, all 19 open PR path inventories, #52/#53 and recent #59/#61/#64/#69/#70 discussions. #51 proposed lore remains untouched. No master, CI, deployment, canon or paid asset changes.
