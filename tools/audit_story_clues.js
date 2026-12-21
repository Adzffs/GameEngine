"use strict";

// Read-only design screen for the six unapproved #51 proposal pins.
const proposedPins = [
    {
        "id": "A",
        "x": 36,
        "y": 28
    },
    {
        "id": "B",
        "x": 43,
        "y": 40
    },
    {
        "id": "C",
        "x": 47,
        "y": 63
    },
    {
        "id": "D",
        "x": 20,
        "y": 54
    },
    {
        "id": "E",
        "x": 72,
        "y": 55
    },
    {
        "id": "F",
        "x": 82,
        "y": 73
    }
];

function auditStoryClues(snapshot, pins) {
    // Proposed #51 pins, not authored props or a runtime collision validator.
    const {width, height} = snapshot.size;
    if (snapshot.schema_version !== 4 || width !== 100 || height !== 100 ||
        snapshot.surfaces.length !== 1 || snapshot.surfaces[0].id !== "ground" ||
        snapshot.terrain.encoding !== "rows" || snapshot.terrain.rows.length !== height ||
        snapshot.terrain.rows.some(row => row.length !== width || /[^GDSW]/.test(row)))
        throw new Error("Expected flat River Crossing v4");
    const inBounds = (x,y) => Number.isInteger(x) && Number.isInteger(y) &&
        x >= 0 && y >= 0 && x < width && y < height;
    const terrain = (x,y) => inBounds(x,y) ? snapshot.terrain.rows[y][x] : null;
    const distance = (x,y,p) => Math.abs(x-p.x)+Math.abs(y-p.y);
    // Detection radii from NpcDefinitionDatabase.cpp; Manhattan metric from Distance.h.
    // The authored wander square overestimates possible idle locations; this is
    // deliberately NOT a simulation of aggression, leash, or combat pursuit.
    const hazardDefs = [
        ["monster.aggressive_development.001",4],
        ["monster.durable_development.001",3],
        ["monster.elite_development.001",5]
    ];
    const hazards = hazardDefs.map(([id,detection]) => {
        const p=snapshot.placements.find(p=>p.id===id);
        if (!p || p.kind!=="monster_spawn" || !inBounds(p.position.x,p.position.y) ||
            !Number.isInteger(p.spawn?.wander_radius) || p.spawn.wander_radius<0)
            throw new Error("Missing or invalid hazard: "+id);
        return {id,detection,position:p.position,wander:p.spawn.wander_radius};
    });
    function reserve(x,y) {
        const reasons=[];
        if (distance(x,y,snapshot.player_spawn)===0) reasons.push("player_spawn");
        for (const b of snapshot.buildings)
            if (x>=b.x && y>=b.y && x<b.x+b.width && y<b.y+b.height)
                reasons.push(b.id);
        for (const p of snapshot.placements) {
            const d=distance(x,y,p.position);
            if (d===0 || (d===1 && ["resource","station","npc_spawn"].includes(p.kind)))
                reasons.push(p.id);
        }
        return reasons;
    }
    function clearance(x,y) {
        return hazards.map(h=>({
            id:h.id,
            anchorDistance:distance(x,y,h.position),
            // Exact minimum Manhattan distance to any tile of the wander square.
            margin:Math.max(0,Math.abs(x-h.position.x)-h.wander)+
                Math.max(0,Math.abs(y-h.position.y)-h.wander)-h.detection
        }));
    }
    const seen=new Set();
    return pins.map(p=>{
        const {id,x,y}=p;
        if (!inBounds(x,y) || typeof id!=="string" || !id || seen.has(id))
            throw new Error("Invalid or duplicate proposal pin: "+id);
        seen.add(id);
        const footprint={grass:0,dirtOrStone:0,water:0,outside:0,reserved:0};
        for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++){
            const tx=x+dx,ty=y+dy,t=terrain(tx,ty);
            if(t===null) footprint.outside++;
            else {
                footprint[t==="G"?"grass":t==="W"?"water":"dirtOrStone"]++;
                if(reserve(tx,ty).length) footprint.reserved++;
            }
        }
        const alternatives=[];
        for(let dy=-2;dy<=2;dy++)for(let dx=-2;dx<=2;dx++){
            const d=Math.abs(dx)+Math.abs(dy),tx=x+dx,ty=y+dy;
            if(d>2 || d===0 || terrain(tx,ty)!=="G" || reserve(tx,ty).length ||
                clearance(tx,ty).some(h=>h.margin<=0)) continue;
            alternatives.push({x:tx,y:ty,offset:d});
        }
        alternatives.sort((a,b)=>a.offset-b.offset || a.y-b.y || a.x-b.x);
        return {id,x,y,terrain:terrain(x,y),reserved:reserve(x,y),footprint,
            hazardClearance:clearance(x,y),grassAlternatives:alternatives};
    });
}

module.exports = {auditStoryClues, proposedPins};
if (require.main === module) {
    try {
        if (process.argv.length !== 3) throw new Error("Usage: node tools/audit_story_clues.js <world.json>");
        const snapshot = JSON.parse(require("node:fs").readFileSync(process.argv[2], "utf8"));
        console.log(JSON.stringify(auditStoryClues(snapshot, proposedPins), null, 2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
