// Paired real-renderer capture recipe for the River Crossing landmark experiment.
// Run from any directory. No files are written; redirect stdout to retain a plan.
"use strict";

function plan(before, after) {
  const scenes = [
    ["arrival",5,28,"1"], ["bank",33,29,"1"], ["north-crossing",51,30,"1"],
    ["south-crossing",51,63,"1"], ["workshop-yard",69,51,"1"],
    ["woodland",23,59,"1"], ["mossling-clearing",27,65,"1"], ["quarry",87,57,"1"],
    ["bank-detail",33,29,"1.5"], ["workshop-interior",69,47,"1.5"],
    ["woodland-depleted",23,59,"1","--deplete-trees"], ["quarry-depleted",87,57,"1","--deplete-rocks"]
  ];
  if (before.region_id !== after.region_id || before.schema_version !== 4 || after.schema_version !== 4 ||
      before.size.width !== 100 || before.size.height !== 100 ||
      after.size.width !== 100 || after.size.height !== 100)
    throw Error("Expected matching schema-4 River Crossing snapshots (100 x 100)");
  // These are intentionally terrain-only comparisons, not a general world validator.
  const nonTerrain = w => {
    const {terrain,revision,...rest} = w;
    return JSON.stringify(rest);
  };
  if (nonTerrain(before) !== nonTerrain(after))
    throw Error("Placement, building or other non-terrain data differs; review fixtures again");
  for (const world of [before,after]) {
    const rows=world.terrain.rows;
    if (!Array.isArray(rows) || rows.length!==100 ||
        rows.some(row=>typeof row!=="string" || !/^[GDSW]{100}$/.test(row)))
      throw Error("Malformed terrain rows");
    for (const [name,x,y] of scenes) {
      if (rows[y][x]==="W" || world.placements.some(p=>p.kind==="resource"||p.kind==="station" ?
            p.position.x===x && p.position.y===y : false) ||
          world.buildings.some(b=>x>=b.x&&x<b.x+b.width&&y>=b.y&&y<b.y+b.height&&
            (x===b.x||x===b.x+b.width-1||y===b.y||y===b.y+b.height-1)&&
            !(x===b.x+b.door_offset&&y===b.y+b.height-1)))
        throw Error("Blocked focus: "+name);
    }
  }
  return scenes.flatMap(([scene,x,y,zoom,extra])=>["baseline","draft"].map(variant=>({
    scene,variant,filename:scene+"-"+variant+".png",
    args:["--focus",String(x),String(y),"--zoom",zoom,...(extra?[extra]:[])]
  })));
}

module.exports = { plan };

if (require.main === module) {
  const fs = require("node:fs");
  const path = require("node:path");
  const crypto = require("node:crypto");
  const root = path.resolve(__dirname, "..");
  const read = name => {
    const filename = path.join(root, "content", "worlds", name);
    const bytes = fs.readFileSync(filename);
    return { filename, sha256: crypto.createHash("sha256").update(bytes).digest("hex"),
      world: JSON.parse(bytes.toString("utf8")) };
  };
  if (process.argv.length !== 4) {
    console.error("Usage: node tools/plan_river_crossing_captures.js PREVIEW_EXE NEW_OUTPUT_DIRECTORY");
    process.exitCode = 2;
  } else {
    const executable = path.resolve(process.argv[2]);
    const output = path.resolve(process.argv[3]);
    if (fs.existsSync(output)) throw Error("Choose a new output directory");
    const baseline = read("river-crossing.blockout.json");
    const draft = read("river-crossing.landmark-draft.json");
    const commands = plan(baseline.world, draft.world).map(job => ({
      scene: job.scene, variant: job.variant,
      argv: [executable, job.variant === "baseline" ? baseline.filename : draft.filename,
        path.join(output, job.filename), ...job.args]
    }));
    console.log(JSON.stringify({ status: "planned-not-rendered", cwd: root, output,
      baseline_sha256: baseline.sha256, draft_sha256: draft.sha256, commands }, null, 2));
  }
}
