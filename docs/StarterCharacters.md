# Embervale starter cast

**Design contract:** Character roles, voices, wants, relationships and examine lines are design intent; individual dialogue implementation is tracked separately. See the [content catalogue](embervale/05-game/CONTENT_CATALOGUE.md) and [game design](embervale/05-game/GAME_DESIGN.md). The earlier J1 label is historical; the current [master roadmap](embervale/02-roadmap/MASTER_ROADMAP.md) uses R0–R10.

This is the starter character design contract. Every friendly character needs a recognizable silhouette, a village role, a personal want or problem, a distinct speaking style, a relationship to another character, a mechanical purpose, and optional examine text.

| Character | Silhouette / colour | Village role | Want or problem | Voice | Relationship | Mechanical purpose |
|---|---|---|---|---|---|---|
| Mara Vale | Blue warden coat, gold sash | Warden and quartermaster | Prepare newcomers before the Cinder Warden reaches Embervale | Practical, warm, short field lessons | Trusts Torren but worries about his pride | Tutorial, starter quests, supplies shop |
| Torren Ash | Broad leather apron, ember-red gloves | Smith and workshop keeper | Prove his new steelwork can protect the village | Blunt, competitive, speaks through craft metaphors | Respects Mara; rivals Brann over material quality | Forging guidance and crafting-dilemma quest |
| Elia Reed | Tall green coat, brass key ring | Banker and record keeper | Recover a missing village ledger without causing panic | Precise, dry humour, remembers every debt | Quietly helps Nessa fund woodland restoration | Banking guidance, recovery explanation, investigation lead |
| Nessa Thorne | Leaf-green hood, crooked walking staff | Forester and herbalist | Stop the woodland becoming hostile without stripping it bare | Patient, observant, asks questions before giving answers | Distrusts Torren's appetite for timber; close to Elia | Gathering guidance, tonic context, woodland quest branch |
| Brann Deepwell | Compact stone-grey coat, copper lamp | Miner and surveyor | Reopen the old route while hiding how frightened he is of Stonebacks | Boastful stories that collapse into honest detail | Competes with Torren; protective of Sera | Mining progression, route clues, material choice |
| Sera Flint | Rust-red cloak, narrow bow silhouette | Hunter and road scout | Track why Ashfangs are leaving their normal territory | Sparse, direct, notices details others miss | Brann treats her like family; reports to Mara | Combat preparation, threat escalation, elite encounter lead |

## Examine lines

- Mara: “Mara watches the road and quietly counts every traveller who returns.”
- Torren: “Every tool in Torren’s reach has been repaired twice and praised three times.”
- Elia: “Elia’s key ring is organised more carefully than most people’s lives.”
- Nessa: “Leaves and tiny labelled bottles fill every pocket of Nessa’s coat.”
- Brann: “Brann’s lamp is polished; his boots suggest the mine was less cooperative.”
- Sera: “Sera studies the treeline as if it has just said something important.”

## Relationship loop

Mara needs Torren’s equipment; Torren needs Brann’s ore and Nessa’s timber; Brann relies on Sera to scout dangerous routes; Sera reports changing threats to Mara; Nessa relies on Elia to protect restoration supplies; Elia needs the player to recover evidence that connects the whole village mystery.

This loop should surface through optional dialogue and quest choices, not only quest exposition.


## Current quest continuity

The elite is **Cinder Warden**. Mara's Tracks in the Ash sends the player to
Sera and back; its completion opens Torren's Shield or Shelter. Torren and Nessa
offer coin/food alternatives for recorded crafting, while the player keeps the
shield. Sera then offers Fangs at the Gate. Heart of the Ash ends with a victory
report to Mara for coins or Brann for Steel bars. Either contact completes it;
there is no trophy inventory requirement.

Current conversations explain acceptance before progress, actual station/bank
use, preparation and the next quest. Elia's ledger investigation remains future
character intent. The cast's larger personal goals are not additional journal
quests. [Current mechanics, rewards, guidance and validation](embervale/06-development/QUEST_CONTINUITY_2026-11-19.md).


## 31 December 2026 — source-backed narrative acceptance boundary

