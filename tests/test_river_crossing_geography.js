"use strict";

// Read-only authored-map checks. Run with node tests/test_river_crossing_geography.js.
const {auditRiverCrossing} = require("../tools/audit_river_crossing_geography.js");
const snapshot = require("../content/worlds/river-crossing.blockout.json");
const clone = () => JSON.parse(JSON.stringify(snapshot));
function check(condition, message) {
    if (!condition) throw new Error(message);
}
const normal = auditRiverCrossing(clone()).fundingTravel;
check(normal.length === 2 && normal[0].actualShop && !normal[1].actualShop,
    "only Mara is an actual shop");
check(normal[0].minimumRoundTripSteps === 144 && normal[1].minimumRoundTripSteps === 8,
    "authored-map funding distances changed; inspect the geography before updating");
check(normal.every(contact => contact.copper.length === 2 &&
    contact.copper.every(node => Number.isInteger(node.oneWaySteps))),
    "both copper placements must have reachable interaction tiles");

const closed = clone();
closed.terrain.rows = closed.terrain.rows.map(row => row.slice(0,49) + "W" + row.slice(50));
const disconnected = auditRiverCrossing(closed).fundingTravel;
check(disconnected[0].minimumRoundTripSteps === null &&
    disconnected[0].copper.every(node => node.oneWaySteps === null) &&
    disconnected[1].minimumRoundTripSteps === 8,
    "disconnected west shop must not report zero or a finite route");

const noOre = clone();
noOre.placements = noOre.placements.filter(p => p.definition_id !== "resource.copper_rock");
let rejected = false;
try { auditRiverCrossing(noOre); }
catch (error) { rejected = error.message === "Missing copper funding resource"; }
check(rejected, "missing copper catalogue must not silently become a zero-distance route");
console.log("River Crossing funding geography: 5 checks passed");

const safety = auditRiverCrossing(clone()).safeRoutes;
const scenario = (result,name) => result.scenarios.find(s=>s.name===name);
const target = (s,id) => s.targets.find(p=>p.id===id);
check(safety.excludedTiles > 0 && safety.scenarios.length===4, "report leash envelope and four crossing scenarios");
for (const name of ["open","northClosed","southClosed"]) {
    const s=scenario(safety,name);
    check(s.spawnSafe && s.targets.length===27 && s.reachable===27, "all 27 services reachable outside leash: "+name);
    check(s.targets.every(t=>t.safeSteps>=t.ordinarySteps && t.ordinarySteps!==null), "safe route cannot beat ordinary route: "+name);
}
const both=scenario(safety,"bothClosed");
check(target(both,"station.furnace.001").safeSteps===null &&
    target(both,"npc.development_guide.001").safeSteps!==null, "both crossings separate eastern services");
const threatened=clone();
threatened.placements.find(p=>p.id==="monster.aggressive_development.001").position={x:14,y:25,surface_id:"ground"};
const guide=target(scenario(auditRiverCrossing(threatened).safeRoutes,"open"),"npc.development_guide.001");
check(guide.ordinarySteps!==null && guide.safeSteps===null, "walkable service inside leash is not a safe destination");
const threatenedSpawn=clone();
threatenedSpawn.placements.find(p=>p.id==="monster.aggressive_development.001").position={...threatenedSpawn.player_spawn};
const unsafe=scenario(auditRiverCrossing(threatenedSpawn).safeRoutes,"open");
check(!unsafe.spawnSafe && unsafe.reachable===0 && unsafe.targets.every(t=>t.safeSteps===null), "unsafe spawn must not produce safe routes");
const unknown=clone();
unknown.placements.find(p=>p.id==="monster.aggressive_development.001").definition_id="npc.unknown";
let unknownRejected=false;
try { auditRiverCrossing(unknown); } catch(error) { unknownRejected=error.message.startsWith("Unknown or invalid monster"); }
check(unknownRejected,"unknown monster must fail closed");
const publication=require("../content/published/river-crossing-v1/world.json");
check(JSON.stringify(auditRiverCrossing(publication).safeRoutes)===JSON.stringify(safety), "published world has matching safe routes");
console.log("River Crossing leash and crossing geography: 12 checks passed");

