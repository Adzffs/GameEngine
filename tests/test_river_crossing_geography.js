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


// Review-only landmark draft: retain the distinct north causeway and connect
// the bank and workshop frontage with the existing stone terrain.
const landmark = require("../content/worlds/river-crossing.landmark-draft.json");
check(landmark.revision === snapshot.revision + 2, "landmark draft advances revision twice");
const withoutTerrainRows = s => {
    const copy = JSON.parse(JSON.stringify(s));
    delete copy.revision;
    delete copy.terrain.rows;
    return copy;
};
check(JSON.stringify(withoutTerrainRows(landmark)) === JSON.stringify(withoutTerrainRows(snapshot)),
    "landmark draft must preserve every non-visual field");
let northStone = 0, workshopStone = 0, bankStone = 0, doorStone = 0, yardStone = 0, otherChanges = 0;
for (let y=0; y<100; y++) for (let x=0; x<100; x++) {
    const before = snapshot.terrain.rows[y][x], after = landmark.terrain.rows[y][x];
    if (before === after) continue;
    if (!/[GD]/.test(before) || after !== "S") { otherChanges++; continue; }
    if (before === "D" && x>=44 && x<=58 && y>=29 && y<=31) northStone++;
    else if (before === "D" && x>=66 && x<=75 && y>=52 && y<=54) workshopStone++;
    else if ((x>=32 && x<=34 && y===28) || (x===33 && y===27)) bankStone++;
    else if (x>=68 && x<=70 && y===49) doorStone++;
    else if (x>=68 && x<=73 && y>=50 && y<=51) yardStone++;
    else otherChanges++;
}
check(northStone === 45, "northern causeway must have 45 stone tiles");
check(workshopStone === 30, "workshop frontage must have 30 stone tiles");
check(bankStone === 4, "bank frontage must have four new stone tiles");
check(doorStone === 3, "workshop doorway must have three new stone tiles");
check(yardStone === 12, "workshop station yard must have twelve new stone tiles");
check(otherChanges === 0, "all other tiles including southern causeway must be unchanged");
const stone = ([x,y]) => landmark.terrain.rows[y][x] === "S";
check([[69,48],[69,49],[69,50],[69,51],[69,52],[68,51],
    [70,51],[71,51],[72,51],[73,51]].every(stone),
    "door and both station approach tiles must connect to the stone yard");
check(landmark.terrain.rows[29][33] === "D" && [[32,28],[33,28],[34,28],[33,27]].every(stone),
    "bank approach must visibly join the unchanged northern road");
check(JSON.stringify(auditRiverCrossing(landmark)) === JSON.stringify(auditRiverCrossing(snapshot)),
    "landmark draft must preserve the entire static geography audit");
check(JSON.stringify(auditRiverCrossing(landmark)) === JSON.stringify(auditRiverCrossing(publication)),
    "landmark draft must preserve published-map static geography");
console.log("River Crossing landmark draft: 12 checks passed");

// Equal safe and ordinary distances do not prove that every shortest
// path is safe. Include diagonal corner clearance in the conservative model.
const riskIds = (s,classification) => s.targets.filter(t=>t.shortestRisk===classification).map(t=>t.id).sort().join(",");
const mixedOre = "resource.coal_rock.001,resource.iron_rock.001";
check(riskIds(scenario(safety,"open"),"mixed")===mixedOre,"two quarry resources have mixed shortest paths");
check(riskIds(scenario(safety,"northClosed"),"mixed")===mixedOre,"south route alone retains mixed quarry paths");
check(scenario(safety,"southClosed").targets.every(t=>t.shortestRisk==="all-safe"),"north route alone has only safe shortest service paths");
check(both.targets.filter(t=>t.shortestRisk==="unreachable").length===11 &&
    both.targets.filter(t=>t.shortestRisk==="all-safe").length===16,"both closures distinguish unreachable from safe");
check(guide.shortestRisk==="none-safe","threatened guide has no safe shortest path");
check(unsafe.targets.every(t=>t.ordinarySteps===null?t.shortestRisk==="unreachable":t.shortestRisk==="none-safe"),"unsafe spawn contaminates every reachable shortest path");
check(safety.scenarios.every(s=>s.targets.every(t=>t.ordinarySteps===null?t.shortestRisk==="unreachable":
    t.safeSteps===t.ordinarySteps?["all-safe","mixed"].includes(t.shortestRisk):t.shortestRisk==="none-safe")),"classification agrees with distance semantics");