**GAME-003 / GAME-005 / GAME-007 / DOC-003; issue [#52](https://github.com/Adzffs/GameEngine/issues/52).** This is a source review of the existing cast on review pin [a774287](https://github.com/Adzffs/GameEngine/commit/a774287c94f319c9fb4b7da73445ee8a115c537a), not a new lore decision or a player acceptance result. Distinguish authored NPC metadata (including Elia's motivation) from what the current conversations actually reveal. The proposed old ferry, flood, cart dates and causal link to the Warden in [#51](https://github.com/Adzffs/GameEngine/pull/51) are not implemented or approved canon.

### Existing player-facing boundary

The following are the actual homes in the selected canonical blockout, not the older compiled development-world coordinates or the optional landmark draft. Dialogue lengths count the ASCII characters of the authored node text, excluding the choice labels.

| Character | Ground home (x,y) | Nodes / longest text | Current conversation and interaction to protect |
|---|---|---:|---|
| Mara Vale | (14,25) | 7 / 154 | Welcome, equipment preparation, gathering/combat topics, emergency-tool topic, story order; only friendly NPC with a trade interaction in these definitions. |
| Torren Ash | (70,51) | 2 / 136 | Accept Shield or Shelter after Tracks; craft after acceptance, keep the shield, choose coins or Nessa's food. |
| Elia Reed | (35,27) | 1 / 153 | Bank marker, withdrawal, carried tools and materials in the bag. The missing-ledger motivation is metadata, not a dialogue task. |
| Nessa Thorne | (16,51) | 2 / 144 | Normal Logs for Gathering Basics; food alternative to Torren's coin reward; keep the shield. |
| Brann Deepwell | (80,54) | 2 / 145 | Copper/Tin preparation, Stoneback warning, Steel bar alternative after the Warden defeat. |
| Sera Flint | (80,24) | 2 / 131 | Fresh Ashfang tracks, Mara's accepted report, three Ashfang defeats after accepting Fangs, then Heart of the Ash. |

Readback identified six unique friendly homes, six corresponding friendly display names, 16 authored dialogue nodes, three explicit choice labels (all Mara), and six quest definitions. The current quest sequence remains exactly as described in the continuity record; Tracks has no quest prerequisite, whereas Shield, Fangs and Heart each depend on the preceding story quest. Do not turn the separate starter tutorial or an optional clue into an additional prerequisite.

### Optional narrative copy: implementation constraint, not approval

The existing [continuity record](embervale/06-development/QUEST_CONTINUITY_2026-11-19.md) describes a 184-character two-line review budget. It is a historical presentation target, not evidence that a given line fits at every UI scale, or a current engine-enforced character limit. A simple append to Elia's sole terminal node is already problematic: adding the illustrative, unapproved sentence “One date in the records doesn't add up.” with a space would grow 153 characters to 193, nine above that target. Appending “Tracks tell me where they went, not why.” to Sera's terminal node would grow 131 to 172; this is numerically within the target but not proof of readability or optionality. Both examples are review-only and must not be copied into the live mandatory instructions.

Elia currently has one terminal node and Sera a linear welcome-to-terminal conversation. Neither provides an optional history branch. If the environmental B/C/F trial on #51 and #82 later justifies narrative content and the owner approves the creative direction, keep the present instructions first, use an explicitly optional interaction with a reachable terminal, and validate new stable node/choice identities and quest/session behavior. Do not casually change an existing quest interaction node, reuse a choice ID, introduce a clue flag, imply an item or reward that does not exist, or promise a ledger investigation. The proposed art-only clues can remain annotations if the supported non-interactive authoring layer is not suitable.

### Acceptance handoff (not executed)

| Scenario | Required observation |
|---|---|
| Fresh character, no clue visits | Current tutorial/optional basic quests and Tracks → Shield → Fangs → Heart remain completable without inspecting a prop or selecting lore. |
| Elia first visit | Bank usage and bag-vs-bank crafting distinction are visible before any optional history; exiting the conversation is possible without accepting a quest. |
| Sera before and after Tracks acceptance | Current report/return behavior and Fangs prerequisite remain unchanged; an optional clue interaction must not silently substitute for required progress or create extra progress. |
| Shield and Heart alternatives | Existing rewards, once-only completion, shield retention and no-trophy Warden report remain intact, including full-bag retry and save/reload. |
| Optional story control | Without new cues, and later with each approved cue separately, a tester distinguishes observed tracks/road wear from an inferred culprit; missing all optional details does not prevent progression. |
| Presentation and safety | Inspect actual wrapping, choice labels, close/escape, quest buttons and route visibility at supported UI scales; run existing dialogue/quest/content tests and native acceptance on the exact candidate. |

### Evidence and next step

Pinned inputs on a774287: [dialogue definitions](https://github.com/Adzffs/GameEngine/blob/a774287c94f319c9fb4b7da73445ee8a115c537a/src/Dialogue/DialogueDefinitionDatabase.cpp) (blob `81e2a7f02b93bdd2ee2444326ff45d0f75306769`), [NPC definitions](https://github.com/Adzffs/GameEngine/blob/a774287c94f319c9fb4b7da73445ee8a115c537a/src/NPC/NpcDefinitionDatabase.cpp) (`b48cf3c857310a16abf3e8a2ca0e0b385a490a82`), [canonical map](https://github.com/Adzffs/GameEngine/blob/a774287c94f319c9fb4b7da73445ee8a115c537a/content/worlds/river-crossing.blockout.json) (`7b6bb74b8fed3b92117cd38a50b89ec84d0aa508`), [quest definitions](https://github.com/Adzffs/GameEngine/blob/a774287c94f319c9fb4b7da73445ee8a115c537a/src/Quest/QuestDefinitionDatabase.cpp) (`604c211cf4a6fddec71c4413321e5d1d435ae0b7`). Read exact source via GitHub, matched six names and unique map homes, counted node texts/choices and quest initializers with a focused JavaScript inspection. The current validator checks dialogue identities, node kinds, reachable terminals and global choice uniqueness; this is not a new execution of that validator.

Coordination: reviewed master `756d207d2715360289841c0b59c1b92e35f62670`, eight recent default commit IDs, default and #74 roadmap/backlog, 35 open PR summaries, two open issues, #51 at `a0972bfa236cb1cf664f4149e08208695cc910c1`, #82 at `97c76e089dd4efb411d62b1021786cdedc0a5f4f`, and changed-path inventories for #51/#81/#88 (no existing edit to this cast contract in these PRs). An attempted all-PR path inventory exceeded the available call budget, so the overlap check is targeted. Use the existing review leaf #88 rather than changing Burger's proposal or introducing an upstream divergence. Native Git remote lookup again failed DNS; native content validation, actual conversation display, game build, frozen baseline and Windows/playthrough acceptance remain unverified. GAME-007 / GAME-005 remain in progress; GAME-006 remains pending, no milestone or release gate closed. Next: original frozen paired native baseline and Windows save/recovery, then actual clue-free starter acceptance and optional visual comparison on #82. No runtime, map, lore canon, CI, master, spending, paid art, deployment or public announcement changes.