// Malformed authoring drafts must fail before coordinate keys can alias or
// a building loop can consume unbounded work. Keep overlap probes above:
// intentional invalid placements are useful for the static hazard model.
function rejectsEdit(edit, prefix) {
    const candidate = clone();
    edit(candidate);
    let message = "";
    try { auditRiverCrossing(candidate); } catch (error) { message = error.message; }
    check(message.startsWith(prefix), "expected " + prefix + ", got " + message);
}
rejectsEdit(s => { s.terrain.rows[0] = Array(100).fill("G"); }, "Expected the flat");
rejectsEdit(s => { s.terrain.rows = null; }, "Expected the flat");
rejectsEdit(s => { s.surfaces = [null]; }, "Expected the flat");
rejectsEdit(s => { s.player_spawn.x = 100; }, "Invalid player spawn");
rejectsEdit(s => { s.player_spawn.x = 5.5; }, "Invalid player spawn");
rejectsEdit(s => { s.player_spawn.surface_id = "upper"; }, "Invalid player spawn");
rejectsEdit(s => { s.placements[10].position.x = 100; }, "Invalid placement position");
rejectsEdit(s => { s.placements[10].position.x = -1; }, "Invalid placement position");
rejectsEdit(s => { s.placements[10].position.y = 0.5; }, "Invalid placement position");
rejectsEdit(s => { s.placements[10].position.surface_id = "upper"; }, "Invalid placement position");
rejectsEdit(s => { s.placements[1].id = s.placements[0].id; }, "Invalid or duplicate placement ID");
rejectsEdit(s => { s.placements = Array(4097).fill(s.placements[0]); }, "Invalid placement list");
rejectsEdit(s => { s.buildings = Array(65).fill(s.buildings[0]); }, "Invalid building list");
rejectsEdit(s => { s.buildings[0].width = 1000000000; }, "Invalid building geometry");
rejectsEdit(s => { s.buildings[0].x = 92; }, "Invalid building geometry");
rejectsEdit(s => { s.buildings[0].door_offset = 0; }, "Invalid building geometry");
rejectsEdit(s => { s.buildings[0].door_offset = 4.5; }, "Invalid building geometry");
rejectsEdit(s => { s.buildings.push({...s.buildings[0]}); }, "Invalid or duplicate building ID");
console.log("River Crossing malformed geometry: 18 checks passed");


// Review-only landmark draft: use existing stone terrain to distinguish the
// northern causeway and workshop frontage, preserving the dirt south crossing.
const landmark = require("../content/worlds/river-crossing.landmark-draft.json");
check(landmark.revision === snapshot.revision + 1, "landmark draft advances revision once");
const withoutTerrainRows = s => {
    const copy = JSON.parse(JSON.stringify(s));
    delete copy.revision;
    delete copy.terrain.rows;
    return copy;
};
check(JSON.stringify(withoutTerrainRows(landmark)) === JSON.stringify(withoutTerrainRows(snapshot)),
    "landmark draft must preserve every non-visual field");
let northStone = 0, workshopStone = 0, otherChanges = 0;
for (let y=0; y<100; y++) for (let x=0; x<100; x++) {
    const before = snapshot.terrain.rows[y][x], after = landmark.terrain.rows[y][x];
    if (before === after) continue;
    if (before !== "D" || after !== "S") { otherChanges++; continue; }
    if (x>=44 && x<=58 && y>=29 && y<=31) northStone++;
    else if (x>=66 && x<=75 && y>=52 && y<=54) workshopStone++;
    else otherChanges++;
}
check(northStone === 45, "northern causeway must have 45 stone tiles");
check(workshopStone === 30, "workshop frontage must have 30 stone tiles");
check(otherChanges === 0, "all other tiles including southern causeway must be unchanged");
check(JSON.stringify(auditRiverCrossing(landmark)) === JSON.stringify(auditRiverCrossing(snapshot)),
    "landmark draft must preserve the entire static geography audit");
check(JSON.stringify(auditRiverCrossing(landmark)) === JSON.stringify(auditRiverCrossing(publication)),
    "landmark draft must preserve published-map static geography");
console.log("River Crossing landmark draft: 7 checks passed");
