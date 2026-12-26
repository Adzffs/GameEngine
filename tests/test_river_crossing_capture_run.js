"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const crypto = require("node:crypto");
const {run} = require("../tools/run_river_crossing_captures.js");
const sha = p=>crypto.createHash("sha256").update(fs.readFileSync(p)).digest("hex");
// Synthetic header/footer, deliberately NOT a real decoded image.
const png = Buffer.from("89504e470d0a1a0a0000000d4948445200000500000002d00806000000000000000000000049454e44ae426082","hex");
function fixture(test) {
  const cwd=fs.mkdtempSync(path.join(os.tmpdir(),"embervale-capture-"));
  try {
    const worlds=path.join(cwd,"content","worlds");fs.mkdirSync(worlds,{recursive:true});
    const base=path.join(worlds,"river-crossing.blockout.json"),draft=path.join(worlds,"river-crossing.landmark-draft.json");
    const exe=path.join(cwd,"fake-renderer"),output=path.join(cwd,"captures");
    fs.writeFileSync(base,"base");fs.writeFileSync(draft,"draft");fs.writeFileSync(exe,"fake");
    const commands=Array.from({length:12},(_,i)=>["baseline","draft"].map(variant=>({scene:"scene-"+i,variant,
      argv:[exe,variant==="baseline"?base:draft,path.join(output,"scene-"+i+"-"+variant+".png")]}))).flat();
    const plan={status:"planned-not-rendered",cwd,output,baseline_sha256:sha(base),draft_sha256:sha(draft),commands};
    const emit=(_,args,options)=>{assert.equal(options.shell,false);assert.equal(options.cwd,cwd);fs.writeFileSync(args[1],png);return {status:0};};
    test(plan,emit,{base,draft,exe,output});
  } finally {fs.rmSync(cwd,{recursive:true,force:true});}
}
fixture((p,emit)=>{const r=run(p,emit);assert.equal(r.status,"captures-collected-not-visually-accepted");assert.equal(r.captures.length,24);assert.equal(r.captures[0].sha256,sha(p.commands[0].argv[2]));});
fixture((p,emit)=>{fs.mkdirSync(p.output);assert.throws(()=>run(p,emit),/EEXIST/);});
fixture((p,emit)=>{fs.writeFileSync(p.commands[0].argv[1],"changed");assert.throws(()=>run(p,emit),/inputs changed/);assert(!fs.existsSync(p.output));});
fixture((p,emit)=>{p.commands[1].argv[2]=p.commands[0].argv[2];assert.throws(()=>run(p,emit),/Unexpected capture command/);});
fixture((p)=>{assert.throws(()=>run(p,()=>({status:1})),/Capture failed/);});
fixture((p)=>{assert.throws(()=>run(p,()=>({status:null,error:Error("timeout")})),/timeout/);});
fixture((p)=>{assert.throws(()=>run(p,()=>({status:0})),/ENOENT/);});
fixture((p)=>{assert.throws(()=>run(p,(_,a)=>{fs.writeFileSync(a[1],"not PNG");return {status:0};}),/Invalid capture/);});
fixture((p)=>{assert.throws(()=>run(p,(_,a)=>{const b=Buffer.from(png);b.writeUInt32BE(1,16);fs.writeFileSync(a[1],b);return {status:0};}),/dimensions/);});
fixture((p,emit)=>{assert.throws(()=>run(p,(...a)=>{const r=emit(...a);fs.writeFileSync(p.commands[0].argv[1],"changed");return r;}),/inputs changed/);});
fixture((p,emit)=>{assert.throws(()=>run(p,(...a)=>{const r=emit(...a);fs.writeFileSync(path.join(p.output,"extra"),"unexpected");return r;}),/unexpected entries/);});
fixture((p,emit)=>{let n=0;assert.throws(()=>run(p,(...a)=>{const r=emit(...a);if(++n===24)fs.writeFileSync(p.commands[0].argv[2],"changed");return r;}),/Invalid capture/);});
console.log("12 capture-run checks passed (synthetic renderer outputs)");
