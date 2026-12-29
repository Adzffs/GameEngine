"use strict";

const {auditStoryClues, proposedPins} = require("../tools/audit_story_clues.js");
const snapshot = require("../content/worlds/river-crossing.blockout.json");

function checks(audit, snapshot, pins) {
    let count=0;
    function check(condition, message){if(!condition) throw new Error(message); count++;}
    const copy=()=>JSON.parse(JSON.stringify(snapshot));
    const result=audit(snapshot,pins), by=id=>result.find(p=>p.id===id);
    check(result.length===6 && result.every(p=>p.reserved.length===0),"six unoccupied exact pins");
    check(by("C").terrain==="D" && by("E").terrain==="D" && by("F").terrain==="D","three dirt pins");
    check(by("B").footprint.water>0 || snapshot.terrain.rows[40][45]==="W","landing bank adjacency");
    check(by("A").footprint.reserved>0,"records footprint overlaps protected access");
    check(by("C").grassAlternatives.length>0 && by("C").grassAlternatives.every(p=>p.y!==63),"south crossing has off-centre grass alternatives");
    check(by("F").hazardClearance.find(h=>h.id==="monster.aggressive_development.001").margin===7,"Ashfang margin at F");
    const moved=copy(); moved.placements.find(p=>p.id==="monster.aggressive_development.001").position={x:82,y:76,surface_id:"ground"};
    check(audit(moved,pins).find(p=>p.id==="F").hazardClearance[0].margin===-1,"closer hostile flagged");
    const changed=copy(); changed.placements.find(p=>p.id==="npc.elia_reed.001").position={x:36,y:27,surface_id:"ground"};
    check(audit(changed,pins).find(p=>p.id==="A").reserved.includes("npc.elia_reed.001"),"new service approach conflict");
    const edge=audit(snapshot,[{id:"edge",x:0,y:0}])[0];
    check(edge.footprint.outside===5,"edge footprint clipped and reported");
    let rejected=0;
    for(const invalid of [[{id:"bad",x:-1,y:0}],[pins[0],pins[0]]]){
        try{audit(snapshot,invalid);}catch(e){rejected++;}
    }
    check(rejected===2,"out-of-bounds and duplicate pins rejected");
    const missing=copy(); missing.placements=missing.placements.filter(p=>p.id!=="monster.elite_development.001");
    let missingRejected=false; try{audit(missing,pins);}catch(e){missingRejected=true;}
    check(missingRejected,"missing hazard does not silently become safe");
    return count;
}

console.log("Proposed story-clue geography: "+checks(auditStoryClues,snapshot,proposedPins)+" checks passed");
