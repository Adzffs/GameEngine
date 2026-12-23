# River Crossing hostile-envelope route audit — 23 December 2026

Scope: #52, GAME-002/003/005, STUDIO-051, QA-002; R3 and roadmap W1. Review-only child of #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`. Default master remains `756d207d2715360289841c0b59c1b92e35f62670`. Reviewed 28 open PRs, issues #52/#53, master and consolidated roadmaps, consolidated backlog, and #51's proposed clue locations. #51 is unchanged and not adopted as canon; #81 validates spawn inputs, not route safety.

## Decision

Before placing landmarks or changing collision, extend the existing geography diagnostic to compare ordinary shortest paths with routes that avoid hostile home leash envelopes. The current engine's [MonsterAISystem](../../../src/AI/MonsterAISystem.cpp) limits valid targets by distance to the original spawn; the [definition catalogue](../../../src/NPC/NpcDefinitionDatabase.cpp) supplies Ashfang 7, Stoneback 6, Warden 8, and the [distance helper](../../../src/World/Distance.h) uses Manhattan distance. The passive Mossling is not an automatic aggro hazard. The screen excludes whole leash diamonds even if actual detection would be smaller. It also applies conservative diagonal corner clearance to the excluded tiles. This is a pinned design diagnostic, not a general validator or live AI simulation. Unknown monster definitions fail closed. No new lore, map tiles, collision, NPCs, prices, assets or runtime behavior.

## Evidence

Baseline: 312 tiles in the union of three hostile leash envelopes, including any non-walkable tiles. Targets are all 18 resources, six friendly NPCs and three stations, measured from fresh spawn to a cardinal approach. Routes are optimistic static movement steps, not elapsed time. A null safe route indicates no route under this conservative model; a null ordinary route indicates ordinary disconnection.

| Crossing state | Safe targets | Maximum extra steps among reachable targets |
|---|---:|---:|
| open | 27/27 | 0 |
| northClosed | 27/27 | 0 |
| southClosed | 27/27 | 0 |
| bothClosed | 16/27 | 0 |

The authored and published maps returned identical safety results. Existing five funding checks plus twelve new checks passed by executing the exact JavaScript source and test in an isolated V8 environment with the two exact GitHub JSON inputs and a restricted require shim (not a native Node checkout). The new cases cover crossing redundancy, threatened service, threatened spawn, unknown definition and publication parity. Native Node, integrated runtime AI, actual route selection, pursuit/retreat, player recognition and visual/device acceptance remain unverified. The audit does not guarantee that default click-to-move chooses a safe path. It does not model dynamic collision, NPC movement, retaliation or interactions beyond the static cardinal approach.

## Next steps

Run `node tests/test_river_crossing_geography.js` from a clean candidate and `node tools/audit_river_crossing_geography.js content/worlds/river-crossing.blockout.json` after each proposed terrain/placement edit. Inspect the returned per-target distances and detours, then walk arrival, both crossings, workshop and quarry in a disposable session. Keep the two routes and 27 services reachable, and use existing W1 cues for the visual pass. No backlog or release gate is closed.

## 06:00 QA follow-up — malformed draft geometry

Reviewed default master `756d207d2715360289841c0b59c1b92e35f62670`, #74 at `a5f297d0751d503e7dda5f58c3bab3384737661a`, 29 open PR summaries and both open issues. #51 remains proposed lore. The prior #82 audit flattened coordinates before checking bounds; e.g. x=100 could alias x=0 on the next row. Oversized building footprints could also enter huge loops before any rejection. Reject malformed geometry up front: exact string terrain rows, integer ground positions, unique nonempty IDs, 4096 placement and 64 building caps, and bounded interior-door building geometry from [starter import](STARTER_WORLD_IMPORT.md) and [ADR-020](../07-decisions/ADR_020_STATIC_BUILDING_SHELLS.md). No collision/map/content changes. The audit intentionally retains overlapping-position synthetic hazard probes; full placement/footprint validity still belongs to the native validator.

Verification: 35 check invocations (5 funding, 12 safety, 18 malformed geometry) passed in isolated V8 using the exact proposed JS source/tests and fetched authored/published inputs. Entire audit output was byte-identical after JSON serialization to the previous implementation for both maps. Native Git ls-remote failed DNS again; native Node, full runtime importer and in-game behavior remain unverified. QA-002 and W1 remain in progress; no gate closed. Next: run native geography regression and runtime world validation on the consolidated candidate, then apply the visual landmark pass without changing essential route access.
