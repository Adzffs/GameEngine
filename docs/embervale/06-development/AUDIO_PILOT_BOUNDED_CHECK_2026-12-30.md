# Bounded audio-pilot verification — 30 December 2026

## Scope and coordination

ART-004 / QA-002, supporting ENG-002 and GAME-006. The first sound pass is implemented; physical-device listening, balance and complete starter acceptance remain open. No roadmap completion or new runtime content is claimed.

The default branch is `master` at `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed its roadmap/backlog and the consolidated candidate #74, 35 open PR summaries, relevant audio/descendant changed-file inventories and open issues #52/#53. Burger's worldbuilding #51 and geography #82 are unaffected. Extend the existing audio-validation draft #84 at `dd4534100e46f152da7caace1f1b9cac510e1b24`, rather than opening another competing PR. Descendants #85–#88 will need to carry the change when consolidated; do not force-update them.

## Decision

The read-only audio generator check previously used Path.read_bytes/read_text, allocating the entire on-disk file even when it was stale and much larger than its expected generated counterpart. Compare the expected payload length plus one sentinel byte/character instead. Reject shorter files, trailing content, invalid UTF-8, missing/unreadable files. Preserve universal-newline compatibility for the manifest (including CRLF), exact WAV bytes, existing diagnostics and the non-mutating check contract. The text reader may perform bounded internal buffering; this is not a claim of filesystem race protection or a hard process memory cap. Generation, synthesis, gain, assets and runtime playback are unchanged.

Reference: [Python I/O documentation](https://docs.python.org/3/library/io.html), bounded read and universal newline semantics.

## Evidence

Native git ls-remote failed DNS resolution. Reconstructed the generator and permanent test file from GitHub UTF-8 content, and matched both original Git blob hashes (`af7d8133db199f0c08eaaf7b07eb7e2c128a994e`, `d7a55973e0b8a86d7ecb099c71f0557702cdf795`) before testing. Python 3.13.5, Linux, isolated temporary directory:
- New integration regression failed on the original implementation when an unbounded binary read was prohibited.
- All eight permanent unit tests passed under normal and optimized Python (16 test executions), including two new tests for the bounded read request, valid comparison, CRLF, truncated and extended WAV/manifest, invalid encoding and preservation of rejected files.
- Generated all 15 original PCM effects in isolation; optimized CLI check passed. All 15 WAV blob hashes and the manifest blob hash matched the PR #84 parent tree exactly. No asset bytes changed.
- Tested source blob hashes: generator `3f6fd8bc0611d7abf5283c11b5244567b2e386ae`, tests `373653967d62bb7018612137b2a6acb3be2b0757`.

Commands: `python tests/test_audio_pilot.py`, `python -O tests/test_audio_pilot.py`, `python tools/audio/build_audio_pilot.py`, `python -O tools/audio/build_audio_pilot.py --check` in the reconstructed directory. No paid credits, CI changes or deployments.

## Remaining work

Carry the patch into the consolidated review without rewriting other branches. Execute the pinned full native acceptance baseline and Windows packaging/recovery, then collect audible physical-device evidence and real gameplay observations. ART-004, QA-002 and ENG-002 remain in progress; GAME-006 acceptance is pending. SDL playback, full builds, Windows execution and owner visual/audio approval were not verified by this slice.

## 31 December — bounded runtime WAV reading

Reviewed master at `756d207d2715360289841c0b59c1b92e35f62670`, both roadmap/backlog versions, all 35 open PR summaries, both open issues, Burger's #51 at `a0972bfa236cb1cf664f4149e08208695cc910c1`, and nine relevant PR file inventories. No audio-path changes in #85–#89, #81, #82 or #51 relative to their individual bases; #64 is earlier audio work already represented in the stack. Extend #84 at `10e45e670e683253754eee1c6a7fd02541a967df`; do not rewrite descendants or the frozen integration baseline.

The earlier file-size guard did not validate declared format/length before SDL's generic WAV decoder allocated data. No SDL decoder failure was reproduced. Replace that path for this generated-only pilot with a single-stream canonical PCM reader. Validate the fixed 44-byte layout, PCM fields, matching RIFF/data lengths and even 2–96000-byte payload before allocating the sample vector; require exact EOF and the previous peak limit. Reject missing/nonregular files; the pre-open regular-file check is not protection against concurrent filesystem replacement. This deliberately excludes otherwise valid WAV files with extra chunks or alternative layouts; all 15 pinned shipped WAVs were retrieved as base64 and independently checked against the canonical layout, exact lengths and peak (9175 each, permitted 9207). No asset, gain, cooldown or gameplay changes. See [RIFF format](https://learn.microsoft.com/en-us/windows/win32/xaudio2/resource-interchange-file-format--riff-) and [Python wave](https://docs.python.org/3/library/wave.html). The 44-byte assumption is specific to the generator, not a general WAV rule.

Native GitHub ls-remote failed DNS resolution. Reconstructed the three existing standalone test inputs with exact original Git blob hashes (AudioCue.h `40a3913b3fcf48dc87ec3b35f85ccccaf90de359`, AudioPcmPeak.h `fcfdfabf482614b8089e3c0558c923548a57186b`, AudioPcmPeakTests.cpp `2bf97071631c3e95e2fb1c26a79a303f27ad4c76`). GCC 14.2 C++20 strict warnings and fatal UBSan at -O0 and -O2: each passed 65,536 signed sample encodings, six existing buffer checks, 102 new WAV checks, and existing compile-time cue assertions. New cases include every single-byte truncation and every header byte mutation, maximum and oversized data, a UINT32_MAX declaration, trailing bytes, excessive peak and exact sample preservation. Tested new header blob `15a409c3636f9ae2d74dcbf4dfbd02d34ff8f7ae`, test blob `0811b8449bac8bba147bdf4f38707cb0995efc7c`. Command: `g++ -std=c++20 -Wall -Wextra -Werror -pedantic -O0 -fsanitize=undefined -fno-sanitize-recover=all tests/AudioPcmPeakTests.cpp -o check && ./check` (repeat with -O2). No new test registration.

SDL3 headers unavailable locally: runtime integration translation unit, native AudioPlaybackTests, CTest, physical device, Windows and gameplay are unverified. ART-004 / QA-002 / ENG-002 remain in progress, GAME-006 pending. Carry forward in stack, then compile the real client and run device/listening acceptance. No CI, paid credits, deployment, canon or master changes.

## 2 January 2027 — fail closed on gain and queue cleanup errors (14:00 UTC)

ART-004 / QA-002 / GAME-006 (#52). SDL's [stream gain](https://wiki.libsdl.org/SDL3/SDL_SetAudioStreamGain) and [queue clear](https://wiki.libsdl.org/SDL3/SDL_ClearAudioStream) calls return false on failure; initial stream gain defaults to 1.0. Previously the player ignored these failures, so initialization could report success without the intended gain and a failed mute/flush cleanup could retain queued samples. Treat these errors as a nonfatal shutdown of optional audio rather than continuing with uncertain gain or queue state. Set default gain before constructing streams (preserves the existing default-on-initialize policy); do not alter six voices, 0.45 multiplier, 65% default, assets, cue timings or gameplay. Explicit reinitialization is the recovery boundary; there is no automatic retry. Audio already sent to hardware cannot be recalled, and no live device error or audible defect was reproduced.

Native git ls-remote again failed DNS; SDL3 and Windows compiler absent. Reconstructed six production files from the exact #88 parent; all six original Git blob hashes matched. Compiled the exact production audio player and permanent standalone fault fixture with GCC 14.2, C++20, strict warnings, fatal UBSan, -DDEBUG (existing Logger::Debug otherwise has an unused parameter). A synthetic canonical 0.1s mono WAV supplied wood-1. Original implementation passed 35/60 checks at -O0; corrected implementation passed 60/60 at -O0 and 60/60 at -O2. Inject gain failures and mute cleanup failures at each of six voices, successful flush cleanup, failed flush cleanup, ordinary mute, explicit reinitialization and full resource release. The substitute SDL header is test-only, models queues/resource counts and failure returns, not real SDL or hardware. Test command from root (existing shipped wood-1 also satisfies the fixture):

    g++ -DDEBUG -std=c++20 -Wall -Wextra -Werror -pedantic -O0 -fsanitize=undefined -fno-sanitize-recover=all -Itests/fixtures/audio_fault tests/AudioPlaybackFaultTests.cpp src/Audio/SdlAudioPlayer.cpp -o audio-fault-check
    ./audio-fault-check assets/embervale/audio-pilot

Repeat with -O2; no CMake or CI registration added so this is a manual standalone regression, not integrated acceptance. Tested new production blob 86ffca1b65082e9f073c42d809d54efc8e78d898; test f3c5674fdfbdd9ffd2c3eb199067304def48fc63; fixture bece0b1dd4ab44f4ea25c4f8132058692b2275d1. No production include path points to the substitute. Actual SDL compilation, real-device mute/volume behavior, native CTest, Windows and gameplay remain unverified.

Coordination: default master 756d207, #88 parent 18aa2c0, eight recent commits on each, both roadmap/backlog versions, 35 open PR summaries, issues #52/#53 and nine targeted changed-path inventories. #84 and #64 contain earlier audio work already carried in the stack. Extend #88 without rewriting #84/#64, #82 geography or Burger #51 (a0972bf, proposal only; no direct Burger session access). ENG-002/ART-004/QA-002 remain in progress; GAME-006/REL-002 pending. Next: frozen native acceptance, integrated client, device listening and clean Windows packaging. No CI, master, assets, canon, paid credits, expenditure or deployment changes.