check(scenario(safety,"open").targets.filter(t=>t.shortestRisk==="mixed").every(t=>t.detourSteps===0),"mixed route has a safe equal-length alternative");
console.log("River Crossing shortest-path risk: 8 checks passed");

    
// #51 proposal only: screen exact viewing positions, without claiming props or
// adding them to the 27 service targets. Keep the static return route symmetric.
const clueView = (s,id) => s.clueViews.find(p=>p.id===id);
check(safety.scenarios.every(s=>s.clueViews.map(p=>p.id+":"+p.x+","+p.y).join(";")==="B:42,40;C:47,63;F:82,71"),
    "all four scenarios use the proposal's exact viewing positions");
for(const name of ["open","northClosed","southClosed"]) {
    const s=scenario(safety,name);
    check(s.clueViews.every(p=>p.safeSteps!==null && p.safeSteps>=p.ordinarySteps),
        "each proposed view has a conservative route with one or both crossings: "+name);
}
check(clueView(both,"B").safeSteps!==null && clueView(both,"C").safeSteps!==null &&
    clueView(both,"F").ordinarySteps===null && clueView(both,"F").shortestRisk==="unreachable",
    "both closures isolate the eastern view but not the two western views");
const dangerView=clone();
dangerView.placements.find(p=>p.id==="monster.aggressive_development.001").position={x:82,y:76,surface_id:"ground"};
const dangerousF=clueView(scenario(auditRiverCrossing(dangerView).safeRoutes,"open"),"F");
check(dangerousF.ordinarySteps!==null && dangerousF.safeSteps===null && dangerousF.shortestRisk==="none-safe",
    "a walkable viewpoint inside a moved hostile envelope is not safe");
const wetView=clone();
wetView.terrain.rows[40]=wetView.terrain.rows[40].slice(0,42)+"W"+wetView.terrain.rows[40].slice(43);
const wetB=clueView(scenario(auditRiverCrossing(wetView).safeRoutes,"open"),"B");
check(wetB.ordinarySteps===null && wetB.safeSteps===null && wetB.shortestRisk==="unreachable",
    "a blocked exact viewpoint cannot borrow a neighbouring approach");
check(unsafe.clueViews.every(p=>p.safeSteps===null),"unsafe spawn cannot produce a safe view");
check(safety.scenarios.every(s=>s.reachable===s.targets.filter(p=>p.safeSteps!==null).length &&
    s.targets.length===27),"proposal views do not alter service accounting");
console.log("Proposed story viewing routes: 9 checks passed");


// Local quarry/workshop travel is independent of arrival from spawn. Exact
// minima over legal cardinal approaches, with no claim about live tie breaks.
const expectedWorkshop = [
    ["resource.authored.000010",18],["resource.authored.000011",21],
    ["resource.coal_rock.001",25],["resource.copper_rock.001",14],
    ["resource.iron_rock.001",21],["resource.tin_rock.001",17],
    ["station.crafting_table.001",3]
];
for (const s of safety.scenarios) {
    check(JSON.stringify(s.workshopLegs.map(p=>[p.id,p.ordinarySteps]))===JSON.stringify(expectedWorkshop),
        "local workshop leg inventory and distances: "+s.name);
    check(s.workshopLegs.every(p=>p.safeSteps===p.ordinarySteps && p.detourSteps===0),
        "each local workshop leg has a safe minimum: "+s.name);
}
check(target(both,"station.furnace.001").ordinarySteps===null &&
    both.workshopLegs.every(p=>p.safeSteps!==null),
    "local eastern workshop routes remain connected without spawn access");
check(JSON.stringify(unsafe.workshopLegs)===JSON.stringify(scenario(safety,"open").workshopLegs),
    "a western unsafe spawn must not contaminate independent eastern legs");
const threatenedWorkshop=clone();
threatenedWorkshop.placements.find(p=>p.id==="monster.aggressive_development.001").position=
    {x:68,y:50,surface_id:"ground"};
const threatenedLegs=scenario(auditRiverCrossing(threatenedWorkshop).safeRoutes,"open").workshopLegs;
check(threatenedLegs.every(p=>p.ordinarySteps!==null && p.safeSteps===null && p.detourSteps===null),
    "no safe route may start at a furnace whose every approach is inside the leash");
