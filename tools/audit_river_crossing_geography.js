"use strict";

function auditRiverCrossing(snapshot) {
    // Design diagnostic for this exact flat River Crossing schema, not a runtime validator.
    const {width, height} = snapshot?.size ?? {};
    if (snapshot?.schema_version !== 4 || width !== 100 || height !== 100 ||
        !Array.isArray(snapshot.surfaces) || snapshot.surfaces.length !== 1 ||
        snapshot.surfaces[0]?.id !== "ground" ||
        snapshot.terrain?.encoding !== "rows" || !Array.isArray(snapshot.terrain.rows) ||
        snapshot.terrain.rows.length !== height ||
        snapshot.terrain.rows.some(row => typeof row !== "string" ||
            row.length !== width || /[^GDSW]/.test(row)))
        throw new Error("Expected the flat 100x100 River Crossing v4 snapshot");

    // Reject malformed geometry before flattening coordinates or entering any
    // footprint/path loops. These limits match the bounded starter authoring
    // contract; this diagnostic still does not replace the runtime validator.
    const groundPosition = p => p?.surface_id === "ground" &&
        Number.isInteger(p.x) && Number.isInteger(p.y) &&
        p.x >= 0 && p.x < width && p.y >= 0 && p.y < height;
    if (!groundPosition(snapshot.player_spawn))
        throw new Error("Invalid player spawn position");
    if (!Array.isArray(snapshot.placements) || snapshot.placements.length > 4096)
        throw new Error("Invalid placement list or count");
    if (!Array.isArray(snapshot.buildings) || snapshot.buildings.length > 64)
        throw new Error("Invalid building list or count");
    const ids = new Set();
    for (const p of snapshot.placements) {
        if (typeof p?.id !== "string" || !p.id || ids.has(p.id))
            throw new Error("Invalid or duplicate placement ID");
        ids.add(p.id);
        if (!groundPosition(p.position))
            throw new Error("Invalid placement position: " + p.id);
    }
    for (const b of snapshot.buildings) {
        if (typeof b?.id !== "string" || !b.id || ids.has(b.id))
            throw new Error("Invalid or duplicate building ID");
        ids.add(b.id);
        if (![b.x,b.y,b.width,b.height,b.door_offset].every(Number.isInteger) ||
            b.x < 1 || b.y < 1 || b.width < 5 || b.width > 16 ||
            b.height < 4 || b.height > 12 || b.x + b.width >= width ||
            b.y + b.height >= height || b.door_offset < 1 ||
            b.door_offset >= b.width - 1)
            throw new Error("Invalid building geometry: " + b.id);
    }
    const key = (x, y) => y * width + x;
    const blocked = new Set(), occupied = new Set();
    for (const p of snapshot.placements) {
        const k = key(p.position.x, p.position.y);
        if (p.kind === "resource" || p.kind === "station") blocked.add(k);
        else if (p.kind === "npc_spawn" || p.kind === "monster_spawn") occupied.add(k);
        else throw new Error("Unsupported placement kind: " + p.kind);
    }
    const inside = (x, y, b) => x >= b.x && x < b.x + b.width && y >= b.y && y < b.y + b.height;
    for (const b of snapshot.buildings)
        for (let y = b.y; y < b.y + b.height; y++)
            for (let x = b.x; x < b.x + b.width; x++)
                if ((x === b.x || y === b.y || x === b.x + b.width - 1 || y === b.y + b.height - 1) &&
                    !(x === b.x + b.door_offset && y === b.y + b.height - 1)) blocked.add(key(x, y));
    const walk = (x, y, closed = new Set()) => x >= 0 && y >= 0 && x < width && y < height &&
        snapshot.terrain.rows[y][x] !== "W" && !blocked.has(key(x, y)) && !closed.has(key(x, y));
    const cardinal = [[0,-1],[1,0],[0,1],[-1,0]];
    const directions = [...cardinal, [1,-1],[1,1],[-1,1],[-1,-1]];
    function distances(start, closed = new Set()) {
        if (!walk(...start, closed)) throw new Error("Blocked player spawn");
        return distancesFrom([start], closed);
    }
    // Multi-source BFS gives the minimum over legal interaction tiles without
    // assuming which tile the live movement system actually chooses.
    function distancesFrom(starts, closed = new Set(), avoidVisit = null) {
        const result = new Map(), queue = [];
        for (const start of starts) {
            const k = key(...start);
            if (k !== avoidVisit && walk(...start, closed) && !result.has(k)) {
                result.set(k, 0);
                queue.push(start);
            }
        }
        for (let i = 0; i < queue.length; i++) {
            const [x, y] = queue[i];
            for (const [dx, dy] of directions) {
                const nx = x + dx, ny = y + dy, k = key(nx, ny);
                if (k === avoidVisit || !walk(nx, ny, closed) || result.has(k) ||
                    (dx && dy && (!walk(x + dx, y, closed) || !walk(x, y + dy, closed)))) continue;
                result.set(k, result.get(key(x, y)) + 1);
                queue.push([nx, ny]);
            }
        }
        return result;
    }
    const spawn = [snapshot.player_spawn.x, snapshot.player_spawn.y];
    const all = distances(spawn);
    const approach = p => cardinal.map(([dx,dy]) => [p.position.x+dx,p.position.y+dy])
        .filter(([x,y]) => walk(x,y));
    const cost = (d,p) => {
        const value = Math.min(...approach(p).map(t => d.get(key(...t)) ?? Infinity));
        return Number.isFinite(value) ? value : null;
    };
    const byID = id => {
        const p = snapshot.placements.find(p => p.id === id);
        if (!p) throw new Error("Missing expected River Crossing placement: " + id);
        return p;
    };
    const points = snapshot.placements.map(p => ({
        id:p.id, kind:p.kind, x:p.position.x, y:p.position.y,
        cardinalApproaches:approach(p).length, spawnSteps:cost(all,p)
    }));
    const mossling = byID("monster.passive_development.001");
    const ax = mossling.position.x, ay = mossling.position.y;
    const near = (x,y,r) => Math.abs(x-ax)<=r && Math.abs(y-ay)<=r;
    // Mirrors the current private-placement search. Occupancy is static except
    // for the shared Mossling, conservatively tested across its whole square
    // wander envelope; the anchor itself is always reserved.
    function place(owner, shared) {
        if (!walk(...owner) || !walk(ax,ay)) return null;
        const queue = [[...owner,0]], seen = new Set([key(...owner)]);
        for (let i=0;i<queue.length;i++) {
            const [x,y,steps]=queue[i];
            if (steps>=2 && (x!==ax || y!==ay) && near(x,y,3) &&
                Math.abs(x-owner[0])+Math.abs(y-owner[1])>=2 &&
                !occupied.has(key(x,y)) && key(x,y)!==shared &&
                !snapshot.buildings.some(b=>inside(x,y,b))) return steps;
            if (steps===12) continue;
            for (const [dx,dy] of cardinal) {
                const nx=x+dx,ny=y+dy,k=key(nx,ny);
                if (walk(nx,ny) && !seen.has(k)) { seen.add(k);queue.push([nx,ny,steps+1]); }
            }
        }
        return null;
    }
    const owners=[], wander=[];
    const radius=mossling.spawn.wander_radius;
    if (!Number.isInteger(radius)||radius<0||radius>6) throw new Error("Unsupported wander envelope");
    for(let y=ay-6;y<=ay+6;y++)for(let x=ax-6;x<=ax+6;x++)
        if(walk(x,y)) owners.push([x,y]);
    for(let y=ay-radius;y<=ay+radius;y++)for(let x=ax-radius;x<=ax+radius;x++)
        if(walk(x,y)) wander.push(key(x,y));
    const failures=[], placementSteps={};
    let scenarios=0;
    for(const owner of owners)for(const shared of wander){
        if(key(...owner)===shared)continue;
        scenarios++;
        const steps=place(owner,shared);
        if(steps===null) failures.push({owner,shared:[shared%width,Math.floor(shared/width)]});
        else placementSteps[steps]=(placementSteps[steps]??0)+1;
    }
    // River column 49 is an explicit design probe, not generic river detection.
    const crossings=[];
    for(let y=0;y<height;y++)if(walk(49,y))crossings.push(y);
    const north=new Set(crossings.filter(y=>y<45).map(y=>key(49,y)));
    const south=new Set(crossings.filter(y=>y>=45).map(y=>key(49,y)));
    const northClosed=distances(spawn,north),southClosed=distances(spawn,south);
    const bothClosed=distances(spawn,new Set([...north,...south]));
    const routes=["npc.development_guide.001","station.bank.001","station.furnace.001",
        "station.crafting_table.001","monster.passive_development.001","monster.aggressive_development.001"]
        .map(id=>({id,open:cost(all,byID(id)),northClosed:cost(northClosed,byID(id)),
            southClosed:cost(southClosed,byID(id)),bothClosed:cost(bothClosed,byID(id))}));
    // Conservative design screen: keep every tile in a hostile home leash
    // envelope out of the route, even if initial detection would not occur.
    // Pinned catalogue: NpcDefinitionDatabase.cpp; Manhattan: Distance.h.
    // This is not an AI simulation and does not account for transient occupancy.
    const leashByDefinition = new Map([
        ["npc.aggressive_development_monster",7],
        ["npc.durable_development_monster",6],
        ["npc.elite_development_monster",8],
        ["npc.passive_development_monster",0]
    ]);
    const danger = new Set();
    for (const p of snapshot.placements.filter(p => p.kind === "monster_spawn")) {
        const leash = leashByDefinition.get(p.definition_id);
        const {x,y} = p.position;
        if (leash === undefined || !Number.isInteger(x) || !Number.isInteger(y) ||
            x < 0 || x >= width || y < 0 || y >= height)
            throw new Error("Unknown or invalid monster for leash audit: " + p.id);
        if (!leash) continue;
        for (let dy=-leash;dy<=leash;dy++) for (let dx=-leash;dx<=leash;dx++) {
            const tx=x+dx,ty=y+dy;
            if (Math.abs(dx)+Math.abs(dy)<=leash && tx>=0 && tx<width && ty>=0 && ty<height)
                danger.add(key(tx,ty));
        }
    }
    const servicePoints = snapshot.placements.filter(p =>
        ["resource","station","npc_spawn"].includes(p.kind));
    // #51's proposed B/C/F viewing positions, not the decoration tiles.
    // Exact walk-to destinations (not cardinal interaction approaches).
    const clueViews = [
        {id:"B", x:42, y:40},
        {id:"C", x:47, y:63},
        {id:"F", x:82, y:71}
    ];
    // Independent local workshop legs, not a continuous route from spawn.
    const furnace = byID("station.furnace.001");
    const workshopTargets = [
        ...snapshot.placements.filter(p => p.kind === "resource" &&
            ["resource.copper_rock","resource.tin_rock","resource.coal_rock","resource.iron_rock"].includes(p.definition_id)),
        byID("station.crafting_table.001")
    ];
    function riskyShortestPaths(ordinary, crossingClosure) {
        // BFS insertion order is nondecreasing distance. A tile has a risky
        // shortest path if any legal shortest predecessor already has one, or
        // the edge enters the envelope (including diagonal corner clearance).
        // This enumerates possibilities, not the engine's tie-breaking choice.
        const risky = new Set();
        for (const [k, steps] of ordinary) {
            const x = k % width, y = Math.floor(k / width);
            if (danger.has(k)) { risky.add(k); continue; }
            if (!steps) continue;
            for (const [dx,dy] of directions) {
                const px=x-dx, py=y-dy;
                if (!walk(px,py,crossingClosure) || ordinary.get(key(px,py)) !== steps-1)
                    continue;
                if (dx && dy && (!walk(px+dx,py,crossingClosure) ||
                    !walk(px,py+dy,crossingClosure))) continue;
                if (risky.has(key(px,py)) || (dx && dy &&
                    (danger.has(key(px+dx,py)) || danger.has(key(px,py+dy))))) {
                    risky.add(k);
                    break;
                }
            }
        }
        return risky;
    }
    function safetyScenario(name, crossingClosure, ordinary) {
        const closed = new Set([...danger,...crossingClosure]);
        const spawnSafe = walk(...spawn,closed);
        const safe = spawnSafe ? distances(spawn,closed) : new Map();
        const risky = riskyShortestPaths(ordinary, crossingClosure);
        const targets = servicePoints.map(p => {
            const ordinarySteps = cost(ordinary,p), safeSteps = cost(safe,p);
            const shortestRisk = ordinarySteps===null ? "unreachable" :
                safeSteps!==ordinarySteps ? "none-safe" :
                approach(p).some(t => ordinary.get(key(...t))===ordinarySteps &&
                    risky.has(key(...t))) ? "mixed" : "all-safe";
            // Retain each legal interaction tile: a reachable minimum does not
            // establish that the live controller selects a screened approach.
            const approaches = approach(p).map(([x,y]) => {
                const k = key(x,y);
                const ordinarySteps = ordinary.get(k) ?? null;
                const safeSteps = safe.get(k) ?? null;
                // Equal distances establish a safe alternative, not that every
                // shortest path to this particular approach avoids the leash.
                const shortestRisk = ordinarySteps===null ? "unreachable" :
                    safeSteps!==ordinarySteps ? "none-safe" :
                    risky.has(k) ? "mixed" : "all-safe";
                return {x,y,ordinarySteps,safeSteps,shortestRisk};
            });
            return {id:p.id, ordinarySteps,safeSteps,shortestRisk,
                detourSteps:ordinarySteps===null || safeSteps===null ? null : safeSteps-ordinarySteps,
                approaches};
        });
        const views = clueViews.map(({id,x,y}) => {
            const k=key(x,y);
            const ordinarySteps=ordinary.get(k) ?? null, safeSteps=safe.get(k) ?? null;
            const shortestRisk=ordinarySteps===null ? "unreachable" :
                safeSteps!==ordinarySteps ? "none-safe" : risky.has(k) ? "mixed" : "all-safe";
            return {id,x,y,ordinarySteps,safeSteps,shortestRisk,
                detourSteps:ordinarySteps===null || safeSteps===null ? null : safeSteps-ordinarySteps};
        });
        const workshopOrdinary = distancesFrom(approach(furnace), crossingClosure);
        const workshopSafe = distancesFrom(approach(furnace), closed);
        const workshopRisky = riskyShortestPaths(workshopOrdinary, crossingClosure);
        // The static graph is undirected, so ore-to-furnace and the reverse
        // have the same minimum. Independent minima cannot be summed into
        // actual travel time or prove safe arrival from the player spawn.
        const workshopLegs = workshopTargets.map(p => {
            const ordinarySteps = cost(workshopOrdinary,p), safeSteps = cost(workshopSafe,p);
            const shortestRisk = ordinarySteps===null ? "unreachable" :
                safeSteps!==ordinarySteps ? "none-safe" :
                approach(p).some(t => workshopOrdinary.get(key(...t))===ordinarySteps &&
                    workshopRisky.has(key(...t))) ? "mixed" : "all-safe";
            return {id:p.id, ordinarySteps, safeSteps, shortestRisk,
                detourSteps:ordinarySteps===null || safeSteps===null ? null : safeSteps-ordinarySteps};
        });
        // Optional #51 observation stops on illustrative service-to-service legs.
        // The exact view is a shared intermediate vertex: the two screened
        // minima can be added without assuming incompatible approach tiles.
        // Local bounds only, not actual player itinerary or a canon decision.
        const clueLegs = [
            ["B","station.bank.001","npc.nessa_thorne.001"],
            ["C","npc.nessa_thorne.001","station.furnace.001"],
            ["F","resource.copper_rock.001","station.furnace.001"]
        ].map(([id,from,to]) => {
            const source = snapshot.placements.find(p=>p.id===from);
            const destination = snapshot.placements.find(p=>p.id===to);
            if (!source || !destination)
                return {id,from,to,directSteps:null,viaSteps:null,extraSteps:null,
                    withoutViewSteps:null,shortestVisit:"unreachable"};
            const {x,y} = clueViews.find(p=>p.id===id);
            const origin = distancesFrom(approach(source), closed);
            const directSteps = cost(origin,destination);
            const first = origin.get(key(x,y));
            const second = cost(distancesFrom([[x,y]],closed),destination);
            const viaSteps = first===undefined || second===null ? null : first+second;
            // Avoid entering the view vertex, not walking diagonally past it.
            // Corner clearance is unchanged: this is a visit, not an obstacle.
            const withoutViewSteps = cost(distancesFrom(approach(source), closed, key(x,y)),destination);
            const shortestVisit = directSteps===null ? "unreachable" :
                viaSteps!==directSteps ? "none" : withoutViewSteps===directSteps ? "some" : "all";
            return {id,from,to,directSteps,viaSteps,
                extraSteps:directSteps===null || viaSteps===null ? null : viaSteps-directSteps,
                withoutViewSteps,shortestVisit};
        });
        // The bank is the recovery/storage destination, not the player spawn.
        // Reverse multi-source BFS is valid because every legal movement edge
        // is symmetric, including diagonal clearance. Keep all originating
        // service approaches, including longer and unsafe ones.
        const bank = byID("station.bank.001");
        const bankOrdinary = distancesFrom(approach(bank), crossingClosure);
        const bankSafe = distancesFrom(approach(bank), closed);
        const bankRisky = riskyShortestPaths(bankOrdinary, crossingClosure);
        const bankReturn = servicePoints.filter(p => p.id !== bank.id).map(p => ({
            id:p.id,
            approaches:approach(p).map(([x,y]) => {
                const k=key(x,y);
                const ordinarySteps=bankOrdinary.get(k) ?? null;
                const safeSteps=bankSafe.get(k) ?? null;
                const shortestRisk=ordinarySteps===null ? "unreachable" :
                    safeSteps!==ordinarySteps ? "none-safe" : bankRisky.has(k) ? "mixed" : "all-safe";
                return {x,y,ordinarySteps,safeSteps,shortestRisk};
            })
        }));
        // A visit must arrive and depart from the same interaction tile.
        // Independent minima can select incompatible approach coordinates.
        const serviceBankVisits = bankReturn.map(p => {
            const outbound = targets.find(t => t.id === p.id);
            const approaches = p.approaches.map(back => {
                const there = outbound.approaches.find(a => a.x === back.x && a.y === back.y);
                const total = field => there[field] === null || back[field] === null ?
                    null : there[field] + back[field];
                return {x:back.x,y:back.y,ordinarySteps:total("ordinarySteps"),
                    safeSteps:total("safeSteps")};
            });
            const minimum = (items, field) => {
                const values = items.map(a => a[field]).filter(n => n !== null);
                return values.length ? Math.min(...values) : null;
            };
            const independent = field => {
                const a = outbound[field], b = minimum(p.approaches,field);
                return a === null || b === null ? null : a + b;
            };
            const ordinarySteps = minimum(approaches,"ordinarySteps");
            const safeSteps = minimum(approaches,"safeSteps");
            const ordinaryIndependent = independent("ordinarySteps");
            const safeIndependent = independent("safeSteps");
            return {id:p.id,ordinarySteps,safeSteps,ordinaryIndependent,safeIndependent,
                ordinaryGap:ordinarySteps===null || ordinaryIndependent===null ? null : ordinarySteps-ordinaryIndependent,
                safeGap:safeSteps===null || safeIndependent===null ? null : safeSteps-safeIndependent,
                approaches};
        });
        return {name,spawnSafe,reachable:targets.filter(p=>p.safeSteps!==null).length,targets,
            clueViews:views,workshopLegs,clueLegs,bankReturn,serviceBankVisits};
    }
    const safeRoutes = {
        excludedTiles:danger.size,
        scenarios:[
            safetyScenario("open",new Set(),all),
            safetyScenario("northClosed",north,northClosed),
            safetyScenario("southClosed",south,southClosed),
            safetyScenario("bothClosed",new Set([...north,...south]),bothClosed)
        ]
    };
    // Optimistic one-way movement bound between any cardinal interaction
    // tiles. Do not sum a real journey from independent minima without
    // accounting for actions, occupancy, actual approach selection and RNG.
    const between = (from, to) => {
        const values = approach(from).map(start => cost(distances(start), to))
            .filter(value => value !== null);
        return values.length ? Math.min(...values) : null;
    };
    // #52: separate repeated ore-sale travel from gathering and boss combat.
    // Mara is the only actual shop. Brann is a location-only counterfactual,
    // not a claim that he trades or that another shop is approved.
    const fundingContacts = [
        {id:"npc.development_guide.001", actualShop:true},
        {id:"npc.brann_deepwell.001", actualShop:false}
    ];
    const fundingTravel = fundingContacts.map(contact => {
        const target = byID(contact.id);
        const copper = snapshot.placements.filter(p => p.definition_id === "resource.copper_rock")
            .map(p => ({id:p.id, oneWaySteps:between(target,p)}));
        if (!copper.length) throw new Error("Missing copper funding resource");
        const reachable = copper.map(p => p.oneWaySteps).filter(v => v !== null);
        const best = reachable.length ? Math.min(...reachable) : null;
        return {...contact, copper, minimumRoundTripSteps:best === null ? null : 2 * best};
    });
    let walkable=0;
    for(let y=0;y<height;y++)for(let x=0;x<width;x++)if(walk(x,y))walkable++;
    return {walkable,reachable:all.size,points,crossingRows:crossings,routes,fundingTravel,safeRoutes,
        practice:{anchor:[ax,ay],ownerTiles:owners.length,wanderTiles:wander.length,
            scenarios,failures,placementSteps}};
}

module.exports = { auditRiverCrossing };
if (require.main === module) {
    if (process.argv.length !== 3) {
        console.error("Usage: node tools/audit_river_crossing_geography.js <world.json>");
        process.exitCode = 2;
    } else {
        try {
            const fs = require("node:fs");
            const snapshot = JSON.parse(fs.readFileSync(process.argv[2], "utf8"));
            console.log(JSON.stringify(auditRiverCrossing(snapshot), null, 2));
        } catch (error) {
            console.error(error.message);
            process.exitCode = 1;
        }
    }
}
