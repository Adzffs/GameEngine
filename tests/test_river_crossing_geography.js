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