const closedFurnace=clone();
for(const [x,y] of [[67,50],[69,50],[68,49],[68,51]])
    closedFurnace.terrain.rows[y]=closedFurnace.terrain.rows[y].slice(0,x)+"W"+closedFurnace.terrain.rows[y].slice(x+1);
const closedLegs=scenario(auditRiverCrossing(closedFurnace).safeRoutes,"open").workshopLegs;
check(closedLegs.every(p=>p.ordinarySteps===null && p.safeSteps===null && p.detourSteps===null),
    "a furnace with no legal approaches cannot produce a local route");
console.log("Local quarry/workshop routes: 12 checks passed");

// Classify all shortest local approach pairs, not merely the existence of a
// screened minimum. Synthetic hostile positions are diagnostic, not map edits.
check(safety.scenarios.every(s => s.workshopLegs.every(p => p.shortestRisk === "all-safe")),
    "all canonical local workshop minima avoid the conservative envelope");
check(threatenedLegs.every(p => p.shortestRisk === "none-safe"),
    "all threatened furnace starts are risky");
check(closedLegs.every(p => p.shortestRisk === "unreachable"),
    "blocked furnace approaches are unreachable, not unsafe routes");
const mixedWorkshop = clone();
mixedWorkshop.placements.find(p => p.id === "monster.aggressive_development.001").position =
    {x:80,y:52,surface_id:"ground"};
const mixedLegs = scenario(auditRiverCrossing(mixedWorkshop).safeRoutes,"open").workshopLegs;
check(mixedLegs.filter(p => p.id.startsWith("resource.")).every(p =>
    p.shortestRisk === "mixed" && p.safeSteps === p.ordinarySteps),
    "equally short safe and risky quarry routes must be distinguished");
check(mixedLegs.find(p => p.id === "station.crafting_table.001").shortestRisk === "all-safe",
    "unaffected crafting-table route retains all-safe classification");
const mixedStarts = clone();
mixedStarts.placements.find(p => p.id === "monster.aggressive_development.001").position =
    {x:68,y:43,surface_id:"ground"};
const mixedStartLegs = scenario(auditRiverCrossing(mixedStarts).safeRoutes,"open").workshopLegs;
check(mixedStartLegs.every(p => p.shortestRisk === "mixed"),
    "multi-source propagation must include risky zero-distance furnace approaches");
console.log("Local workshop shortest-path risk: 6 checks passed");


// Optional story stops must remain distinct from mandatory service routes.
const clueLeg = (s,id) => s.clueLegs.find(p=>p.id===id);
const expectedClueLegs = [
    ["B",22,37,15],["C",51,51,0],["F",14,30,16]
];
for (const name of ["open","northClosed"]) {
    check(JSON.stringify(scenario(safety,name).clueLegs.map(p=>[p.id,p.directSteps,p.viaSteps,p.extraSteps]))===
        JSON.stringify(expectedClueLegs), "expected optional stop cost: "+name);
}
check(clueLeg(scenario(safety,"southClosed"),"C").extraSteps===32,
    "visiting the south approach with its crossing closed requires a detour");
check(clueLeg(both,"C").directSteps===null && clueLeg(both,"C").viaSteps===null &&
    clueLeg(both,"C").extraSteps===null, "disconnected service leg does not report a detour");
check(clueLeg(both,"F").extraSteps===16 && clueLeg(both,"B").extraSteps===15,
    "independent local stops remain connected on each bank");
check(safety.scenarios.every(s=>s.clueLegs.every(p=>p.viaSteps===null ||
    (p.directSteps!==null && p.extraSteps===p.viaSteps-p.directSteps && p.extraSteps>=0))),
    "screened stop cannot improve the direct minimum");
const blockedB=clueLeg(scenario(auditRiverCrossing(wetView).safeRoutes,"open"),"B");
check(blockedB.directSteps!==null && blockedB.viaSteps===null && blockedB.extraSteps===null,
    "blocked optional view does not erase a viable direct service route");
const hostileF=clueLeg(scenario(auditRiverCrossing(dangerView).safeRoutes,"open"),"F");
check(hostileF.directSteps!==null && hostileF.viaSteps===null && hostileF.extraSteps===null,
    "threatened optional view does not erase a viable direct service route");
const missingClueOrigin=clone();
missingClueOrigin.placements=missingClueOrigin.placements.filter(p=>p.id!=="resource.copper_rock.001");
const absentF=clueLeg(scenario(auditRiverCrossing(missingClueOrigin).safeRoutes,"open"),"F");
check(absentF.directSteps===null && absentF.viaSteps===null && absentF.extraSteps===null,
    "missing exact service endpoint is not replaced with another copper node");
