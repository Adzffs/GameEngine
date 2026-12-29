// Audit the archived C1 experiment without a native build or external dependencies.
// From repository root: node tools/analyze_mossling_runs.js [CSV path] [--self-test]
"use strict";
const fs = require("node:fs");
const path = require("node:path");

function analyzeCsv(csv) {
    // Deliberately restricted to the archived 600-run experiment. A new
    // experiment (e.g. another style) must use a separately versioned schema.
    const header = "target_hp,min_on_success,seed,route,first_log_tick,logs,copper,sword_tick,first_attack_tick,kill_tick,elapsed_ticks,first_damage_delay_ticks,attacks,misses,accurate_zero,longest_zero_streak,damage_dealt,damage_taken,player_hp_after,bank_close_tick";
    const lines = csv.replace(/\r\n/g, "\n").replace(/\n$/, "").split("\n");
    const require = (ok, message) => { if (!ok) throw new Error(message); };
    require(lines.shift() === header, "Unexpected CSV schema");
    const columns = header.split(",");
    const rows = new Map();
    const routes = ["short", "prepared"];
    const variants = [20, 10, 5].flatMap(hp => [0, 1].map(min => [hp, min]));
    const key = (hp, min, route, seed) => [hp, min, route, seed].join(":");
    for (let i = 0; i < lines.length; i++) {
        const cells = lines[i].split(",");
        const check = (ok, message) => require(ok, `Line ${i + 2}: ${message}`);
        check(cells.length === columns.length, "Incorrect column count");
        const row = Object.fromEntries(columns.map((column, j) => {
            if (column === "route") return [column, cells[j]];
            check(/^(0|[1-9][0-9]*)$/.test(cells[j]) && Number.isSafeInteger(Number(cells[j])), `Invalid integer in ${column}`);
            return [column, Number(cells[j])];
        }));
        const r = row;
        check([20, 10, 5].includes(r.target_hp) && [0, 1].includes(r.min_on_success), "Unexpected variant");
        check(routes.includes(r.route) && r.seed >= 1337 && r.seed <= 1386, "Unexpected route or seed");
        check(r.first_log_tick <= r.sword_tick && r.sword_tick <= r.first_attack_tick &&
              r.first_attack_tick < r.kill_tick && r.kill_tick <= r.bank_close_tick &&
              r.kill_tick - r.first_attack_tick === r.elapsed_ticks, "Inconsistent tick order or duration");
        check(r.attacks > 0 && r.misses + r.accurate_zero < r.attacks &&
              r.longest_zero_streak <= r.misses + r.accurate_zero &&
              (r.longest_zero_streak === 0) === (r.misses + r.accurate_zero === 0) &&
              r.first_damage_delay_ticks <= r.elapsed_ticks, "Inconsistent attack counters");
        check(!r.min_on_success || r.accurate_zero === 0, "Minimum-one variant has accurate zero damage");
        check(r.damage_dealt === r.target_hp && r.player_hp_after > 0, "Incomplete kill or player death");
        check(r.logs === (r.route === "short" ? 1 : 10) && r.copper === (r.route === "short" ? 3 : 5), "Unexpected route materials");
        const k = key(r.target_hp, r.min_on_success, r.route, r.seed);
        check(!rows.has(k), `Duplicate run ${k}`);
        rows.set(k, r);
    }
    for (const [hp, min] of variants)
        for (const route of routes)
            for (let seed = 1337; seed <= 1386; seed++)
                require(rows.has(key(hp, min, route, seed)), `Missing run ${key(hp, min, route, seed)}`);
    const round = n => Math.round(n * 100) / 100;
    const sum = xs => xs.reduce((a, b) => a + b, 0);
    const median = xs => {
        const sorted = [...xs].sort((a,b) => a-b);
        const n = sorted.length;
        return (sorted[Math.floor((n-1)/2)] + sorted[Math.floor(n/2)]) / 2;
    };
    const p90 = xs => [...xs].sort((a,b) => a-b)[Math.ceil(xs.length * 0.9)-1];
    const select = (hp,min,route) => [...rows.values()].filter(r => r.target_hp === hp && r.min_on_success === min && (!route || r.route === route));
    const summarize = (hp,min,route) => {
        const rs = select(hp,min,route);
        const ticks = rs.map(r => r.elapsed_ticks);
        const savings = rs.map(r => rows.get(key(20,0,r.route,r.seed)).elapsed_ticks - r.elapsed_ticks);
        const attacks = sum(rs.map(r => r.attacks));
        const damage = sum(rs.map(r => r.damage_dealt));
        return {
            hp, minimumOne: Boolean(min), route: route || "both",
            runs: rs.length,
            medianSeconds: round(median(ticks) * 0.6),
            medianStartToBankSeconds: round(median(rs.map(r=>r.bank_close_tick)) * 0.6),
            p90StartToBankSeconds: round(p90(rs.map(r=>r.bank_close_tick)) * 0.6),
            maxDamageTaken: Math.max(...rs.map(r=>r.damage_taken)),
            p90Seconds: round(p90(ticks) * 0.6),
            medianPairedSavingSeconds: round(median(savings) * 0.6),
            pairedFaster: savings.filter(t => t > 0).length,
            pairedTied: savings.filter(t => t === 0).length,
            pairedSlower: savings.filter(t => t < 0).length,
            in20to40Seconds: ticks.filter(t => t*6 >= 200 && t*6 <= 400).length,
            zeroAttackPercent: round(100 * sum(rs.map(r=>r.misses+r.accurate_zero)) / attacks),
            unhurtRuns: rs.filter(r=>r.damage_taken===0).length,
            medianDamageTaken: median(rs.map(r=>r.damage_taken)),
            // Accurate only: current World awards 4 Attack XP per applied point.
            // These are inferred rates, not persisted XP or a repeat-kill simulation.
            inferredAttackXpPerKill: hp * 4,
            inferredPooledAttackXpPerFightMinute: round(damage*4*100/sum(ticks)),
            inferredPooledAttackXpPerStartToBankMinute: round(damage*4*100/sum(rs.map(r=>r.bank_close_tick))),
            pooledFightsPerFightMinute: round(rs.length*100/sum(ticks))
        };
    };
    // Match routes within each variant by the exact same combat seed.
    // Route bundles differ in gear, food, materials and quest progress; not a shield-only effect.
    const comparePreparation = (hp, min) => {
        const pairs = select(hp,min,"short").map(short => [short, rows.get(key(hp,min,"prepared",short.seed))]);
        const extraTicks = pairs.map(([s,p]) => p.bank_close_tick - s.bank_close_tick);
        const savedDamage = pairs.map(([s,p]) => s.damage_taken - p.damage_taken);
        return {
            hp, minimumOne: Boolean(min), pairs: pairs.length,
            medianPreparedExtraStartToBankSeconds: round(median(extraTicks) * 0.6),
            preparedFaster: extraTicks.filter(t=>t<0).length,
            preparedTied: extraTicks.filter(t=>t===0).length,
            preparedSlower: extraTicks.filter(t=>t>0).length,
            medianDamageSaved: median(savedDamage),
            preparedLessDamage: savedDamage.filter(d=>d>0).length,
            preparedSameDamage: savedDamage.filter(d=>d===0).length,
            preparedMoreDamage: savedDamage.filter(d=>d<0).length
        };
    };
    return {
        evidence: "Archived Accurate-style solo encounters, not live runtime tests",
        rows: rows.size,
        tickSeconds: 0.6,
        groups: variants.flatMap(([hp,min]) => [undefined,...routes].map(route=>summarize(hp,min,route))),
        preparationComparisons: variants.map(([hp,min])=>comparePreparation(hp,min))
    };
}

