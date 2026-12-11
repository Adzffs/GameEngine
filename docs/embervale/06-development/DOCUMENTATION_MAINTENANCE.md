# Documentation maintenance

[Handbook](../README.md) · [Report index](REPORTS.md) · [Last documentation audit](DOCUMENTATION_REVIEW_2026-12-10.md)

For a new feature, start with the guide a user follows. Update the status page and evidence in the same change. For a historical correction, preserve the old build’s result and identify the newer evidence.

## 1. Canonical sources of truth

| Question | Canonical record |
|---|---|
| What does the code currently implement? | Inspected source plus exact execution evidence; summarised in current-state documents |
| What should we build next? | MASTER_ROADMAP.md and its BACKLOG records |
| Why did we choose a design? | Decision register and linked ADRs |
| How should a feature behave? | Relevant engine, Studio or game specification |
| Has it shipped? | Release record/tag with compatibility and verification evidence |
| What happened historically? | Development history and Git history, preserving dates and context |

Conversation ideas can enter the roadmap, but are not implementation evidence. A stale document must not outweigh newer source without an explicit unresolved discrepancy being recorded.

## 2. Update rules for ordinary changes

For a feature PR, update the user workflow or specification that changes, the relevant implemented-status entry, and the roadmap/backlog status where appropriate. Include compatibility and migration notes when saved or authored data changes. Link the exact implementation and test evidence once available.

For a content-only PR, update the affected catalogue and region/quest/asset document, identify changed stable IDs and dependencies, and include the relevant playtest or validation result. For a bug fix, explain the former behaviour and new behaviour in the issue/PR and update any instruction that would otherwise be wrong.

For a documentation-only PR, check factual claims, relative links, code fences, command availability and status wording. Avoid introducing a new competing roadmap for each conversation.

## 3. Status vocabulary

Use SOURCE VERIFIED for inspected implementation, REMOTE RESULT VERIFIED for a specific GitHub outcome, HISTORICAL REPORT for an old unrerun claim, PLANNED for intended work, PROPOSED for candidate design and UNVERIFIED for missing evidence. COMPLETE requires the stated acceptance criteria and evidence.

Always date a source snapshot and pin its commit. Recount catalogue/test registrations when they change rather than assuming old totals are permanent. Registered tests, passing tests and manually exercised workflows are different facts.

## 4. Folder and naming conventions

The numbered folders are reading categories, not implementation phases. Use one clear title per document, a short purpose/status header, related links and source references near factual claims. New large topics receive a focused document and an index entry. Small additions belong in the existing relevant document.

Keep examples labelled as implemented, proposed or illustrative. An illustrative content fixture must be syntactically complete if it is shown as parseable data. Never publish example credentials or private player data. Keep generated documentation exports outside the source tree unless there is a specific versioned-release need.

## 5. Backlog changes

The [Markdown backlog](../02-roadmap/BACKLOG.md) displays milestone, ID, priority, title, status, dependencies and acceptance criterion. [BACKLOG.json](../02-roadmap/BACKLOG.json) also holds notes, evidence and issue references. The two views are maintained together. Status labels **Planned**, **In progress** and **Complete** correspond to `planned`, `in_progress` and `complete`. A task stays open until its stated acceptance is met.

Keep IDs stable. When a GitHub issue exists, attach its URL to the existing planning record. Record the reason for any split, move or change of acceptance. Keep default-branch test evidence distinct from the observed branch heads.

### Where updates belong

| Change | Primary destination | Cross-check |
|---|---|---|
| Current capabilities and open limitations | [Current status](../01-current-state/CURRENT_STATUS.md) | Record the branch and the build tested. Put older configuration totals in the [ledger](../01-current-state/EVIDENCE_LEDGER.md). |
| Player controls, launch or data | [Player guide](../05-game/CONTROLS_AND_RECOVERY.md) and [setup](GETTING_STARTED.md) | Compare CLI help, both launchers, the package builder and [save rules](../03-engine/SAVE_COMPATIBILITY.md). |
| Schedule or outstanding risk | [Roadmap work order](../02-roadmap/MASTER_ROADMAP.md#16-current-executable-work-order), backlog and [risks](../07-decisions/RISKS_AND_QUESTIONS.md) | Avoid repeating the complete priority list on every landing page. |
| New evidence | A dated report linked in [Reports](REPORTS.md) | State the inputs, result, omissions and which earlier result it updates. Preserve earlier links. |
| New guide or asset pack | [Handbook](../README.md) or the relevant subject guide | Link the document from a reachable page. Keep assets with their provenance. |

### Run the documentation checker

This documentation update includes [tools/check_documentation.py](../../../tools/check_documentation.py), which uses Python's standard library. From the repository root, run:

```bash
python3 tools/check_documentation.py
```

The checker reads Markdown at the repository root and under `.github`, `docs`, `assets` and `content`. It checks local links and supported anchors, code fences, JSON examples, backlog agreement including status, duplicate IDs, dependencies, task counts and preservation of 45 original Studio IDs. A complete checkout also checks for a link path from the root README to each scanned page. A partial overlay skips that reachability test.

This is a bounded Markdown check. It does not execute sample commands or fetch external URLs. Run worked examples separately. Verify correct path case for GitHub when editing on a case-insensitive filesystem.

For a documentation-only staging overlay that omits unchanged source files, provide a complete baseline Git-tree JSON response:

```bash
python3 tools/check_documentation.py --root /path/to/staging-root --baseline-tree /path/to/baseline-tree.json
```

The optional tree lets unchanged baseline paths satisfy file references and checks pinned source paths against that supplied inventory. Anchors in files absent from the local overlay remain unverified and are reported as such. The checker does not fetch external URLs, build the game, run gameplay tests or establish factual correctness; those checks need their own evidence.

## 6. Freshness review

At a milestone boundary, inspect the current default-branch commit, local test results, releases, open PRs and changed subsystems. Refresh the evidence ledger and update any stale “current” statements. Compare the game catalogue with definitions, especially objective labels, recipe inputs/outputs, shop direction and development defaults.

Review previous unresolved findings explicitly: fresh-profile setup, multi-step economy checks, saved-location migration and source-versus-design naming. A later date in a document header is not a substitute for rechecking the claim.

## 7. Archiving and cleanup

Retain useful rationale and history. Remove a document only when its unique content is preserved elsewhere or it is demonstrably obsolete; update internal links and record the replacement. Close superseded planning PRs only after a concrete replacement exists. Preserve Git history rather than rewriting it to hide older decisions.

The three existing persistence, economy and character documents contain useful specialised material and remain linked. The old standalone Studio phase sequences are superseded by the R0–R10 roadmap; their STUDIO IDs are preserved in the backlog.

## 8. Contributor handoff

Before starting work, read the current overview, the relevant work package, its source references and its acceptance gate. Before handing it off, leave a short work-session record with files changed, commands/results, decisions, open problems and next action. Do not rely on another contributor remembering a private chat.

## 9. When something is uncertain

Label uncertainty and specify what would resolve it. Cite the [before and after economy replay](STARTER_ECONOMY_2026-11-19.md) for the confirmed timber issue. Keep theoretical price calculations separate from rerun results. Preserve command output, test limits and platform details for each build.