check(JSON.stringify(unsafe.clueLegs)===JSON.stringify(scenario(safety,"open").clueLegs),
    "independent local story legs do not depend on a safe spawn");
console.log("Optional story stop detours: 10 checks passed");


// Distinguish an available shortest visit from an unavoidable one. The
// excluded vertex is not a wall and must not alter diagonal corner clearance.
for (const name of ["open","northClosed"]) {
    const c=clueLeg(scenario(safety,name),"C");
    check(c.directSteps===51 && c.viaSteps===51 && c.withoutViewSteps===51 &&
        c.shortestVisit==="some", "repair verge is avoidable at no movement cost: "+name);
}
check(clueLeg(scenario(safety,"southClosed"),"C").shortestVisit==="none",
    "closed southern crossing puts the repair verge off every shortest route");
check(clueLeg(both,"C").shortestVisit==="unreachable" &&
    clueLeg(both,"C").withoutViewSteps===null, "disconnected leg has no shortest visit");
check(safety.scenarios.every(s=>s.clueLegs.filter(p=>p.id!=="C").every(p=>
    p.shortestVisit==="none" && p.withoutViewSteps===p.directSteps)),
    "landing and quarry cues are avoidable at the direct minimum");
check(blockedB.shortestVisit==="none" && hostileF.shortestVisit==="none",
    "unavailable optional vertices do not imply unavoidable visits");
check(absentF.shortestVisit==="unreachable" && absentF.withoutViewSteps===null,
    "missing exact endpoint remains unreachable");
const forcedVisit=clone();
forcedVisit.placements.find(p=>p.id==="npc.nessa_thorne.001").position=
    {x:47,y:62,surface_id:"ground"};
for (const [x,y] of [[47,61],[46,62],[48,62]])
    forcedVisit.terrain.rows[y]=forcedVisit.terrain.rows[y].slice(0,x)+"W"+forcedVisit.terrain.rows[y].slice(x+1);
const forcedC=clueLeg(scenario(auditRiverCrossing(forcedVisit).safeRoutes,"open"),"C");
check(forcedC.directSteps!==null && forcedC.viaSteps===forcedC.directSteps &&
    forcedC.withoutViewSteps===null && forcedC.shortestVisit==="all",
    "a sole legal service approach at the view is an unavoidable visit");
console.log("Shortest story visit classification: 8 checks passed");


// Preserve exact legal service approaches, not merely the best one.
for (const name of ["open","northClosed","southClosed","bothClosed"]) {
    const targets=scenario(safety,name).targets;
    const allApproaches=targets.flatMap(t=>t.approaches);
    const expected=name==="bothClosed"?64:108;
    check(allApproaches.length===108 &&
        allApproaches.filter(a=>a.ordinarySteps!==null).length===expected &&
        allApproaches.filter(a=>a.safeSteps!==null).length===expected,
        "canonical approach counts: "+name);
    for (const t of targets) {
        const minimum=field=>{
            const values=t.approaches.map(a=>a[field]).filter(n=>n!==null);
            return values.length?Math.min(...values):null;
        };
        check(minimum("ordinarySteps")===t.ordinarySteps &&
            minimum("safeSteps")===t.safeSteps,
            "approach minima reproduce target totals: "+t.id+" "+name);
        check(t.approaches.every(a=>a.safeSteps===null ||
            (a.ordinarySteps!==null && a.safeSteps>=a.ordinarySteps)),
            "screened approach cannot beat ordinary distance: "+t.id+" "+name);
    }
}
const partlyThreatened=clone();
partlyThreatened.placements.find(p=>p.id==="monster.aggressive_development.001").position=
    {x:21,y:25,surface_id:"ground"};
const partialGuide=target(scenario(auditRiverCrossing(partlyThreatened).safeRoutes,"open"),
    "npc.development_guide.001");
check(partialGuide.shortestRisk==="all-safe" && partialGuide.safeSteps===8 &&
    partialGuide.approaches.length===4,"best safe path alone conceals a threatened approach");
check(partialGuide.approaches.some(a=>a.x===15&&a.y===25&&a.ordinarySteps===10&&a.safeSteps===null) &&
    partialGuide.approaches.filter(a=>a.safeSteps!==null).length===3,
    "east approach is threatened but the other three remain screened-reachable");