function selfTest(csv) {
    const out = analyzeCsv(csv);
    const both = (hp,min) => out.groups.find(g=>g.hp===hp&&g.minimumOne===min&&g.route==="both");
    const baseline=both(20,false), candidate=both(10,true);
    if(out.rows!==600 || baseline.medianSeconds!==127.2 || candidate.medianSeconds!==28.8 ||
       candidate.p90Seconds!==38.4 || candidate.in20to40Seconds!==91 ||
       candidate.unhurtRuns!==16 || candidate.pairedFaster!==100 || candidate.medianPairedSavingSeconds!==98.4)
        throw new Error("Published reference summary mismatch");
    const preparation = (hp,min) => out.preparationComparisons.find(g=>g.hp===hp&&g.minimumOne===min);
    const candidatePreparation = preparation(10,true);
    const baselinePreparation = preparation(20,false);
    const route = (hp,min,name) => out.groups.find(g=>g.hp===hp&&g.minimumOne===min&&g.route===name);
    if (out.preparationComparisons.length!==6 ||
        candidatePreparation.medianPreparedExtraStartToBankSeconds!==138.6 ||
        candidatePreparation.preparedLessDamage!==40 || candidatePreparation.preparedSameDamage!==7 ||
        candidatePreparation.preparedMoreDamage!==3 || candidatePreparation.medianDamageSaved!==1 ||
        baselinePreparation.medianPreparedExtraStartToBankSeconds!==143.4 ||
        baselinePreparation.preparedLessDamage!==43 || baselinePreparation.medianDamageSaved!==5 ||
        route(10,true,"short").medianStartToBankSeconds!==215.4 ||
        route(10,true,"prepared").p90StartToBankSeconds!==361.2 ||
        route(10,true,"short").maxDamageTaken!==7 ||
        route(10,true,"prepared").maxDamageTaken!==5)
        throw new Error("Published preparation comparison mismatch");
    for (const p of out.preparationComparisons) {
        if (p.pairs!==50 || p.preparedFaster+p.preparedTied+p.preparedSlower!==p.pairs ||
            p.preparedLessDamage+p.preparedSameDamage+p.preparedMoreDamage!==p.pairs)
            throw new Error("Preparation comparison totals mismatch");
    }
    if (JSON.stringify(analyzeCsv(csv.replace(/\r?\n/g,"\r\n"))) !== JSON.stringify(out))
        throw new Error("CRLF changed results");
    const lines=csv.replace(/\r\n/g,"\n").trimEnd().split("\n");
    const change=(col,val)=>{
        const copy=[...lines], cells=copy[1].split(",");
        cells[col]=val; copy[1]=cells.join(",");
        return copy.join("\n");
    };
    const failures=[
        ["duplicate", [...lines,lines[1]].join("\n"), /Duplicate/],
        ["missing", lines.slice(0,-1).join("\n"), /Missing/],
        ["wrong schema", ["bad",...lines.slice(1)].join("\n"), /schema/],
        ["bad integer", change(2,"1337junk"), /Invalid integer/],
        ["invalid timing", change(10,"0"), /tick order/],
        ["bad route", change(3,"unknown"), /route or seed/],
        ["counter overflow", change(13,"10000"), /attack counters/],
        ["wrong damage", change(16,"19"), /Incomplete kill/]
    ];
    for (const [name, fixture, pattern] of failures) {
        let error;
        try { analyzeCsv(fixture); } catch(e) { error=e; }
        if (!error || !pattern.test(error.message)) throw new Error(`Did not reject ${name} correctly`);
    }
    return {referenceSummary:"pass",preparationComparison:"pass",crlf:"pass",rejectedInvalidFixtures:failures.length};
}

if (require.main === module) {
    try {
        const args = process.argv.slice(2);
        const inputs = args.filter(a => a !== "--self-test");
        if (inputs.length > 1 || inputs.some(a => a.startsWith("--"))) throw new Error("Usage: node tools/analyze_mossling_runs.js [CSV path] [--self-test]");
        const filename = inputs[0] || path.join(__dirname, "..", "docs/embervale/06-development/playtest-research-2026-12-10/mossling-runs.csv");
        const csv = fs.readFileSync(filename, "utf8");
        const report = analyzeCsv(csv);
        if (args.includes("--self-test")) report.selfTest = selfTest(csv);
        console.log(JSON.stringify(report, null, 2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
module.exports = { analyzeCsv, selfTest };
