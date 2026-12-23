# River Crossing acceptance handoff — 21 December 2026

Scope: #52, QA-002, GAME-005/007, REL-002; roadmap order 1–4. Review branch only, not a release or master merge.

## Integrated review inputs

- #74 base `a0fff34dda86994787077607931e5c961310d98e`
- #75 archive verification `8fe0219b3b972eb0f9cf0449c8036a1d2e8e6293`
- #76 continuous-story Python discovery `b2ba542a95c6124e224509912474f209dcd86711`

All three heads were re-read before assembly. Relative to #74, #75 changes four files and #76 changes two; no overlap, no deletions. Preserve both exact source and test blobs with a three-parent commit, rather than opening another sibling PR. No C++/CMake/gameplay/map/assets/save schema/CI changes. Both prior PRs' focused synthetic receipts remain evidence for their own revisions; no new native execution is claimed.

Default branch inspected at `756d207d2715360289841c0b59c1b92e35f62670`; reviewed both roadmaps, consolidated backlog, 25 open PR titles and changed-file inventories, two open issues, #59/#61/#72 receipts and #51 proposal. #51 is not approved canon and remains excluded.

## Fresh consolidated acceptance (not yet run)

Use a clean detached checkout of the exact reviewed #74 successor, separate from the developer's active tree. Choose an empty/nonexistent external evidence directory. Record the expected commit and tree from GitHub before checkout, and substitute those full values below (do not accept whichever revision happens to be checked out). Use Ninja and SDL 3.4 or newer, as required by the existing registered tests. Example from the clean checkout, with `PIN`, `TREE`, `SDL_DIR` and `EVIDENCE` set explicitly:

```sh
CMAKE_GENERATOR=Ninja python -B tools/run_headless_review.py . "$EVIDENCE" "$PIN" "$TREE" \
  --jobs 8 --test-jobs 1 --sdl-dir "$SDL_DIR" \
  --require-test AudioPcmPeakTests --require-test WorldArtPackagingIntegration
```

Both explicit names are required because the PCM addition and Ninja-only package integration are not in the historical default runner set. Review the receipt, complete JUnit inventory, Python discovery (including both newly integrated modules), documentation log and every failure/skip. Do not combine isolated retries with a failed full sweep. Keep the exact historical runtime/probe pins in the [continuous-story reproduction](../../../tools/continuous_story/README.md) distinct from this successor; that harness stops at Heart acceptance, not Warden completion. The [release process](RELEASE_PROCESS.md) remains the Windows clean-extraction and save recovery procedure. Do not publish a release from this review.

## Evidence and remaining gates

- Previous full Linux SDL 142/142 and Python 92/92: [original native receipt](https://github.com/Adzffs/GameEngine/pull/61#issuecomment-7894864150), not this successor.
- Previous four continuous replay attempts: [original native receipt](https://github.com/Adzffs/GameEngine/pull/72#issuecomment-7894364272), not this successor.
- #75 and #76 retain their individual fixture evidence. Current native `git ls-remote` failed to resolve github.com; no production build, full Python suite, Windows package execution, human playtest or physical audio acceptance in this run.
- Next: run the fresh exact-pin consolidated native acceptance above, then Windows clean extraction/owned-save recovery. After that, capacity-bounded earned supply experiments and continuous Warden completion for both routes. No roadmap or release status is promoted by this integration.

## 21 December — continuous boss diagnostic

The [corrected #74 receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162) reports complete Linux acceptance on 64780c14, not Windows. The separate [continuous Warden diagnostic](../../../tools/continuous_story/warden-review.md) is an uncompiled source candidate for the remaining end-to-end story gate; keep the historical baseline and #78 packaging work separate. No release or roadmap gate is promoted.