check(unsafe.targets.every(t=>t.approaches.every(a=>a.safeSteps===null)),
    "unsafe spawn must not produce reachable individual screened approaches");
console.log("Individual service approach distances: 223 checks passed");


// Service-wide minima hide ties at individual legal interaction tiles.
const expectedApproachRisk = {
    open:[101,7,0,0], northClosed:[101,7,0,0],
    southClosed:[108,0,0,0], bothClosed:[64,0,0,44]
};
const approachClasses=["all-safe","mixed","none-safe","unreachable"];
for (const s of safety.scenarios) {
    const approaches=s.targets.flatMap(t=>t.approaches);
    check(JSON.stringify(approachClasses.map(c=>approaches.filter(a=>a.shortestRisk===c).length))===
        JSON.stringify(expectedApproachRisk[s.name]),"individual approach risk counts: "+s.name);
    for (const t of s.targets) {
        check(t.approaches.every(a=>a.ordinarySteps===null?a.shortestRisk==="unreachable":
            a.safeSteps!==a.ordinarySteps?a.shortestRisk==="none-safe":
            ["all-safe","mixed"].includes(a.shortestRisk)),
            "individual risk agrees with distance semantics: "+t.id+" "+s.name);
        const best=t.approaches.filter(a=>a.ordinarySteps===t.ordinarySteps);
        const aggregate=t.ordinarySteps===null?"unreachable":
            best.every(a=>a.shortestRisk==="none-safe")?"none-safe":
            best.every(a=>a.shortestRisk==="all-safe")?"all-safe":"mixed";
        check(aggregate===t.shortestRisk,"individual risk reproduces service-wide classification: "+t.id+" "+s.name);
    }
}
for (const name of ["open","northClosed"]) {
    const mixed=scenario(safety,name).targets.flatMap(t=>t.approaches
        .filter(a=>a.shortestRisk==="mixed").map(a=>t.id+":"+a.x+","+a.y)).sort();
    check(JSON.stringify(mixed)===JSON.stringify([
        "resource.coal_rock.001:94,69","resource.coal_rock.001:95,68",
        "resource.coal_rock.001:95,70","resource.coal_rock.001:96,69",
        "resource.iron_rock.001:90,68","resource.iron_rock.001:91,69",
        "resource.iron_rock.001:92,68"
    ]),"exact mixed quarry approaches: "+name);
}
check(partialGuide.approaches.find(a=>a.x===15&&a.y===25).shortestRisk==="none-safe",
    "threatened guide approach remains none-safe even if the best approach is safe");
check(unsafe.targets.every(t=>t.approaches.every(a=>a.shortestRisk===
    (a.ordinarySteps===null?"unreachable":"none-safe"))),"unsafe spawn has no safe shortest approaches");
console.log("Individual approach shortest-path risk: 224 checks passed");


// Recovery/storage trips must be measured from each legal service approach,
// not inferred from the spawn or independent service-wide minima.
const bankRiskCounts = {
    open:[104,0,0,0], northClosed:[97,7,0,0],
    southClosed:[104,0,0,0], bothClosed:[60,0,0,44]
};
for (const name of ["open","northClosed","southClosed","bothClosed"]) {
    const s=scenario(safety,name);
    const bank=s.bankReturn;
    check(bank.length===26 && !bank.some(p=>p.id==="station.bank.001"),
        "exact bank return service inventory: "+name);
    const approaches=bank.flatMap(p=>p.approaches);
    check(approaches.length===104 &&
        approaches.filter(a=>a.ordinarySteps!==null).length===(name==="bothClosed"?60:104) &&
        approaches.filter(a=>a.safeSteps!==null).length===(name==="bothClosed"?60:104),
        "bank return crossing connectivity: "+name);
    check(JSON.stringify(approachClasses.map(c=>approaches.filter(a=>a.shortestRisk===c).length))===
        JSON.stringify(bankRiskCounts[name]),"bank return risk counts: "+name);
    for(const p of bank) {
        check(JSON.stringify(p.approaches.map(a=>[a.x,a.y]))===
            JSON.stringify(target(s,p.id).approaches.map(a=>[a.x,a.y])),
            "bank return preserves each legal interaction tile: "+p.id+" "+name);
        check(p.approaches.every(a=>a.ordinarySteps===null?
            a.safeSteps===null && a.shortestRisk==="unreachable":
            (a.safeSteps===null || a.safeSteps>=a.ordinarySteps) &&
            (a.safeSteps!==a.ordinarySteps?a.shortestRisk==="none-safe":
                ["all-safe","mixed"].includes(a.shortestRisk))),
            "bank return distance/risk consistency: "+p.id+" "+name);
    }
}
check(unsafe.bankReturn.length===26 &&
    unsafe.bankReturn.some(p=>p.approaches.some(a=>a.safeSteps!==null)),
    "unsafe spawn cannot invalidate unrelated safe bank routes");
