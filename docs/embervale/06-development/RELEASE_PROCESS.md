# Release, packaging and rollback process

**Proposed release procedure** · [Current test package](CHARACTER_APPEARANCE_2026-12-10.md#verification-and-scope) · [Build and package commands](CHARACTER_APPEARANCE_2026-12-10.md#reproduce)

The Windows character archive is a playtest candidate. Use [the player guide](../05-game/CONTROLS_AND_RECOVERY.md) for packaged launch options. Review [open save risks](playtest-research-2026-12-10/saves-and-launch.md) before wider distribution. No public release is declared here.

## 1. What is being released

Keep the deliverable explicit. A documentation publication, an engine build, an authored content package and a public game release have different evidence and effects. Creating a validated Studio content package makes it available for explicit loading; it does not automatically deploy a server, create a GitHub release or replace a player's save.

The [Master roadmap](../02-roadmap/MASTER_ROADMAP.md) names planned outcomes such as Studio Alpha 0.1, the flat starter blockout and a beta candidate. Those labels describe scope to achieve. The detailed [Release gates](../02-roadmap/RELEASE_GATES.md) define completion. This process explains how to package and record a candidate once the relevant gates pass.

## 2. Release record

Every candidate should have one record containing:

| Field | Why it matters |
|---|---|
| Release identity and purpose | Distinguishes a development candidate from a supported release |
| Exact source commit/tag | Identifies the code actually built |
| Content package manifest/hash | Identifies the geography and definitions actually tested |
| Supported platform/toolchain | Limits claims to verified environments |
| Engine/content/schema/save compatibility | Explains what can load together |
| Build and test evidence | Makes the result reproducible |
| Known issues and limitations | Prevents an incomplete feature being mistaken for supported behaviour |
| Asset/dependency provenance | Establishes what is being redistributed |
| Update and rollback instructions | Explains recovery without accidental state loss |

Record player format 13, optional appearance profile 1, world snapshot schema and publication manifest separately. The current importer supports world schemas 1–4. Fixed starter publication uses manifest version 1. Check both [player compatibility](../03-engine/SAVE_COMPATIBILITY.md) and [world publication](../04-studio/WORLD_PUBLICATION.md) before testing rollback. A previous world version cannot restore lost player progress.

## 3. Candidate preparation

Choose a focused scope from the roadmap and freeze the candidate's source/content identities for verification. Resolve required blockers or document which planned feature is excluded from that candidate. Keep unrelated work on separate branches so a release does not acquire unreviewed changes during packaging.

Build from a clean, reproducible checkout/environment using the documented configuration. Record dependency versions rather than assuming a package manager's latest packages are the same as a previous run. For authored content, normalise and validate the selected package and record the validator version/profile.

Run the relevant headless and SDL3 client configurations locally for the intended release platforms. Record the exact commit, commands and outcomes, and explicitly identify platforms not exercised. See [Getting started](GETTING_STARTED.md) and [Testing](TESTING.md).

## 4. Verification and acceptance

Run the required automated groups and the milestone's end-to-end scenario on the exact candidate. Use [Testing](TESTING.md) to report executed evidence accurately. A prior commit's passing run can inform review but cannot be relabelled as a run of a changed candidate.

For a playable build, verify installation/unpacking, first launch, required runtime dependencies, normal exit, save/reload and the essential gameplay loop. For Studio, also verify draft recovery, conflict handling, CLI/GUI agreement, preview consistency and explicit content selection. For a content-only change, evaluate affected routes, interactions and save-position compatibility.

Use a genuine fresh-player profile for onboarding/pacing acceptance. The current development configuration enables XP boosts, so a new default development save is not sufficient evidence of fresh-player progression. [Source: DevelopmentConfig.h](https://github.com/Adzffs/GameEngine/blob/e9d32932e8f9b27e96283313cca320058792a81f/src/Core/DevelopmentConfig.h).

If an environment is blocked, report the specific limitation and narrow the candidate's supported scope. Do not replace an unavailable test with a statement that it probably passes. Release decisions should use the configured project review/check process without inventing additional permission gates for routine reversible preparation.

## 5. Packaging

A distributable should contain only the required executable/runtime dependencies, selected content/assets, licences/notices, version/manifest information and relevant user instructions. Exclude personal saves, credentials, machine-specific paths, temporary build caches and private logs.

On Windows, do not assume that copying `GameEngine.exe` alone supplies every SDL/compiler runtime dependency. Resolve dependencies from the chosen toolchain, verify redistribution terms and test the package in a clean environment. Portable paths must not refer to the developer's `c:/GameEngine` checkout or a personal installation layout.

For authored content, package immutable files with a manifest recording schema and hashes. Avoid activation until all files are present and validated. A partial multi-file copy must not become an apparently complete published package.

The repository's code licensing policy and asset licensing decisions must be explicit before broad redistribution. Public availability is not a licence selection. Preserve third-party notices and the asset manifest; do not invent an MIT or other licence in a release checklist.

### River Crossing runtime asset contract (12 December 2026)

The [Windows playtest packager](../../../tools/package_character_playtest.py) now proposes an exact runtime path check, not just a count. The old check accepted 80 source-identical PNG/WAV files even if a required file was replaced by an unused historical image. For example, swapping the held-item atlas for an older dressed-character preview could still satisfy that check; this is a source-level failure scenario, not a reported player incident.

The candidate resolves the nine named world-art manifests, 15 named audio cues and eight current fitted-character manifests (including the south layer's shared historical paths), plus the held-item atlas. It requires 47 world/audio and 33 fitted assets, rejects missing/extra files and build symlinks, and retains source-byte equality. The count remains a deliberate review guard: update this contract alongside CMake and the manifests when the runtime asset scope changes.

From the candidate checkout, run:

```powershell
python -B -m unittest discover -s tests -p 'test_playtest_package_assets.py' -v
```

Evidence: the 17 manifests at the [reviewed #50 baseline](https://github.com/Adzffs/GameEngine/commit/aad4cfaa9417199308292e3c44545c8e47769544) resolve to 80 unique paths present in its Git tree; the world-art and audio lists were compared with CMake. Six focused Python cases passed on a synthetic Linux fixture reproducing the directory structure and shared south paths (clean, missing, equal-count substitution, extra, changed bytes and symlink). The actual checkout and native Windows package were unavailable because GitHub DNS resolution failed in the execution environment. Run the same tests against real source files, then repeat the [launcher verification](RIVER_CROSSING_LAUNCHER_2026-12-11.md#repeat-on-the-pinned-source). This preflight does not establish executable/source identity, DLL closure, visual acceptance, or successful first launch. Roadmap order 1, QA-002/REL-002 and #52 remain open; no release was built or published.


**13 December follow-up (PR [#57](https://github.com/Adzffs/GameEngine/pull/57)).** The original candidate checked descendants returned by `rglob`, but did not check the two directory components above them. A symlink at either `build/assets` or `build/assets/embervale` could therefore redirect the scan to a matching external collection and still pass the exact-path and byte checks. The revised check inspects both directories and every returned entry with `lstat`, rejects symlinks (including dangling links), and rejects the Windows reparse-point attribute, including junctions. The caller-selected build directory itself may still be resolved normally; this is a preflight for static build outputs, not a defence against concurrent hostile file replacement.

Six isolated Linux fixture checks passed: normal directory, missing assets, linked parent, linked root, nested linked directory and dangling parent link. The two linked-root cases also reproduced acceptance under the previous scan. Three regression methods were added to the real-asset suite; they may skip where directory symlink creation is unavailable. The full real-asset suite, actual Windows junction handling and package extraction/relaunch have not been executed. The fixture substitutes a one-file expected manifest and exercises the revised scanner logic, not the complete packaging pipeline. No release gate or backlog completion status changes.


**13 December follow-up — stage verified bytes.** The previous caller verified build assets, then independently reopened them with `copy2`. A rebuild or editor export between those operations could change an asset after the byte comparison; ZIP CRC would still accept the newly copied bytes. The revised scanner optionally writes the exact bytes it compared into the packager's private temporary stage, instead of reopening the build output. Check-only callers still return the same sorted paths. A mismatch aborts packaging; any partially staged files are discarded with the temporary directory. This is a per-file check, not a frozen source-tree snapshot, executable provenance check or defence against a hostile process modifying the private stage. Asset timestamps now reflect staging rather than the build file; no bit-identical ZIP promise is made.

Seven isolated Linux checks passed using the exact scanner with a one-file expected-set substitute: clean stage, check-only, simulated modification immediately after the verification read, corrupt bytes, missing asset, linked root and reproduction of the old separate-copy gap. Two regression methods were added to the real-asset suite (including a comparison of every staged asset to source). DNS still prevents a full checkout; the real-asset suite, native Windows packager and extraction/relaunch remain unexecuted. The stage is not a published package and no gate or roadmap status advances. Roadmap order 1 / REL-002 and #52 remain open.

**21 December follow-up — verify the finished ZIP against its private stage.** The previous final check validated ZIP CRCs and compared only the executable with the build output. A CRC-valid archive can still contain the wrong asset bytes, a missing DLL or a duplicate member; CRC is not an inventory or source-byte comparison. The packager now verifies exact member names and streams every member against the staged file in 1 MiB chunks before the final rename, rejects duplicate or case-colliding names and unexpected directory entries, and retains the executable/build comparison. It leaves the earlier 80-asset preflight and dependency/notice collection unchanged. See [Python ZIP documentation](https://docs.python.org/3/library/zipfile.html#zipfile.ZipFile.testzip).

Run `python -B -m unittest discover -s tests -p 'test_playtest_archive.py' -v` from the checkout. Seven synthetic Linux fixture methods passed in normal Python and again under `-O`: exact archive (including empty notice and multi-chunk DLL), missing/extra entries, equal-count substitution, CRC-valid altered content (same/different lengths), duplicate/case alias, unexpected directory and late stage change. The two new published blobs match those executed locally. No genuine package, actual DLL dependency closure, clean extraction, Windows launch or save recovery was tested; native GitHub checkout again failed DNS. The check compares the finished archive with the private stage, not a signed provenance record or a defence against concurrent hostile changes to that stage. It does not validate PE architecture or all Windows filename normalization rules.

Scope: roadmap order 1, ENG-002 / REL-002 / QA-002, milestone [#52](https://github.com/Adzffs/GameEngine/issues/52). Based on the consolidated [#74](https://github.com/Adzffs/GameEngine/pull/74) head `a0fff34dda86994787077607931e5c961310d98e`; extends the already integrated #57 contract instead of replacing it. No status or release gate is closed. Next: fresh serial native suite on the consolidated runtime, then build the real Windows archive and check both launchers, isolated saves, recovery and rollback on a clean installation. Burger's #51 remains separate.

**21 December follow-up — exercise the complete packaging transaction.** The previous suites checked runtime asset selection and final ZIP verification separately. The new [transaction regression](../../../tests/test_playtest_package_transaction.py) calls the package orchestration with a synthetic build, a substituted one-file asset inventory and a mocked objdump dependency listing. The successful case checks exact archive membership and bytes, all three launchers, the four notice trees, cyclic/transitive DLL discovery, system/API-set exclusions and exclusion of a private save and debug log. Six failure cases check preservation of an existing output, missing transitive DLL, absent notice directory, changed asset, failure of the real archive verifier and executable change after ZIP verification. Each failed new-package case must leave no candidate at the requested path.

Run `python -B -m unittest discover -s tests -p 'test_playtest_package_transaction.py' -v` from the review checkout. Seven methods passed in normal and optimized Python on a Linux fixture (14 executions); local copies of the package, launcher, asset staging and ZIP verifier functions were transcribed from the pinned source, with the guide text replaced by a fixture and manifest resolution mocked. Native checkout failed DNS, so this is not a full-checkout run or evidence of real PE dependency resolution, concurrent output races, actual Windows execution, licence completeness or save recovery. The production packager is unchanged.

Scope: #52, QA-001/QA-002, REL-002 and roadmap order 1. Base: [#74 corrected candidate](https://github.com/Adzffs/GameEngine/commit/64780c14a442e08aa33d1a8cc96eec7b65eb8da9). No backlog or release gate is promoted. Next: execute the added tests on the pinned checkout and obtain the corrected consolidated acceptance receipt, then verify clean Windows extraction and save recovery. #77 funding experiment and #51 proposed worldbuilding are outside this slice.

**21 December follow-up — require nonempty dependency notice trees (#78).** The packager previously copied each required licence directory without checking its contents. An existing but empty directory was silently omitted by the file-only ZIP writer; a zero-byte placeholder also passed the archive/stage comparison. Require at least one nonempty file (including nested files) in each of SDL3, gcc-libs, libwinpthread and zlib after private staging, before archive creation. Missing directories continue to fail at copy. This is a completeness guard, not verification of legal terms, provenance or the text's adequacy.

Isolated Linux filesystem checks of the exact `stage_notice` helper passed for missing, empty, zero-byte, nested nonempty and ordinary notice trees (5/5). Three transaction regression methods cover empty and zero-byte rejection with no published output, and successful nested notice packaging. Run `python -B -m unittest discover -s tests -p 'test_playtest_package_transaction.py' -v` in the actual checkout; these new full transaction methods have not been run here because GitHub DNS resolution still fails. Real MSYS2 notice contents and Windows packaging/extraction remain unverified.

The [corrected #74 receipt](https://github.com/Adzffs/GameEngine/pull/74#issuecomment-7916836162) reports full Linux acceptance at `64780c14a442e08aa33d1a8cc96eec7b65eb8da9`: 142/142 SDL, 181/181 Python, 57 required names and documentation. Keep that tested pin unchanged; #78 is a separate candidate and requires its own checks. Roadmap order 1, REL-002, QA-002 and #52 remain open until genuine Windows evidence is recorded. The [matched Nessa comparison](https://github.com/Adzffs/GameEngine/pull/77#issuecomment-7916246658) found no trip reduction; keep the four-tonic control and do not change balance on that evidence. No master, CI, release or proposed #51 lore changes.

**22 December — exclusive package publication (#78).** The earlier initial existence check and final rename left a race: on POSIX a candidate created by another process after the check could be silently replaced. Python documents the platform distinction in [os.rename](https://docs.python.org/3/library/os.html#os.rename). Keep private staging and final byte verification; use Windows' no-replace rename and on POSIX create a hard link to the completed sibling archive, with the private temporary directory removing its own name. No unsafe copy/replace fallback is used if the filesystem cannot link. Reject existing output entries including dangling symlinks, and resolve only the CLI output parent. This protects the publication boundary, not against arbitrary concurrent mutation of the output directory or power loss.

Isolated Linux tests of the new helper passed 4/4 in each of normal and optimized Python: successful publication, existing file preservation, dangling link preservation, and simultaneous two-writer contention with exactly one winner. Two new transaction methods inject a competitor after successful archive verification and reject a pre-existing dangling output link before dependency scanning. Full transaction suite and native Windows behaviour remain unverified here (Git checkout DNS failure). Run the transaction suite described above, then build/extract on Windows and verify save/recovery; do not close REL-002, QA-002 or #52 on this evidence. #74, #79, #80 and proposed #51 lore remain separate; no production gameplay or CI change.

**22 December — exact-source packaging regression replay (#78).** The full two focused test modules now pass with exact Git blob copies from [the exclusive-publication candidate](https://github.com/Adzffs/GameEngine/commit/e82cc3e3217b4be7b0ef047994a57a5d29d353d0), not transcribed subsets or a replacement guide. Linux x86_64, Python 3.13.5. Git clone/ls-remote remains unavailable (DNS), so reconstructed only these four UTF-8 files and checked each with `git hash-object` against the GitHub blob SHA before execution:

| Path | Git blob SHA |
|---|---|
| tools/package_character_playtest.py | `e361d86488db89ccd149ccc827c2f8f17d92c584` |
| tools/playtest_archive.py | `8cc489a72a2f30943a736da09d6a81c2c81173da` |
| tests/test_playtest_package_transaction.py | `07f1d7ec765ea232987f8a299bd2115c912285ba` |
| tests/test_playtest_archive.py | `1a4e8bdd50a8c594bc9c58b0c547003077938b04` |

In that four-file scratch directory, `python -B -m unittest discover -s tests -p 'test_playtest*.py' -v` passed 19/19 (0.126 s), and the same command with `python -OB` passed 19/19 (0.121 s). No skips. Both runs comprise 12 transaction and seven archive methods. This independently exercises the formerly pending empty/zero-byte/nested licence cases, post-verification competitor preservation and dangling-link refusal through the actual package function; it also rechecks the exact archive verifier, including multi-chunk comparison. The tests themselves mock the dependency listing and expected manifest inventory, using synthetic files; this is not an actual game package or a complete repository run. The POSIX publication branch was exercised, not the Windows rename branch.

**Decision and handoff:** leave the package implementation unchanged after the focused green replay. Keep #74's native Linux receipt at its existing pin. Before REL-002 acceptance, run the two focused modules in the complete #78 checkout, then the actual UCRT64 build/package with its real assets, DLLs and notices. Record the archive SHA-256, clean extraction and startup (without relying on the build machine's PATH), each of the three included CMD launchers, saved appearance and progress after normal relaunch, separate-slot recovery and unchanged source/developer save bytes. Use disposable saves and keep the original package and backups; no real player data in public evidence. Preserve any failed logs rather than treating the Linux fixture as Windows acceptance. QA-001/002 and REL-002/#52 remain open; no roadmap status, production code, CI, release or proposed lore changes. #80 still has no native shield-arm result in its PR body or discussion as of this review.

## 6. Publish a traceable result

After the candidate meets its chosen gates, publish through the authorised project workflow and record the exact tag/commit and artifact identifiers. Release notes should explain concrete player/developer changes, compatibility implications, important fixes, known issues and upgrade instructions. Separate documentation-only changes from implemented gameplay/tool features.

Do not move an already-published tag or silently replace artifacts with different bytes under the same version. A corrected artifact needs a traceable revision and explanation. Keep hashes/manifests with the release record so support reports can identify the actual package.

Update the roadmap and backlog only for the work evidenced by this release. Shipping one gameplay editor does not automatically complete every workspace in the broader toolkit.

## 7. Update and rollback

Before an update, determine whether it changes only content, engine behaviour, persistent save encoding or several of these. Preserve the prior known-good package and document compatible combinations. A content rollback normally selects the earlier immutable package; a player-save rollback restores earned state and is a separate potentially destructive operation.

If a new building blocks a saved player tile, use the documented position fallback/migration policy. Do not restore an old player save merely to undo the building. If a schema migration makes rollback incompatible, state that clearly and provide a tested forward recovery or supported backup procedure.

Use [Save compatibility](../03-engine/SAVE_COMPATIBILITY.md) for player state, recovery piles, respawns and identity migration. An update process must not duplicate rewards, erase unknown items or run a persistent migration twice after an interruption.

## 8. Post-release maintenance

Collect reports with version, source/content identity, platform, steps to reproduce and sanitised evidence. Triage whether the issue comes from content, code, packaging, save compatibility or environment configuration. Prefer a small fix with a targeted regression scenario over unrelated redesign during recovery.

Record incident cause only when supported. Update known issues and the owning documentation as evidence changes. Retire unsupported combinations deliberately, with migration guidance where practical, rather than leaving old files that appear supported but cannot be reproduced.

The next release starts from the last traceable result, its outstanding issues and observed player/developer needs. Calendar promises and “complete” labels should follow evidence, not substitute for it.


## 24 December 2026 — Windows extraction namespace preflight

The prior byte-exact ZIP verifier compared full filenames case-insensitively but missed aliases at intermediate directories and invalid Windows path components. Reproduced on Linux with a matching private stage and ZIP containing case-variant notice directories, a reserved device filename and a trailing-dot filename; the previous verifier accepted it. The new check rejects invalid components, reserved device names, trailing spaces/dots, case-folded directory aliases and file/directory conflicts before the archive can be published. Existing inventory, CRC and byte comparison remain intact. See [Microsoft filename rules](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file). This is conservative lexical preflight, not a model of every NTFS alias, path-length limit, extractor or filesystem behaviour.

Verification: original verifier and seven original test methods reconstructed from the pinned blobs with matching Git hashes. Four new methods (17 invalid-component and four namespace-collision subcases, valid names and a real matching ZIP fixture) plus the seven original archive methods passed on Linux with Python 3.13.5 both normally and under optimization (11/11 each). Run `python -B -m unittest discover -s tests -p 'test_playtest_*archive.py' -v` and `python -B -m unittest discover -s tests -p 'test_playtest_windows_paths.py' -v` from the review checkout. The case-sensitive filesystem fixture may skip on Windows; the lexical cases remain portable. Native GitHub checkout failed DNS; no real Windows archive, package transaction run, extractor, launcher or recovery test executed in this run.

Scope: [#74](https://github.com/Adzffs/GameEngine/pull/74) pinned parent `94870fb6bf1bb9462d42d7f32e372c65f6deff16`, roadmap order 1 / QA-002 / REL-002 / [#52](https://github.com/Adzffs/GameEngine/issues/52). Reviewed 29 open PRs, two issues, both roadmaps/backlogs and #51 proposed lore; checked nine relevant changed-file inventories. #78 and #57 contain earlier release documentation but no competing archive-verifier change. No release gate or backlog status promoted. Next: integrated native acceptance followed by clean Windows package, launch, isolated save and recovery; public website, hosting and announcements remain deferred. No runtime, balance, CI or canon change.


## 29 December 2026 — validate UCRT64 dependency names before staging

Scope: #52, roadmap order 1, QA-002 / REL-002; parent [#85 consolidated candidate](https://github.com/Adzffs/GameEngine/commit/228588e397e9c6061de60dbae4d9d58b2b6a65fc). The final archive namespace check runs after dependency copying. Previously the dependency scanner used the host's Path basename test and accepted arbitrary extensions, including a name matching the packaged guide; a malformed API-set import could also bypass filesystem lookup. The old regex could consume a following line when the import name was empty. This is a source-level failure mode, not a reported incident.

Require one nonempty Windows-safe basename with a case-insensitive .dll extension per objdump import record, before any dependency lookup, deduplication or API-set exemption. Reuse the existing Windows namespace validator; do not silently trim trailing whitespace. The UCRT64 client package intentionally supports DLL imports only; if a future real dependency uses another PE extension, review the contract rather than bypassing it. See [Microsoft filename rules](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file). This does not establish PE integrity, loader semantics, DLL architecture, signature, dependency closure or protection against concurrent mutation of the trusted toolchain.

Verification: on Linux Python 3.13.5, an isolated reconstruction of the new parser and existing namespace validator passed three unittest methods in normal and optimized execution (6 method executions). The probe covers 13 malformed import names, valid mixed-case/CRLF imports, and reproduces the earlier lexical gap and cross-line match. Two permanent tests added, including transaction-level no-publication and no further dependency scan assertions; the full transaction module was not executed on this run. Native git ls-remote failed DNS. Run `python -B -m unittest discover -s tests -p 'test_playtest_package_transaction.py' -v` and repeat with -O on the actual checkout, then perform real UCRT64 packaging and clean Windows extraction/launcher/save-recovery acceptance. Keep frozen native acceptance pin unchanged.

Coordination: inspected default master 756d207d2715360289841c0b59c1b92e35f62670, both roadmaps/backlogs, 31 open PRs and all 31 changed-path inventories, two open issues, recent default history, #85 head, and Burger's #51 proposal. The existing packaging changes from #78/#57/#50/#74 are preserved; this follow-up is stacked on #85, not an independent transplant of older packaging work. QA-002 and ENG-002 remain in progress, REL-002 and GAME-006 planned. No game runtime, CI, deployment, release, spending, canon or master changes.


### 1 January 2027 — direct fresh-player package entry point

REL-002 / GAME-006 / QA-002: the consolidated Windows packager now adds `Fresh playtest.cmd` alongside the three existing launchers. It uses the same `--world` / `--profile fresh --custom-character --no-save` contract as the source launcher added in [3d8d83e](https://github.com/Adzffs/GameEngine/commit/3d8d83ea82996876487ca7399693f06903b66ed4). The existing `Try without saving.cmd` remains the shield/equipment test; no change to slot or recovery modes. The fourth entry is a convenience for uncoached normal starter review, not a release or change to game progression. Older archives do not contain it.

Evidence: reviewed candidate `1f17e260257a875de24e06308d2d8028ef153c99`, master `756d207d2715360289841c0b59c1b92e35f62670`, current and master roadmap/backlog, 35 open PRs, two issues and ten targeted PR file inventories including #57/#78/#86 packaging changes and #51 Burger worldbuilding. On Linux, a focused synthetic package harness transcribed the existing package orchestration and archive verifier, substituted a one-file asset fixture and mocked objdump; the new launcher assertion failed on the original ZIP (missing member), then three cases passed in normal and optimized Python (six executions). The cases checked literal fresh arguments, unchanged prior launchers, private save exclusion and preservation, existing output preservation and missing-DLL refusal. The permanent transaction regression now checks the fourth archive member and independent literal arguments. Full repository test suite, actual Windows executable/DLLs, Windows cmd execution, no-save runtime behavior and uncoached playthrough remain unverified; native Git DNS lookup failed and SDL3 is not installed in the review environment. No package of the actual game was produced. Releases and Actions artifacts were empty at inspection.

Next: run the unchanged frozen native acceptance pair, verify a separately pinned consolidated build, then package on Windows and exercise all four launchers from a fresh extraction. For the new launcher, compare the complete save directory before/after, confirm normal starter equipment and progression, and verify appearance controls. Preserve original slots and existing archive contracts. REL-002 and GAME-006 remain planned; QA-002 remains in progress. No CI, deployment, canon or master changes.

### 2 January 2027 — reject redirected licence notice trees

REL-002 / QA-002 / GAME-006, [#52](https://github.com/Adzffs/GameEngine/issues/52). The package notice collector used Python's default [copytree behaviour](https://docs.python.org/3/library/shutil.html#shutil.copytree), which follows symbolic links and can copy unrelated files into an otherwise byte-valid ZIP. Reject symbolic links, Windows reparse points and nonregular files in the four selected dependency notice trees, including the share/licenses directory components under the selected prefix. Retain nested regular files, the nonempty notice requirement and the existing private staging/publication transaction. Scan source before copying and stage afterwards; use symlinks=True so ordinary symlinks introduced during copy are not deliberately dereferenced. This is a static local dependency-tree safeguard, not a race-free filesystem sandbox: the caller-selected prefix and installation must remain trusted/stable. Real MSYS2 notice layout and junction behaviour require Windows verification. No actual private-file disclosure has been observed.

Evidence: Python 3.13.5 on Linux, focused probe transcribed the original and replacement stage_notice functions. Ten cases passed normally and under optimization (20 executions); original copied external fixture bytes through a file alias, directory alias, linked notice root and linked licenses parent. New code rejects those four cases, dangling symlink, FIFO and regular-file root, and preserves normal nested and empty/missing notice behaviour. Seven permanent package-transaction regression methods added; these and the real package/full native suites remain unexecuted here. Native Git DNS lookup again failed; SDL3 absent. No actual Windows package or playable executable produced.

Coordination: reviewed master 756d207, consolidated input [820e58f](https://github.com/Adzffs/GameEngine/commit/820e58f37ecc5da4951d1288ae3763447309c558), eight recent commits each, both roadmaps/backlogs, 35 open PRs and issues #52/#53, including file inventories #57/#78/#86/#74/#87/#88/#89/#85/#82/#51. Extend #88; earlier packaging fixes remain intact. Burger #51 at a0972bfa is separate and unapproved; no canon decision. QA-002 and ENG-002 remain in progress; REL-002/GAME-006 remain planned. Next: frozen baseline and integrated native acceptance, actual Windows package (including notices), all four launchers, recovery and earned Warden routes. No CI, spending, deployment or master changes.
