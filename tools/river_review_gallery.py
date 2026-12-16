"""Build a portable, offline comparison of the December district renders."""
import argparse
from base64 import b64encode
from hashlib import sha256
from html import escape
import json
from pathlib import Path

REVIEW = Path(__file__).resolve().parents[1] / "docs/embervale/06-development/visual-review-2026-12-16"
VIEWS = [
    ("bank", "Bank square", "Look for the sign above the blue flags. The desk is inside. Elia stays by the road."),
    ("counter", "Countinghouse", "At 1.5× zoom the teller and the desk share one target. Walk straight north through the door."),
    ("ledger", "Bank window", "Choose a quantity and select a bag item to deposit it. The empty vault explains the next step."),
    ("arrival", "Arrival", "Follow the road to Mara. The compact objective leaves room around the character."),
    ("interior", "Town hall", "The hall uses deep red cloth. The countinghouse uses blue. Test roof transitions in motion."),
    ("forge", "Forge", "Follow the bends west and south of the forge. The two path edges now meet without leaving triangles in the grass."),
    ("river", "North bridge", "Reeds break up the edge. The right angles of the river still need work."),
    ("forest", "Woodland", "Compare tree detail, grass and path edges at normal zoom."),
    ("watch", "Watch post", "Compare Sera with the player. A distinct work outfit would make her easier to recognise."),
    ("quarry", "Quarry", "Compare the continuous cut through the rock with the old patches of stone."),
    ("chop", "Woodcutting", "Check the tool, hand, trunk and progress display together."),
    ("mine", "Mining", "The character and action bar need to stay readable against pale rock."),
    ("ashfang", "Ashfang", "Compare frame 33. The compact target display leaves more space for combat."),
    ("warden", "Warden", "The arena stays geometric. The approach needs a stronger warning before the first hit."),
    ("guide", "Guide", "H opens the longer instructions. Secondary lines still need a larger type option."),
    ("skills", "Skills", "The six tabs share fittings and a bright selection state."),
    ("quest", "Quest log", "All six entries are visible. Test longer reward and completion strings in play."),
    ("bag", "Inventory", "The starter axe and pickaxe have distinct silhouettes."),
    ("gear", "Equipment", "Check the preparation column, three combat styles and training line."),
    ("book", "Recipe book", "The frame now matches the other tabs. Dense ingredient lines need a separate pass."),
    ("settings", "Settings", "Check the help and audio controls. Text scaling is still on the roadmap."),
]

PAGE = """<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Embervale · River Crossing field notes</title>
<style>
*{box-sizing:border-box}body{margin:auto;padding:clamp(14px,2.2vw,40px);max-width:1440px;background:#101d20;color:#ffefd0;font:16px/1.5 system-ui}
header,.controls,nav{display:flex;align-items:center;flex-wrap:wrap;gap:10px}
header{justify-content:space-between}small{font:bold 12px system-ui;letter-spacing:.14em;color:#a8e5cc}
h1{margin:4px 0;font:normal clamp(24px,3vw,42px) Georgia,serif}
select,button{color:inherit;background:#22373a;font:inherit;border:1px solid #567876;border-radius:6px;padding:.45em .75em}
button,select,input{cursor:pointer}button:hover,button[aria-pressed=true]{color:#17282b;background:#ffcf80;border-color:#ffcf80}
:focus-visible{outline:3px solid #a8e5cc;outline-offset:3px}
#screen{position:relative;aspect-ratio:16/9;background:#17282b;overflow:hidden;border:1px solid #906943;margin:16px 0}
img{position:absolute;width:100%;inset:0;image-rendering:pixelated}#line{position:absolute;inset:0 auto 0 50%;width:2px;background:#fff1c6;box-shadow:0 0 5px #000}
input{accent-color:#ffcf80;flex:1;min-width:120px}p{color:#a8e5cc;margin:8px 0}footer{margin-top:20px;border-top:1px solid #395057;padding-top:12px;font-size:14px;color:#bdc9be}
[hidden]{display:none!important}
</style>
<header><div><small>EMBERVALE &nbsp; / &nbsp; 16 DEC 2026</small><h1>River Crossing</h1></div>
<nav aria-label="Views"><button id="prev" aria-label="Previous view">←</button>
<select id="scene" aria-label="Choose a view">OPTIONS</select><button id="next" aria-label="Next view">→</button></nav></header>
<p id="note" aria-live="polite"></p>
<div id="screen"><img id="old" alt=""><img id="now" alt=""><div id="line" hidden></div></div>
<div class="controls" id="compare"><button id="before">Before</button><button id="split">Compare</button>
<input id="slider" aria-label="Percentage of the earlier image on the left" type="range" value="50">
<button id="after">After</button></div>
<small id="extra" hidden>NEW VIEW · CURRENT BUILD ONLY</small>
<footer>1280 × 720 in-game renders · 12 matched views and 9 additional checks. Compare puts the earlier build on the left. Use the slider to move the seam. All images are included in this file.</footer>
<script>
const views=DATA;
const get=id=>document.getElementById(id);
const scene=get('scene'), slider=get('slider');
let preferred=100;
function reveal(value){
  const n=Number(value);
  slider.value=n;
  get('now').style.clipPath='inset(0 0 0 '+n+'%)';
  get('line').style.left=n+'%';
  get('line').hidden=n===0 || n===100;
  for(const [id,on] of [['before',n===100],['after',n===0],['split',n>0 && n<100]])
    get(id).setAttribute('aria-pressed', String(on));
}
function choose(i){
  scene.selectedIndex=(i+views.length)%views.length;
  const [title,caption,old,current]=views[scene.selectedIndex];
  get('note').textContent=caption;
  get('old').hidden=!old;
  if(old){get('old').src=old;get('old').alt=title+' before';}
  get('now').src=current;
  get('now').alt=title+' after';
  get('compare').hidden=!old;
  get('extra').hidden=!!old;
  reveal(old ? 100-preferred : 0);
}
function adjust(value){preferred=100-value;reveal(value);}
scene.onchange=()=>choose(scene.selectedIndex);
get('prev').onclick=()=>choose(scene.selectedIndex-1);
get('next').onclick=()=>choose(scene.selectedIndex+1);
slider.oninput=()=>adjust(Number(slider.value));
get('before').onclick=()=>adjust(100);
get('after').onclick=()=>adjust(0);
get('split').onclick=()=>adjust(50);
choose(0);
</script></html>"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    manifest = json.loads((REVIEW / "after/verification.json").read_text(encoding="utf-8"))
    images = manifest["png_sha256"]
    if len(VIEWS) != len(images) or {row[0] for row in VIEWS} != images.keys():
        raise ValueError("Review scene list does not match the renders")

    def uri(data):
        return "data:image/png;base64," + b64encode(data).decode("ascii")

    rows = []
    options = []
    for i, (name, title, caption) in enumerate(VIEWS, 1):
        before = REVIEW / f"before/{name}.png"
        after = (REVIEW / f"after/{name}.png").read_bytes()
        if sha256(after).hexdigest() != images[name]:
            raise ValueError(f"Unverified image {name}")
        rows.append([title, caption, uri(before.read_bytes()) if before.exists() else None, uri(after)])
        options.append(f"<option>{i:02} · {escape(title)}</option>")
    if sum(bool(r[2]) for r in rows) != 12:
        raise ValueError("Expected twelve reference views")
    page = PAGE.replace("OPTIONS", "".join(options)).replace("DATA", json.dumps(rows))
    with args.output.open("x", encoding="utf-8") as out:
        out.write(page)


if __name__ == "__main__":
    main()
