"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {plan} = require("../tools/plan_river_crossing_captures.js");
const read = name => JSON.parse(fs.readFileSync(path.join(__dirname,"../content/worlds",name),"utf8"));
const base = read("river-crossing.blockout.json"), draft = read("river-crossing.landmark-draft.json");
const jobs = plan(base,draft);
assert.equal(jobs.length,24);
assert.equal(new Set(jobs.map(j=>j.filename)).size,24);
assert(jobs.every((j,i)=>JSON.stringify(j.args)===JSON.stringify(jobs[i^1].args)));
assert.equal(jobs.filter(j=>j.args.includes("--deplete-trees")).length,2);
assert.equal(jobs.filter(j=>j.args.includes("--deplete-rocks")).length,2);
assert.equal(jobs.filter(j=>j.args.includes("1.5")).length,4);
for (const variant of ["water","resource","wall","placement","bad rows","size"]) {
  const changed = JSON.parse(JSON.stringify(draft));
  let before=base;
  if(variant==="water")changed.terrain.rows[30]=changed.terrain.rows[30].slice(0,51)+"W"+changed.terrain.rows[30].slice(52);
  if(variant==="resource"){const p=changed.placements.find(p=>p.kind==="resource");p.position.x=23;p.position.y=59;before=changed;}
  if(variant==="wall"){changed.buildings[0].y=47;before=changed;}
  if(variant==="placement")changed.placements[0].position.x--;
  if(variant==="bad rows")changed.terrain.rows[0]="G";
  if(variant==="size")changed.size.width=99;
  assert.throws(()=>plan(before,changed),variant);
}
console.log("12 capture-plan checks passed");
