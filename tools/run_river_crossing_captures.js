"use strict";
const fs = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");
const {spawnSync} = require("node:child_process");

const hash = bytes => crypto.createHash("sha256").update(bytes).digest("hex");
const hashFile = filename => hash(fs.readFileSync(filename));

// Structural screen only: this is not a PNG decoder or visual acceptance.
function inspectPng(filename) {
  const stat = fs.lstatSync(filename);
  if (!stat.isFile() || stat.size < 45 || stat.size > 16 * 1024 * 1024)
    throw Error("Invalid capture file: " + filename);
  const bytes = fs.readFileSync(filename);
  if (!bytes.subarray(0,8).equals(Buffer.from("89504e470d0a1a0a","hex")) ||
      bytes.readUInt32BE(8) !== 13 || bytes.toString("ascii",12,16) !== "IHDR" ||
      bytes.readUInt32BE(16) !== 1280 || bytes.readUInt32BE(20) !== 720 ||
      !bytes.subarray(-12).equals(Buffer.from("0000000049454e44ae426082","hex")))
    throw Error("Unexpected PNG structure or dimensions: " + filename);
  return {bytes: bytes.length, sha256: hash(bytes)};
}

// Only the locally generated plan is executed by the CLI, never a saved plan.
function run(plan, execute = spawnSync) {
  if (plan.status !== "planned-not-rendered" || plan.commands.length !== 24)
    throw Error("Expected the 24-job River Crossing capture plan");
  const executable = plan.commands[0].argv[0];
  const inputs = ["river-crossing.blockout.json", "river-crossing.landmark-draft.json"]
    .map(name => path.join(plan.cwd,"content","worlds",name));
  const hashes = [plan.baseline_sha256,plan.draft_sha256];
  const executableSha256 = hashFile(executable);
  const checkInputs = () => {
    if (hashFile(executable) !== executableSha256 || inputs.some((p,i)=>hashFile(p)!==hashes[i]))
      throw Error("Renderer or map inputs changed during capture");
  };
  const filenames = new Set();
  for (const {scene,variant,argv} of plan.commands) {
    if (!/^[a-z0-9-]+$/.test(scene) || !["baseline","draft"].includes(variant) ||
        argv[0] !== executable || argv[1] !== inputs[variant === "baseline" ? 0 : 1] ||
        argv[2] !== path.join(plan.output,scene+"-"+variant+".png") || filenames.has(argv[2]))
      throw Error("Unexpected capture command");
    filenames.add(argv[2]);
  }
  checkInputs();
  fs.mkdirSync(plan.output); // Exclusive creation; partial failures are retained for inspection.
  const captures = [];
  for (const {scene,variant,argv} of plan.commands) {
    const result = execute(executable,argv.slice(1),{cwd:plan.cwd,timeout:120000,maxBuffer:1024*1024,encoding:"utf8",shell:false});
    if (result.error || result.status !== 0)
      throw Error("Capture failed: "+scene+"/"+variant+" ("+(result.error?.message || result.status)+")");
    captures.push({scene,variant,file:path.basename(argv[2]),...inspectPng(argv[2])});
  }
  checkInputs();
  if (fs.readdirSync(plan.output).length !== filenames.size || captures.some(c=>inspectPng(path.join(plan.output,c.file)).sha256!==c.sha256))
    throw Error("Capture directory changed or contains unexpected entries");
  return {status:"captures-collected-not-visually-accepted",width:1280,height:720,
    executable_sha256:executableSha256,baseline_sha256:hashes[0],draft_sha256:hashes[1],captures};
}

module.exports = {run,inspectPng};
if (require.main === module) {
  try {
    if (process.argv.length !== 4) throw Error("Usage: node tools/run_river_crossing_captures.js PREVIEW_EXE NEW_OUTPUT_DIRECTORY");
    const result = spawnSync(process.execPath,[path.join(__dirname,"plan_river_crossing_captures.js"),...process.argv.slice(2)],
      {encoding:"utf8",timeout:30000,maxBuffer:1024*1024,shell:false});
    if (result.error || result.status !== 0) throw Error("Capture planning failed: "+(result.error?.message || result.stderr));
    console.log(JSON.stringify(run(JSON.parse(result.stdout)),null,2));
  } catch (error) { console.error(error.message); process.exitCode=1; }
}
