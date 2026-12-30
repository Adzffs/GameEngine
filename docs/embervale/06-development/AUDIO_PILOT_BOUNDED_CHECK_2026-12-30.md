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