const bankBlocked=clone();
for(const [x,y] of [[32,27],[34,27],[33,26],[33,28]])
    bankBlocked.terrain.rows[y]=bankBlocked.terrain.rows[y].slice(0,x)+"W"+bankBlocked.terrain.rows[y].slice(x+1);
const unavailableBank=scenario(auditRiverCrossing(bankBlocked).safeRoutes,"open");
check(unavailableBank.bankReturn.every(p=>p.approaches.every(a=>
    a.ordinarySteps===null && a.safeSteps===null && a.shortestRisk==="unreachable")),
    "no legal bank approach cannot yield a return route");
const bankThreatened=clone();
bankThreatened.placements.find(p=>p.id==="monster.aggressive_development.001").position=
    {x:33,y:27,surface_id:"ground"};
const dangerousBank=scenario(auditRiverCrossing(bankThreatened).safeRoutes,"open");
check(dangerousBank.bankReturn.every(p=>p.approaches.every(a=>
    a.safeSteps===null && (a.ordinarySteps===null?a.shortestRisk==="unreachable":a.shortestRisk==="none-safe"))),
    "all bank approaches inside leash make every return unscreened");
console.log("Bank return geography: 223 checks passed");


// A service visit joins the outbound and return leg at the SAME tile.
for (const s of safety.scenarios) {
    const visits=s.serviceBankVisits;
    check(visits.length===26 && visits.filter(v=>v.safeSteps!==null).length===
        (s.name==="bothClosed"?15:26), "connected service visits: "+s.name);
    check(visits.filter(v=>v.safeGap>0).length===(s.name==="open"?8:1),
        "independent screened minima undercount some visits: "+s.name);
    for (const v of visits) {
        const there=target(s,v.id);
        const back=s.bankReturn.find(p=>p.id===v.id);
        check(JSON.stringify(v.approaches.map(a=>[a.x,a.y]))===
            JSON.stringify(there.approaches.map(a=>[a.x,a.y])), "visit approach inventory: "+v.id);
        for (const [field,independent,gap] of [
            ["ordinarySteps","ordinaryIndependent","ordinaryGap"],
            ["safeSteps","safeIndependent","safeGap"]]) {
            const min=values=>{
                const finite=values.filter(n=>n!==null);
                return finite.length?Math.min(...finite):null;
            };
            const add=(a,b)=>a===null||b===null?null:a+b;
            check(v.approaches.every((a,i)=>a[field]===
                add(there.approaches[i][field],back.approaches[i][field])),
                "joined approach arithmetic: "+v.id+" "+field);
            check(v[field]===min(v.approaches.map(a=>a[field])) &&
                v[independent]===add(there[field],min(back.approaches.map(a=>a[field]))),
                "joined and independent minima: "+v.id+" "+field);
            check(v[gap]===(v[field]===null||v[independent]===null?null:v[field]-v[independent]) &&
                (v[gap]===null||v[gap]>=0),"joining cannot beat independent minima: "+v.id+" "+field);
        }
    }
}
const openVisits=scenario(safety,"open").serviceBankVisits;
const guideVisit=openVisits.find(v=>v.id==="npc.development_guide.001");
check(guideVisit.safeIndependent===25 && guideVisit.safeSteps===27 && guideVisit.safeGap===2,
    "guide's independent shortest legs do not meet on one tile");
check(unsafe.serviceBankVisits.every(v=>v.safeSteps===null),
    "unsafe spawn cannot yield a screened complete visit");
check(unavailableBank.serviceBankVisits.every(v=>v.ordinarySteps===null&&v.safeSteps===null),
    "blocked bank cannot yield a complete visit");
check(dangerousBank.serviceBankVisits.every(v=>v.safeSteps===null&&v.safeGap===null),
    "threatened bank cannot yield a screened visit");
console.log("Same-approach service visits passed");
