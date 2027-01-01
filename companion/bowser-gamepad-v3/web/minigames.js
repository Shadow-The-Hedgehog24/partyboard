/* Bowser Companion v2 - Complete Minigame Control Deck (100% parity for ALL MP4, MP5, MP6 & MP7 games) */

const QD_BALLOONS = [
  ["Red", "#d00000"], ["Blue", "#0040ff"], ["Green", "#00a000"], ["Yellow", "#ffe000"],
  ["Purple", "#a000ff"], ["Orange", "#ff8040"], ["Pink", "#ffa0f0"], ["Light green", "#00ff40"],
];
const QD_KEYS = ["A", "B", "X", "Y", "&#9650;", "&#9654;", "&#9660;", "&#9664;"];
const MEDIC_KEYS = ["A", "B", "X", "Y", "L"];
const ORDER_FOODS = ["Burger", "Fries", "Drink", "Corn dog", "Ice cream"];
const CANNON_BTNS = [["B", "#ff4d5e"], ["A", "#44c767"], ["Y", "#d8d2de"], ["X", "#d8d2de"]];
const PLUNGER_NAMES = {
  1: ["middle"], 2: ["left", "right"], 3: ["left", "middle", "right"],
  4: ["far left", "left", "right", "far right"], 5: ["far left", "left", "middle", "right", "far right"],
};

const K = (k) => `<span class="qdkey">${k}</span>`;
const secs = (n) => (n ? `in ${n} s` : "ready");
const onOff = (v) => (v > 100 ? [`on, ${v - 100} s`, 2] : v ? [`in ${v} s`, 0] : ["ready", 1]);
const inOut = (label, mask, bits) => bits.map((b, i) => [label(i), mask & (1 << b) ? "in" : "out", mask & (1 << b) ? 1 : 0]);
const VILLAINS = ["You", "Kid 1", "Kid 2", "Kid 3"];

function mgHeroName(k) {
  return ((window.BowserState && window.BowserState.heroes || [])[k] || {}).name || `Hero ${k + 1}`;
}

const FRIGHT = [
  ["Mechakoopas", `Stick: where they walk &middot; ${K("A")} nearest breathes fire &middot; ${K("B")} all of them`],
  ["Fire rings", `${K("L")} / ${K("R")}: pick a ring &middot; stick: move it &middot; right stick up/down: size`],
  ["Bowser", `Stick: walk &middot; ${K("A")} fire &middot; ${K("B")} charge &middot; ${K("X")} jump to hero`],
  ["Giant Bowser", `Stick: aim &middot; ${K("A")} attack`],
];

function frightShow(v) {
  const ph = v[0] & 7, ring = (v[0] >> 3) & 3, hero = (v[0] >> 5) & 3, hearts = v[1] & 15, hits = v[1] >> 4;
  const bars = [["Hearts", hearts * 10, `${hearts} / 10`, "hero"]];
  if (ph < 1 || ph > 4) return { head: "The heroes are getting ready", bars, keys: "They fight one at a time, last place first." };
  let tiles = [];
  if (ph === 1) tiles = [["Nearest: fire", secs(v[2]), v[2] ? 0 : 1], ["All: fire", secs(v[3]), v[3] ? 0 : 1]];
  if (ph === 2) tiles = [0, 1, 2].map(k => [`Ring ${k + 1}`, k === ring ? "YOURS" : "", k === ring ? 2 : 0]);
  if (ph === 3) tiles = [["Fire", secs(v[2]), v[2] ? 0 : 1], ["Charge", secs(v[3]), v[3] ? 0 : 1]];
  if (ph === 4) {
    bars.push(["You", hits * 20, `${hits} / 5`]);
    tiles = [["Orbs", 1, 2], ["Fire breath", 3, 4], ["Shock orb", 5, 6]].map(([n, wait, on]) =>
      [n, v[2] === on ? "now" : v[2] === wait ? (v[3] ? "press A" : "next") : "", v[2] === on ? 2 : v[2] === wait && v[3] ? 1 : 0]);
  }
  return { head: v[2] === 7 && ph === 4 ? "Ouch! They hit you." : `Fight ${ph}/4, ${FRIGHT[ph - 1][0]}: vs ${mgHeroName(hero)}`, bars, tiles, keys: FRIGHT[ph - 1][1] };
}

const MP7L = {
  frightmare: { line: "The heroes fight one at a time and share 10 hearts.", show: frightShow },
  ohm: { line: "Three sparks make you Electro Bowser. Knock out all 4 heroes.",
    keys: `Stick: move &middot; ${K("A")} jump, ${K("A")} again: belly flop`,
    show: (v) => ({ head: v[1] ? `ELECTRO BOWSER! ${v[1]} s left` : v[3] & 1 ? "Stunned by spark!" : `${v[0]} of 3 sparks`,
      bars: [["Sparks", v[1] ? 100 : (v[0] * 100) / 3, v[1] ? "FULL" : `${v[0]} / 3`]], alive: v[2] }) },
  oilcar: { line: "Fly the Clown Car and drop oil on the track.",
    keys: `Stick: fly &middot; ${K("A")} drop oil (3 max)`,
    show: (v) => ({ head: `Closest hero: lap ${v[3]} of 5`,
      tiles: [["Oil", secs(v[0]), v[0] ? 0 : 1], ["On track", `${v[1]} of 3`, v[1] ? 1 : 0], ["Slips", `${v[2]}`, 1]] }) },
  honey: { line: "Take a jar and fill it fuller than the heroes.",
    keys: `Stick: move &middot; ${K("B")} punch for jar &middot; hold ${K("A")} duck`,
    show: (v) => ({ head: v[3] & 2 ? "BEES! Hold A to duck" : v[3] & 4 ? "Bees gathering..." : v[0] === 255 ? "No jar: punch a hero (B)" : v[0] > v[1] ? "Your jar leads!" : "Catch more honey",
      bars: [["You", v[0] === 255 ? 0 : (v[0] * 100) / Math.max(v[0], v[1], 20), v[0] === 255 ? "none" : v[0]],
        ["Best hero", (v[1] * 100) / Math.max(v[0] === 255 ? 0 : v[0], v[1], 20), v[1], "hero"]],
      tiles: [0, 1, 2, 3].map(k => [mgHeroName(k), v[2] & (1 << k) ? "has jar" : "no jar", v[2] & (1 << k) ? 1 : 0]) }) },
  lanes: { line: "Shove all 4 heroes into the pit.",
    keys: "Stick left/right: hop lane &middot; up/down: run",
    show: (v) => { const now = v[2] & 15, to = v[2] >> 4; return {
      head: v[3] & 2 ? "In the pit! Leaping out..." : v[3] & 1 ? "Hopping..." : `Lane hop ${secs(v[0])}`,
      tiles: [0, 1, 2, 3].map(k => [`Lane ${k + 1}`, k === now ? "YOU" : k === to ? "next" : "", k === now ? 2 : k === to ? 1 : 0]), alive: v[1] }; } },
  barspin: { line: "Rotate the stick to turn the bar.",
    keys: "Rotate left stick: faster = faster bar, reverse = spin back",
    show: (v) => ({ head: `${v[0]} s left${v[3] & 1 ? " · reversing..." : ""}`, bars: [["Bar speed", v[1], `${Math.round((v[1] / 8) * 60 / 360 * 10) / 10} rps`]], alive: v[2] }) },
  pogospin: { line: "Spin the platform and breathe fire.",
    keys: `${K("L")} ${K("R")} spin &middot; hold ${K("A")}: fire`,
    show: (v) => ({ head: v[1] & 1 ? "FIRE!" : v[1] & 2 ? "Recharging breath..." : "Turn, then hold A",
      bars: [["Fire", v[0], `${v[0]}%`]], alive: v[2], dial: v[3] * 2 }) },
  bowsersays: { line: "Give an order the heroes can't repeat.",
    keys: "Stick or D-pad: left, up, right",
    show: (v) => { const n = v[3] >> 4, step = v[3] & 15; return {
      head: `Round ${v[0]}/10 · ${["Enter order!", "Shock incoming...", "SHOCK!", "Heroes repeat"][step] || ""}`,
      bars: n ? [[step === 3 ? "Repeated" : "Entered", (v[1] * 100) / n, `${v[1]}/${n}`]] : [], alive: v[2] }; } },
  bombring: { line: "Pass the bomb. Blast takes both neighbors.",
    keys: `${K("A")} pass bomb on`,
    show: (v) => ({ head: `Round ${v[2]} · ${v[3] & 1 ? "YOUR SIDE HOLDS IT: press A!" : "Heroes hold it"}`,
      ring: [0, 1, 2, 3, 4, 5, 6, 7].map(i => [i & 1 ? VILLAINS[i >> 1] : mgHeroName(i >> 1), v[0] === i ? "BOMB" : v[1] & (1 << i) ? "" : "out",
        v[0] === i ? 2 : v[1] & (1 << i) ? 1 : 0]) }) },
  trails: { line: "Run all four relay legs for your side.",
    keys: "Stick: run",
    show: (v) => ({ head: v[1] >= v[0] ? "You're ahead!" : "Heroes ahead!",
      bars: [["Your side", v[1] / 2, `leg ${v[2] >> 4}`], ["Heroes", v[0] / 2, `leg ${v[2] & 15}`, "hero"]] }) },
  hammers: { line: "Throw hammers from your cloud.",
    keys: `Stick: slide &middot; hold ${K("A")}: throw &middot; ${K("B")} giant hammer`,
    show: (v) => ({ head: v[3] & 2 ? "GIANT HAMMER!" : v[0] ? "Release to throw" : "Hold A to aim",
      bars: [["Throw", v[0], `${v[0]}%`]], tiles: [["Giant hammer", secs(v[1]), v[1] ? 0 : 1]], alive: v[2] }) },
  bumperkarts: { line: "Bump the heroes over the edge.",
    keys: "Stick: drive",
    show: (v) => ({ head: v[3] > 60 ? "CAREFUL! Near edge!" : `${v[1]} heroes vs ${v[2]} villains`,
      bars: [["Edge danger", (v[3] * 100) / 75, v[3] > 60 ? "!" : ""]],
      tiles: [...inOut(mgHeroName, v[0], [0, 2, 4, 6]), ...inOut(i => VILLAINS[i], v[0], [1, 3, 5, 7])] }) },
  ropepair: { line: "Bring your roped pair home first.",
    keys: "Left stick: you &middot; right stick: Koopa Kid",
    show: (v) => ({ head: v[3] & 3 ? "A hero pair finished!" : "Stay close together",
      bars: [["Your pair", v[2], `${v[2]}%`], ["Heroes 1", v[0], v[3] & 1 ? "home" : `${v[0]}%`, "hero"], ["Heroes 2", v[1], v[3] & 2 ? "home" : `${v[1]}%`, "hero"]] }) },
  mine: { line: "Dig up more gems than the heroes.",
    keys: `Stick: move &middot; ${K("A")} punch &middot; ${K("Z")}/${K("L")}/${K("R")} Koopa Kids`,
    show: (v) => ({ head: v[3] & 1 ? "Kids digging in their mine!" : v[0] >= v[1] ? "You lead!" : "Heroes lead",
      bars: [["You", (v[0] * 100) / Math.max(v[0], v[1], 20), v[0]], ["Heroes", (v[1] * 100) / Math.max(v[0], v[1], 20), v[1], "hero"]],
      tiles: [["Koopa Kids", v[3] & 1 ? "digging" : secs(v[2]), v[3] & 1 ? 2 : v[2] ? 0 : 1]] }) },
  bombbelt: { line: "Stamp crates to blow the floor away.",
    keys: `Stick: move &middot; ${K("A")} jump, ${K("A")} stamp`,
    show: (v) => ({ head: v[1] ? `Stunned (${v[1]} s)` : v[3] ? `${v[3]} duds on floor!` : "Stamp a crate!",
      tiles: [["Floor holes", v[2], v[2] ? 1 : 0], ["Duds", v[3], v[3] ? 2 : 0]], alive: v[0] }) },
  spinners: { line: "Steer both spinners.",
    keys: `Left stick: spikes (${K("L")} fire) &middot; right stick: other (${K("R")} electric)`,
    show: (v) => ({ head: "Spikes knock out, other knocks down",
      tiles: [["Fire (L)", ...onOff(v[0])], ["Electric (R)", ...onOff(v[1])]], alive: v[2] }) },
  swimbar: { line: "Dodge cannons and hit the heroes.",
    keys: `Stick: swim &middot; ${K("A")} fireball &middot; ${K("B")} dive &middot; ${K("X")} switch side`,
    show: (v) => ({ head: v[3] === 100 ? "Pushed under!" : v[1] === 100 ? "Diving safely" : "Line up and fire!",
      bars: [["Hits taken", v[0], `${v[0]}%`]],
      tiles: [["Dive (B)", v[1] === 100 ? "now" : secs(v[1]), v[1] === 100 ? 2 : v[1] ? 0 : 1], ["Switch (X)", secs(v[3]), v[3] ? 0 : 1]], alive: v[2] }) },
  soak: { line: "Smash all 4 cannons before getting soaked.",
    keys: `Stick: walk &middot; ${K("A")} smash &middot; ${K("B")} dry off`,
    show: (v) => ({ head: v[1] === 100 ? "Drying off!" : v[3] & 1 ? "CANNON IN REACH: press A!" : v[0] >= 100 ? "Soaked! Press B" : "Rush a cannon",
      bars: [["Wet", v[0], `${v[0]}%`, "hero"]], tiles: [["Dry off (B)", v[1] === 100 ? "now" : secs(v[1]), v[1] === 100 ? 2 : v[1] ? 0 : 1]], alive: v[2] }) },
  tankhunt: { line: "Burn all 4 tanks.",
    keys: `Stick: turn/walk &middot; ${K("A")} fireball`,
    show: (v) => ({ head: v[3] & 1 ? "HIT!" : v[1] ? "Recharging..." : "Fireball ready!",
      bars: [["Health", (v[0] * 100) / 15, `${v[0]}/15`], ["Fire", 100 - v[1], v[1] ? "" : "ready"]], alive: v[2] }) },
  flashkid: { line: "Catch heroes in the dark.",
    keys: "Left stick: Bowser &middot; right stick: Kid's flashlight",
    show: (v) => ({ head: v[1] ? `Light out (${v[1]} s)` : v[3] ? `${v[3]} FROZEN! Grab them!` : "Sweep with flashlight",
      bars: [["Battery", v[0], `${v[0]}%`]], alive: v[2] }) },
  crunchers: { line: "Call Thwomps and burn the middle row.",
    keys: `Stick L/U/R: 1/2/3 &middot; ${K("A")} circles &middot; ${K("B")} squares &middot; ${K("Z")}/${K("L")}/${K("R")} fire`,
    show: (v) => ({ head: `${v[2]} s left`,
      tiles: [["Middle fire", v[0] === 200 ? "COMING" : v[0] > 100 ? `burns ${v[0] - 100}s` : secs(v[0]), v[0] > 99 ? 2 : v[0] ? 0 : 1]], alive: v[1] }) },
  boxrobot: { line: "Punch heroes with the giant robot.",
    keys: `${K("R")} right &middot; ${K("L")} left &middot; ${K("A")} both &middot; ${K("B")} rotate &middot; ${K("X")} rocket`,
    show: (v) => ({ head: v[3] & 1 ? "Punching..." : "Pick a punch!", alive: v[0] }) },
  cogjump: { line: "Call enemies onto the cog or jump down.",
    keys: `${K("A")} Bullet Bill &middot; ${K("B")} Chomp &middot; ${K("Y")} Shy Guy &middot; ${K("X")} jump down + aim`,
    show: (v) => ({ head: ({ 101: "POINT STICK!", 102: "Jumping...", 103: "FIRE!", 104: "Returning" })[v[0]] || `Jump: ${secs(v[0])}`,
      bars: v[0] === 101 ? [["Aim time", v[2], ""]] : [], tiles: [["Jump (X)", v[0] > 100 ? "now" : secs(v[0]), v[0] > 100 ? 2 : v[0] ? 0 : 1]], alive: v[1] }) },
  seacalls: { line: "Call sea creatures.",
    keys: `${K("A")} Lakitu &middot; ${K("B")} Cheep &middot; ${K("X")} Blooper &middot; ${K("Y")} Sushi &middot; ${K("L")}/${K("R")} Kids`,
    show: (v) => ({ head: v[3] ? `${v[3]} Bob-ombs in water!` : "Call next creature",
      tiles: ["Lakitu", "Cheeps", "Blooper", "Sushi", "Kids"].map((n, i) => [n, v[2] === i ? (v[0] & 1 ? "now" : "last") : "", v[2] === i && v[0] & 1 ? 2 : 1]), alive: v[1] }) },
  skyfire: { line: "Move the platform and drop fireballs.",
    keys: `Stick up/down: platform &middot; ${K("A")} 3 fireballs`,
    show: (v) => ({ head: v[3] & 1 ? "Fireballs falling!" : `Fireballs ${secs(v[0])}`,
      bars: [["Height", v[2], `${v[2]}%`]], alive: v[1] }) },
  tileflop: { line: "Flip more tiles to your color.",
    keys: `Stick: walk &middot; ${K("A")}+${K("A")} belly flop &middot; ${K("B")} punch`,
    show: (v) => ({ head: `${v[2]} s left`,
      bars: [["You", v[0] * 4, `${v[0]} tiles`], ["Heroes", v[1] * 4, `${v[1]} tiles`, "hero"]] }) },
  sphere: { line: "Push your ball home first.",
    keys: "Stick: push ball",
    show: (v) => ({ head: v[3] & 1 ? "Pushing!" : "Get behind ball",
      bars: [["Yours", v[0], `${v[0]}%`], ["Theirs", v[1], `${v[1]}%`, "hero"]], tiles: [["Heroes pushing", `${v[2]}/4`, v[2] ? 1 : 0]] }) },
  basket: { line: "End with more coins than all heroes combined.",
    keys: `Stick: move &middot; ${K("A")} grab 5 coins`,
    show: (v) => ({ head: v[3] & 1 && !v[2] ? "PAIR IN REACH: press A!" : v[0] > v[1] ? "You lead!" : "Catch coins",
      bars: [["You", (v[0] * 100) / Math.max(v[0], v[1], 20), v[0]], ["Heroes", (v[1] * 100) / Math.max(v[0], v[1], 20), v[1], "hero"]],
      tiles: [["Grab (A)", secs(v[2]), v[2] ? 0 : 1]] }) },
  hammermole: { line: "Whack every hero mole peeking out.",
    keys: `Stick: walk &middot; ${K("A")} hammer`,
    show: (v) => ({ head: `${v[2]} s left`, bars: [["Above ground", (v[0] * 100) / 60, `${v[0]}/60s`, "hero"]], alive: v[1] }) },
  deckhands: { line: "Hide traps and shuffle the cards.",
    keys: `Stick L/R: pick &middot; ${K("A")} trap/swap`,
    show: (v, m) => { const num = v[2] & 15, cur = v[0] & 15, step = v[0] >> 4, L = m.live || []; return {
      head: `Round ${v[2] >> 4} · ${["Heroes draw", `Pick card (${v[1]}s)`, `Shuffle (${v[1]}s)`, `Swap (${v[1]}s)`][step] || ""} · best ${v[3]}/20`,
      cards: Array.from({ length: num }, (_, i) => { const c = ((L[i >> 1] ?? 0) >> (i & 1 ? 4 : 0)) & 15, trap = { 0: "-3", 14: "-5", 15: "-10" }[c];
        return [trap || `${c}`, i === cur && step ? "&#9650;" : "", i === cur && step ? 2 : trap ? 3 : 1]; }) }; } },
  helimap: { line: "Drop red trap balloons in their path.",
    keys: `Stick: move crosshair &middot; ${K("A")} red balloon (-3)`,
    show: (v, m) => { const p = m.map; return p ? {
      head: `Heroes ${p.total}/20 · ${p.time} s left`,
      tiles: [["Red balloon", p.cool ? `in ${Math.ceil(p.cool)}s` : p.out > 2 ? "3 max" : "ready", p.cool || p.out > 2 ? 0 : 1], ["Active", `${p.out}/3`, p.out ? 1 : 0]], sky: p }
      : { head: "Aim crosshair on TV" }; } },
  tunes: { line: "Drop onto the symbol the heroes need.",
    keys: `Stick: symbol &middot; ${K("A")} drop &middot; ${K("B")}/${K("L")}/${K("R")} fire`,
    show: (v) => { const now = v[0] & 15, last = v[0] >> 4, step = v[2] >> 4; return {
      head: step === 3 ? `Blocking (${(v[1] / 10).toFixed(1)}s)` : "Pick a symbol + A",
      tiles: [0, 1, 2, 3, 4].map(k => [`Sym ${k + 1}`, k === last ? "used" : k === now ? "yours" : "", k === last ? 0 : k === now ? 2 : 1]),
      bars: [["Best hero", (v[3] & 15) * 20, `${v[3] & 15}/5`, "hero"]], alive: v[2] & 15 }; } },
  bubble: { line: "Knock everyone out of the bubble.",
    keys: `Stick: aim &middot; ${K("A")} punch &middot; ${K("B")}/${K("L")}/${K("R")} fire &middot; ${K("Y")} Bob-omb &middot; ${K("X")} roar`,
    show: (v) => { const cool = v[1] & 15, bombs = v[1] >> 4; return {
      head: v[2] & 0x10 ? "Stunned!" : v[3] === 100 ? "ROAR!" : "Punch ready (A)",
      tiles: [["Fire (B)", ...onOff(v[0])], ["Bob-omb (Y)", bombs ? `${bombs} in, ${secs(cool)}` : secs(cool), cool ? 0 : 1],
        ["Roar (X)", v[3] === 100 ? "now" : secs(v[3]), v[3] === 100 ? 2 : v[3] ? 0 : 1]], alive: v[2] & 15 }; } },
  firerain: { line: "Aim falling debris & big fireballs.",
    keys: `Stick: target &middot; ${K("A")} big fireball`,
    show: (v) => ({ head: v[0] === 2 ? "Fireball falling!" : v[0] ? "Fireball ready (A)" : "Used this wave",
      tiles: [["Wave", `${v[1] || 1}/2`, 1], ["Time", `${v[3]}s`, 1]], alive: v[2] }) },
  starfish: { line: "Break the star under the heroes.",
    keys: `Stick: target &middot; ${K("A")} small &middot; ${K("B")} big red Cheep`,
    show: (v) => ({ head: v[0] >= 100 ? "Ready (A)" : "Charging...",
      bars: [["Small (A)", v[0], `${v[0]}%`], ["Big (B)", v[1], `${v[1]}%`], ["Star", v[3], `${v[3]} pcs`, "hero"]], alive: v[2] }) },
  cauldrons: { line: "Burn two of the three cauldrons.",
    keys: `Tap ${K("B")}/${K("A")}/${K("X")} burn &middot; hold: fake-out`,
    show: (v) => ({ head: [`Hiding (${v[3]}s)`, "Pick a cauldron!", "Burning...", "Over"][v[0]] || "",
      tiles: [["B", v[1] & 1 ? "burnt" : "", v[1] & 1 ? 2 : 1], ["A", v[1] & 2 ? "burnt" : "", v[1] & 2 ? 2 : 1], ["X", v[1] & 4 ? "burnt" : "", v[1] & 4 ? 2 : 1],
        ["Tricks", v[2], v[2] ? 1 : 0]] }) },
  pitboss: { line: "Knock everyone out with 3 spike balls.",
    keys: `Stick: ring spot &middot; ${K("A")} throw`,
    show: (v) => ({ head: v[1] ? "THROW (A)!" : v[0] ? "Next ball coming..." : "No balls left",
      tiles: [["Balls", v[0], v[0] ? 1 : 0], ["Time", `${v[3]}s`, 1]], alive: v[2] }) },
  darkmap: { line: "Only YOU can see everyone in the dark!",
    keys: `Stick: walk &middot; ${K("A")} fire &middot; ${K("B")} roar & charge`,
    show: (v, m) => ({ head: v[3] & 0x40 ? "FIRE!" : v[3] & 0x80 ? "ROAR!" : "Hunt them on radar!",
      dark: { x: v[0], z: v[1], turn: v[2], alive: v[3] & 15, live: m.live || [], busy: v[3] & 0xC0 },
      tiles: [["Fire (A)", v[3] & 0x10 ? "ready" : "wait", v[3] & 0x10 ? 1 : 0], ["Charge (B)", v[3] & 0x20 ? "ready" : "wait", v[3] & 0x20 ? 1 : 0]], alive: v[3] & 15 }) },
  surgeball: { line: "Roll the electric ball over all 4 heroes.", keys: "Left stick L/R &middot; Right stick U/D",
    show: (v) => ({ head: `${v[3]} s left`, alive: v[0] }) },
  cratetilt: { line: "Tip the crate so shells hit all 4 heroes.", keys: "Left stick: tip box",
    show: (v) => ({ head: "Tip to roll shells!", alive: v[0] }) },
  raycannon: { line: "Zap all 4 heroes with the twin laser.", keys: `${K("L")}/${K("R")} or stick: turn &middot; ${K("A")} fire`,
    show: (v) => ({ head: v[0] ? "CHARGED: FIRE (A)!" : "Charging...", dial: v[2] * 2, dial2: 1, alive: v[1] }) },
  memorylane: { line: "Walk the secret glass path.", keys: "Stick: step",
    show: (v) => ({ head: v[2] !== 255 ? `Walk path! (${v[0]}s)` : "Heroes walking from memory", tiles: [["Path", `${v[1]} tiles`, 1]] }) },
  assault: { line: "Bring down all 4 walkers with your craft.",
    keys: `${K("A")} flames &middot; ${K("B")} missiles &middot; ${K("X")} bombs &middot; ${K("Y")} lasers &middot; ${K("L")} Bullet &middot; ${K("R")} Goombas`,
    show: (v) => ({ head: v[2] ? `${["", "Flamethrower", "Missiles", "Bullet Bill", "Bombs", "Lasers", "Goombas"][v[2]]}!` : "Attack!",
      bars: [["Craft HP", v[1], `${v[1]}%`]],
      tiles: [0, 1, 2, 3].map(k => [mgHeroName(k), v[0] & (1 << k) ? `${3 - ((v[3] >> (k * 2)) & 3)} hits` : "down", v[0] & (1 << k) ? 1 : 0]) }) },
  rotisserie: { line: "Light statues to stun escaping heroes.", keys: `Stick: pick statue &middot; ${K("A")} light`,
    show: (v) => ({ head: v[2] === 102 ? "FIRE!" : "Pick statue + A",
      tiles: [0, 1, 2, 3, 4].map(k => [`#${k + 1}`, k === v[1] ? "yours" : "", k === v[1] ? 2 : 1]),
      ring: [0, 1, 2, 3].map(k => [mgHeroName(k), v[0] & (1 << k) ? "escaped" : "inside", v[0] & (1 << k) ? 0 : 1]) }) },
  blooper: { line: "Drag all 4 heroes under.", keys: `Stick: aim &middot; ${K("A")} tentacle &middot; ${K("B")} barrel &middot; ${K("X")} pull &middot; ${K("L")}/${K("R")} spin`,
    show: (v) => ({ head: v[1] & 8 ? "PULLING!" : `Spin: ${v[1] & 4 ? "Right" : "Left"}`,
      bars: [["Pull (X)", v[2], `${v[2]}%`], ["Barrel (B)", v[3], `${v[3]}%`]], alive: v[0] }) },
  sinkswim: { line: "Drop mines and set water aflame.", keys: `Stick: walk &middot; ${K("A")} mine &middot; ${K("B")} fire`,
    show: (v) => ({ head: v[2] === 2 ? "WATER BURNING!" : "Drop mines (A)", bars: [["Fire (B)", v[1], `${v[1]}%`]], alive: v[0] }) },
  tubes: { line: "Pop all 4 inner tubes.", keys: `Stick: steer &middot; ${K("A")} faster &middot; ${K("B")} slower`,
    show: (v) => ({ head: "Pop them!", bars: [["River", v[1], `${v[1]}%`]], alive: v[0] }) },
  revolving: { line: "Turn flames and ground-pound lava waves.", keys: `${K("L")}/${K("R")} spin &middot; ${K("A")}+${K("A")} pound`,
    show: (v) => ({ head: v[1] >= 100 ? "Pound ready!" : "Recharging...", bars: [["Pound", v[1], `${v[1]}%`]], alive: v[0] }) },
  cagerace: { line: "Press 10 buttons before heroes escape.", keys: "Match the button shown!",
    show: (v) => ({ head: v[0] ? `PRESS ${["", "L", "R", "Y", "X", "A", "B"][v[0]]}!` : "Get ready",
      bars: [["You", (v[1] & 15) * 10, `${v[1] & 15}/10`], ["Best hero", (v[3] * 100) / 8, `${v[3]}/8`, "hero"]] }) },
  penguins: { line: "Drive penguins at the heroes.", keys: `Stick: walk &middot; ${K("A")} roar &middot; ${K("B")} big penguin`,
    show: (v) => ({ head: v[1] >= 100 ? "ROAR (A)!" : "Recharging...", bars: [["Roar (A)", v[1], `${v[1]}%`], ["Big (B)", v[2], `${v[2]}%`]], alive: v[0] }) },
  fightcards: { line: "Match the heroes' cards.", keys: `${K("A")} punch &middot; ${K("B")} chop &middot; ${K("X")} kick`,
    show: () => ({ head: "Pick a card each round!" }) },
  snowbrawl: { line: "Freeze all 4 heroes!", keys: `Stick: walk &middot; ${K("B")} pack &middot; ${K("A")} throw`,
    show: (v) => ({ head: v[3] ? "THROW (A)!" : "Pack snowball (B)", alive: v[0] }) },
  conveyor: { line: "Zap heroes from the thundercloud.", keys: `Stick: fly &middot; ${K("A")} bolt`,
    show: (v) => ({ head: v[2] ? "BOLT READY (A)!" : "Charging...", alive: v[0] }) },
  shymouth: { line: "Send Shy Guys to the 9 levers.", keys: `Stick: lever &middot; ${K("A")} Shy Guy &middot; ${K("B")} Thwomps`,
    show: (v) => ({ head: v[2] ? `Lever ${v[2]}` : "Point at a lever", bars: [["Thwomps (B)", v[1] / 2.55, `${Math.round(v[1] / 2.55)}%`]], alive: v[0] }) },
  talktail: { line: "Call a fruit; others sink!", keys: `${K("A")} Strawb &middot; ${K("B")} Apple &middot; ${K("X")} Melon &middot; ${K("Y")} Orange &middot; ${K("L")} Grape &middot; ${K("R")} Banana`,
    show: (v) => ({ head: v[1] ? "CALL A FRUIT!" : "Wait...", bars: [["Timer", v[2] / 2.55, ""]], alive: v[0] }) },
  wordherd: { line: "Keep at least 1 Goomba safe!", keys: `Stick: herd &middot; ${K("A")} scatter &middot; ${K("B")} Ukiki`,
    show: (v) => ({ head: `${v[0]} Goombas left`, tiles: [["Ukikis (B)", `${v[1]} left`, v[1] ? 1 : 0]] }) },
  dinger: { line: "Strike them out (30 pitches).", keys: `${K("A")} normal &middot; ${K("B")} fast &middot; ${K("X")} slow &middot; ${K("Y")} screwball`,
    show: (v) => { const left = [v[0] >> 4, v[0] & 15, v[1] >> 4, v[1] & 15]; return {
      head: v[2] ? "THROW PITCH!" : "Watch batters",
      tiles: ["Normal", "Fast", "Slow", "Screw"].map((n, k) => [n, `${K("ABXY"[k])} ${left[k]}`, left[k] ? 1 : 0]) }; } },
  dodgebomb: { line: "Throw Bob-ombs at all 4 heroes.", keys: `Stick: walk &middot; ${K("A")} lift/throw`,
    show: (v) => ({ head: v[2] ? "THROW (A)!" : "Lift Bob-omb (A)", bars: [["Your HP", v[1] * 20, `${v[1]}/5`]], alive: v[0] }) },
  flatiator: { line: "Flatten all 4 heroes at high speed.", keys: "Stick: roll fast",
    show: (v) => ({ head: v[2] ? "FLATTEN THEM!" : "Build speed!", bars: [["Speed", v[1] / 2.55, ""]], alive: v[0] }) },
  heatstroke: { line: "Punch discs or fake out!", keys: `${K("A")} punch &middot; ${K("B")} bluff`,
    show: (v) => ({ head: v[2] ? "Punch (A) or Bluff (B)!" : "Wait...", tiles: [["Discs", `${v[1]} left`, 1]], alive: v[0] }) },
  bigtop: { line: "Drop balls onto the tightrope.", keys: `${K("A")} drop &middot; ${K("B")} toss high`,
    show: (v) => ({ head: v[2] ? "Drop ball!" : "Get ready", alive: v[0] }) },
  rapids: { line: "Throw all 4 heroes off the raft.", keys: `Stick: walk &middot; ${K("A")} grab/throw`,
    show: (v) => ({ head: v[1] ? "Carry to edge & throw (A)!" : "Grab a hero (A)", alive: v[0] }) },
  daftrafts: { line: "Hit rafts before the safe raft arrives.", keys: `Stick: aim &middot; ${K("A")} Spiny &middot; ${K("B")} fireball`,
    show: (v) => ({ head: "Aim at rafts!", bars: [["Spiny (A)", v[1], `${v[1]}%`], ["Fire (B)", v[2], `${v[2]}%`]], alive: v[0] }) },
  granite: { line: "Roll over all 4 heroes!", keys: `Mash ${K("A")} roll &middot; ${K("B")} bounce rock`,
    show: (v) => ({ head: v[1] >= 90 ? "TOP SPEED!" : "Mash A!", bars: [["Speed", v[1], `${v[1]}%`]], alive: v[0] }) },
  stagefright: { line: "Fire 3 cannons at the stage.", keys: `${K("A")} near &middot; ${K("B")} mid &middot; ${K("X")} far`,
    show: (v) => ({ head: v[1] ? "FIRE!" : "Reloading...", alive: v[0] }) },
  dozers: { line: "Push your small ball down first.", keys: `Stick: walk &middot; ${K("A")} punch block`,
    show: () => ({ head: "Left course: punch & push!" }) },
  defuse: { line: "Speed up fuses to King Bob-omb.", keys: `Stick: walk &middot; ${K("A")} fire spark`,
    show: (v) => ({ head: v[0] >= 100 ? "FIRE (A)!" : "Recharging...", tiles: [["Time", `${v[3]}s`, 1]] }) },
  squared: { line: "Squash all 4 heroes with your cube.", keys: "Stick: roll cube",
    show: (v) => ({ head: "Corner them!", alive: v[0] }) },
  beamteam: { line: "Beam up all 4 heroes!", keys: `Stick: fly UFO &middot; ${K("A")} beam`,
    show: (v) => ({ head: "Aim ring & beam!", bars: [["Beam (A)", v[1], `${v[1]}%`]], alive: v[0] }) },
  mazed: { line: "Keep heroes away from the star.", keys: "Stick: hunt in maze",
    show: (v) => ({ head: "Watch shifting walls!", tiles: [["At star", `${[0, 1, 2, 3].filter(i => v[0] & (1 << i)).length}/4`, 1]] }) },
  frenzy: { line: "Hold 3+ crystals at the end.", keys: `Stick: walk &middot; ${K("B")} punch &middot; ${K("A")}+${K("A")} flop`,
    show: (v) => ({ head: v[0] >= 3 ? "Hold the lead!" : "Knock crystals loose!", tiles: [["You", `${v[0]}/5`, v[0] >= 3 ? 2 : 1], ["Heroes", `${v[1]}/5`, 1]] }) },
  blasters: { line: "Destroy all 4 cannons.", keys: `Stick: turn &middot; ${K("A")} fireball`,
    show: (v) => ({ head: "Shoot when cannons turn away!", bars: [["Your HP", (v[0] * 100) / 8, `${v[0]}/8`]] }) },
  hockey: { line: "Outscore the heroes!", keys: `Stick: skate &middot; ${K("B")} shoot/check &middot; ${K("A")} pass`,
    show: (v) => ({ head: ["Get puck!", "You have puck!", "Kid has puck (A=pass)", "Check (B)!"][v[2]] || "", tiles: [["You", v[0], 2], ["Heroes", v[1], 1]] }) },
  mechs: { line: "Destroy all 4 hero scooters!", keys: `Stick: walk &middot; ${K("A")} fire &middot; ${K("B")} shockwave &middot; ${K("L")}/${K("R")} sidestep`,
    show: (v) => ({ head: "Hold A or B 1.5s to charge!", bars: [["Your HP", (v[0] * 100) / 140, v[0]]] }) },
};

/* SVG Radars for Dark 'n' Crispy & Helipopper */
function darkRadarSVG(d) {
  const px = (b) => (b ?? 128) - 128;
  const heroes = [0, 1, 2, 3].filter(i => d.alive & (1 << i)).map(i =>
    `<g transform="translate(${px(d.live[i * 2])} ${px(d.live[i * 2 + 1])})"><circle r="7" fill="#2f9cff" stroke="#fff" stroke-width="1.5"/>` +
    `<text y="3.5" font-size="9" font-weight="900" text-anchor="middle" fill="#fff">${i + 1}</text></g>`).join("");
  return `<svg viewBox="-108 -96 216 192" style="width:100%;max-width:340px;display:block;margin:4px auto">` +
    `<rect x="-102" y="-90" width="204" height="180" rx="10" fill="#140b24" stroke="#f7c948" stroke-width="2.5"/>${heroes}` +
    `<g transform="translate(${px(d.x)} ${px(d.z)}) rotate(${(-d.turn * 360) / 256})"><path d="M0 0L-16 40Q0 48 16 40Z" fill="#ff7a1a" opacity="${d.busy ? 0.9 : 0.4}"/>` +
    `<circle r="10" fill="#ffd23f" stroke="#12060f" stroke-width="2"/></g></svg>`;
}

function heliRadarSVG(p) {
  const balls = p.balls.map(b => `<circle cx="${b.x}" cy="${b.z}" r="${b.kind === 1 ? 5 : 4}" fill="${["#8fe6ff", "#ffd23f", "#e0282e", "#ff8a80"][b.kind] || "#fff"}" stroke="#12060f" stroke-width="1"/>`).join("");
  const heroes = p.heroes.map((h, i) => `<g transform="translate(${h.x} ${h.z})"><circle r="6" fill="#2f9cff" stroke="#fff" stroke-width="1.5"/>` +
    `<text y="3" font-size="8" font-weight="900" text-anchor="middle" fill="#fff">${i + 1}</text></g>`).join("");
  const c = p.cool || p.out > 2 ? "#9a8aa5" : "#ff3b30";
  return `<svg viewBox="-108 -108 216 216" style="width:100%;max-width:300px;display:block;margin:4px auto">` +
    `<circle r="104" fill="#123452" stroke="#f7c948" stroke-width="2.5"/>${balls}${heroes}` +
    `<g transform="translate(${p.x} ${p.z})" stroke="${c}" stroke-width="2.5" fill="none"><circle r="9"/><path d="M-15 0H-5M5 0H15M0-15V-5M0 5V15"/></g></svg>`;
}

/* Stateful helpers for live interactive minigames */
const MgState = {
  liveLocal: { no: 0, at: 0, v: [] },
  book: { set: {}, cur: 1, marks: 0, stale: true, sentV: -1, sentAt: 0 },
  chestShakes: 0, chestPicks: 0, panelStop: 0,
  bombCnt: [0, 0, 0, 0, 0], bombSteer: -1,
  medicLock: 0, orderLock: 0, craneHeld: false, craneTimer: null,
};

function mgLiveValue(m, slot) {
  if (MgState.liveLocal.no === m.no && performance.now() - MgState.liveLocal.at < 1500 && MgState.liveLocal.v[slot] !== undefined)
    return MgState.liveLocal.v[slot];
  return (m.live || [])[slot] ?? 255;
}

function mgLiveSet(m, slot, value) {
  if (MgState.liveLocal.no !== m.no) MgState.liveLocal = { no: m.no, at: 0, v: [] };
  MgState.liveLocal.v[slot] = value;
  MgState.liveLocal.at = performance.now();
  window.BowserSend("mg_live", slot, value);
}

function mgBtn(html, onClick, cls = "", disabled = false) {
  const b = document.createElement("button");
  b.innerHTML = html;
  b.className = "act-btn " + cls;
  b.disabled = disabled;
  b.onclick = onClick;
  return b;
}

function renderBooksquirm(a, m, phase) {
  if (MgState.book.stale) MgState.book = { set: {}, cur: 1, marks: 0, stale: false, sentV: -1, sentAt: 0 };
  const live = phase === "mg_live";
  const locked = live && (m.live || [])[6] !== undefined && (m.live || [])[6] !== 255 ? (m.live || [])[6] : 0;
  Object.keys(MgState.book.set).forEach(p => { if (+p <= locked) delete MgState.book.set[p]; });
  if (MgState.book.cur <= locked) { MgState.book.cur = locked + 1; MgState.book.marks = 0; }
  while (MgState.book.set[MgState.book.cur]) { MgState.book.cur++; MgState.book.marks = 0; }
  const page = MgState.book.cur, over = page > 30;
  const need = over ? 0 : (page - 1 < 4 ? 3 : page - 1 < 8 ? 2 : 1);
  const mask = over ? 0 : MgState.book.marks;
  const h = document.createElement("div"); h.className = "livehead";
  h.textContent = over ? "All 30 pages set!" : `Page ${page} of 30 — Place ${need} hole${need === 1 ? "" : "s"}`;
  a.append(h);
  [["Back", [0, 1, 2]], ["Front", [3, 4, 5]]].forEach(([label, cells]) => {
    const g = document.createElement("div"); g.className = "pick-grid";
    g.style.gridTemplateColumns = "repeat(3, 1fr)";
    cells.forEach((c, k) => {
      const on = !!(mask & (1 << c));
      g.append(mgBtn(on ? `&#9711; HOLE<small>${label} ${["L", "M", "R"][k]}</small>` : `&#9632; page<small>${label} ${["L", "M", "R"][k]}</small>`, () => {
        const v = mask ^ (1 << c);
        let n = 0; for (let q = 0; q < 6; q++) if (v & (1 << q)) n++;
        if (n >= need) { MgState.book.set[page] = v; MgState.book.cur = page + 1; MgState.book.marks = 0; }
        else MgState.book.marks = v;
        bookSync(m, phase);
        window.BowserRender();
      }, on ? "primary on" : "", over));
    });
    a.append(g);
  });
  bookSync(m, phase);
}

function bookSync(m, phase) {
  if (phase !== "mg_live" || !m || m.no !== 403) return;
  const locked = (m.live || [])[6] !== undefined && (m.live || [])[6] !== 255 ? (m.live || [])[6] : 0;
  const page = locked + 1;
  if (page > 30) return;
  const want = MgState.book.set[page];
  if (!want || (m.live || [])[5] !== 1) return;
  const v = want | ((page & 3) << 6);
  if ((m.live || [])[0] === v) return;
  if (MgState.book.sentV === v && performance.now() - MgState.book.sentAt < 400) return;
  MgState.book.sentV = v; MgState.book.sentAt = performance.now();
  window.BowserSend("mg_live", 0, v);
}

function renderMp7Panel(a, m) {
  const g7 = MP7L[m.control], st = m.status || {}, v = [st.v0 || 0, st.v1 || 0, st.v2 || 0, st.v3 || 0];
  const r = g7.show(v, m);
  const add = (cls, html) => { const d = document.createElement("div"); d.className = cls; d.innerHTML = html; a.append(d); };
  const grid = (list, cols) => {
    const g = document.createElement("div"); g.className = "pick-grid";
    g.style.gridTemplateColumns = `repeat(${cols}, 1fr)`;
    list.forEach(([label, small, on]) => {
      const t = document.createElement("div"); t.className = `mp7tile s${on || 0}`;
      t.innerHTML = `${label}<small>${small === "" ? "&nbsp;" : small}</small>`;
      g.append(t);
    });
    a.append(g);
  };
  add("livehead", r.head);
  if (r.sky) add("", heliRadarSVG(r.sky));
  if (r.dark) add("", darkRadarSVG(r.dark));
  if (r.bars && r.bars.length) {
    add("mp7bars", r.bars.map(([label, pct, text, cls]) =>
      `<div class="row"><span>${label}</span><div class="meter"><div class="${cls || ""}" style="width:${Math.max(0, Math.min(100, pct))}%"></div></div><span>${text}</span></div>`).join(""));
  }
  if (r.dial !== undefined) {
    add("", `<svg viewBox="-50 -50 100 100" style="width:100px;display:block;margin:4px auto"><circle r="46" fill="#2b163b" stroke="#f7c948" stroke-width="2.5"/>` +
      `<path d="M0 0L-9 38Q0 44 9 38Z" fill="#ff7a1a" transform="rotate(${-r.dial})"/>${r.dial2 ? `<path d="M0 0L-9 38Q0 44 9 38Z" fill="#ff7a1a" transform="rotate(${180 - r.dial})"/>` : ""}<circle r="11" fill="#ffd23f"/></svg>`);
  }
  if (r.cards) grid(r.cards, 7);
  if (r.ring) grid(r.ring, 4);
  if (r.tiles && r.tiles.length) grid(r.tiles, r.tiles.length > 5 ? 4 : r.tiles.length);
  if (r.alive !== undefined) grid([0, 1, 2, 3].map(k => [mgHeroName(k), r.alive & (1 << k) ? "in" : "out", r.alive & (1 << k) ? 1 : 0]), 4);
  add("livestat", r.keys || g7.keys || "");
}

function renderLiveMinigame(container, state) {
  container.innerHTML = "";
  const m = state.mg || {};
  const st = m.status || {};

  if (state.phase === "mg_cannon") {
    const g = document.createElement("div"); g.className = "pick-grid";
    g.style.gridTemplateColumns = "repeat(4, 1fr)";
    CANNON_BTNS.forEach(([name, color], c) => g.append(
      mgBtn(`<span class="gcbtn" style="background:${color}">${name}</span><small>Fire Cannon</small>`, () => window.BowserSend("pick_cannon", c), "primary")
    ));
    container.append(g);
    return;
  }
  if (state.phase === "mg_bomb") {
    const n = Math.max(1, Math.min(5, state.bomb_count || 5));
    const g = document.createElement("div"); g.className = "pick-grid";
    g.style.gridTemplateColumns = `repeat(${n}, 1fr)`;
    for (let c = 0; c < n; c++) {
      g.append(mgBtn(`Plunger ${c + 1}<small>${PLUNGER_NAMES[n][c]}</small>`, () => window.BowserSend("pick_cannon", c), "primary"));
    }
    container.append(g);
    return;
  }
  if (state.phase === "mg_plan") {
    const g = document.createElement("div"); g.className = "pick-grid";
    g.style.gridTemplateColumns = `repeat(${Math.min(4, Math.max(1, (m.plan_options || []).length))}, 1fr)`;
    (m.plan_options || []).forEach((o, i) => g.append(mgBtn(o, () => window.BowserSend("choose", i), "primary")));
    container.append(g);
    return;
  }

  if (m.control === "cells") {
    renderBooksquirm(container, m, state.phase);
  } else if (MP7L[m.control]) {
    renderMp7Panel(container, m);
  } else if (m.control === "target") {
    const t = mgLiveValue(m, 0);
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(2, 1fr)";
    (state.heroes || []).slice(0, 4).forEach((h, i) => g.append(mgBtn(`${h.name}<small>${t === i ? "TARGET" : "aim here"}</small>`, () => mgLiveSet(m, 0, i), t === i ? "primary on" : "primary")));
    container.append(g, mgBtn("Random Target", () => mgLiveSet(m, 0, 255), t >= 4 ? "on" : ""));
  } else if (m.control === "quickdraw") {
    const pick = mgLiveValue(m, 0), tgt = st.target || 0, fast = (st.fast || 0) & 15, smoke = (st.fast || 0) >> 4;
    const flying = tgt > 0 && tgt <= 8;
    const sw = (i) => `<span class="qdsw" style="background:${QD_BALLOONS[i][1]}"></span>`;
    const top = document.createElement("div"); top.className = "qdtop";
    top.innerHTML = flying
      ? `<div><small>FLYING TARGET</small>${sw(tgt - 1)}<b>${QD_BALLOONS[tgt - 1][0]}</b></div>`
      : `<div><small>NEXT TARGET</small>${pick < 8 ? sw(pick) + "<b>" + QD_BALLOONS[pick][0] + "</b>" : "<b>Random</b>"}</div>`;
    container.append(top);
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(4, 1fr)";
    for (let i = 0; i < 8; i++) {
      const isT = flying ? tgt === i + 1 : pick === i;
      g.append(mgBtn(`${sw(i)} ${QD_BALLOONS[i][0]}<small>${K(QD_KEYS[i])}${isT ? " ACTIVE" : ""}</small>`,
        () => flying ? window.BowserSend("mg_live", 1, i) : mgLiveSet(m, 0, i), isT ? "primary on" : "primary"));
    }
    const tr = document.createElement("div"); tr.className = "pick-grid"; tr.style.gridTemplateColumns = "repeat(3, 1fr)";
    tr.append(
      mgBtn("Random", () => mgLiveSet(m, 0, 255), pick >= 8 ? "on" : ""),
      mgBtn(`${K("L")} Fast Balloons<small>${fast} left</small>`, () => window.BowserSend("mg_live", 2, 1), "primary", fast <= 0),
      mgBtn(`${K("R")} Fire Fog<small>${smoke} left</small>`, () => window.BowserSend("mg_live", 3, 1), "primary", smoke <= 0 || !flying)
    );
    container.append(g, tr);
  } else if (m.control === "belts") {
    const lane = st.lane ?? 3, fire = st.fire ?? 0, coins = st.coins ?? 0;
    const top = document.createElement("div"); top.className = "qdtop";
    top.innerHTML = `<div><small>TEAM COINS</small><b>${coins} / 30</b></div><div><small>LANE</small><b>${lane + 1} of 7</b></div>`;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(7, 1fr)";
    for (let i = 0; i < 7; i++) g.append(mgBtn(`${i + 1}`, () => mgLiveSet(m, 0, i), lane === i ? "primary on" : "primary"));
    const g2 = document.createElement("div"); g2.className = "pick-grid"; g2.style.gridTemplateColumns = "repeat(3, 1fr)";
    [["A", "Small Block", 1], ["B", "Big Block", 2], ["X", "Side Ram", 4], ["Y", "Coin Blast", 3], ["L", "Slow Belt", 5], ["R", "Speed Burst", 6]]
      .forEach(([k, n, v]) => g2.append(mgBtn(`${K(k)} ${n}`, () => window.BowserSend("mg_live", 1, v), "primary")));
    container.append(top, g, g2, mgBtn(`${K("L+R")} Fire Breath (${fire} left)`, () => window.BowserSend("mg_live", 1, 7), "primary big", fire <= 0));
  } else if (m.control === "medic") {
    const pick = mgLiveValue(m, 0), pulse = mgLiveValue(m, 1);
    const shown = st.pick || 0, sp = (shown & 15) - 1, spu = (shown >> 4) - 1;
    const cures = (st.score || 0) & 15, pts = (st.score || 0) >> 4, stt = st.state || 0;
    const h = document.createElement("div"); h.className = "livehead";
    h.textContent = `Round ${st.mround || 1} · Hero ${cures} - Bowser ${pts} (First to 5)`;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(5, 1fr)";
    const cur = pick < 5 ? pick : sp;
    for (let i = 0; i < 5; i++) g.append(mgBtn(`#${i + 1}<small>${cur === i ? "SICK" : "patient"}</small>`, () => mgLiveSet(m, 0, i), cur === i ? "primary on" : "primary"));
    const g2 = document.createElement("div"); g2.className = "pick-grid"; g2.style.gridTemplateColumns = "repeat(3, 1fr)";
    const curp = pulse < 5 ? pulse : spu;
    ["Slow steady", "Quick steady", "Slow up/quick down", "Strong slow", "Strong quick"].forEach((n, i) =>
      g2.append(mgBtn(`${K(MEDIC_KEYS[i])} ${n}`, () => mgLiveSet(m, 1, i), curp === i ? "on" : "")));
    g2.append(mgBtn(`${K("R")} Random`, () => mgLiveSet(m, 1, 255), curp < 0 ? "on" : ""));
    container.append(h, g, g2, mgBtn("LOCK IN", () => { MgState.medicLock = (MgState.medicLock + 1) % 250; window.BowserSend("mg_live", 2, MgState.medicLock); }, "primary big", stt !== 1));
  } else if (m.control === "panels") {
    const ph = st.pphase || 0, mask = (st.pmask || 0) | ((ph & 1) << 8), phase = (ph >> 1) & 7, bpos = (ph >> 4) & 15;
    const picking = phase === 1 || phase === 2;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(3, 1fr)";
    for (let i = 0; i < 9; i++) {
      const up = !!(mask & (1 << i)) || !mask, me = bpos === i;
      g.append(mgBtn(`${up ? (me ? "BOWSER" : "Panel " + (i + 1)) : "gone"}`, () => mgLiveSet(m, 0, i), me ? "primary on" : up ? "primary" : "", !up || !picking));
    }
    container.append(g, mgBtn("STOP ROULETTE", () => { MgState.panelStop = (MgState.panelStop + 1) % 250; window.BowserSend("mg_live", 1, MgState.panelStop); }, phase === 3 ? "primary big" : "big", phase !== 3));
  } else if (m.control === "doors") {
    const pick = mgLiveValue(m, 0), cur = pick < 2 ? pick : (((st.dtrap || 0) & 15) - 1);
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(2, 1fr)";
    g.append(
      mgBtn(`LEFT DOOR<small>${cur === 0 ? "BOWSER HERE" : "L / Stick Left"}</small>`, () => mgLiveSet(m, 0, 0), cur === 0 ? "primary big on" : "primary big"),
      mgBtn(`RIGHT DOOR<small>${cur === 1 ? "BOWSER HERE" : "R / Stick Right"}</small>`, () => mgLiveSet(m, 0, 1), cur === 1 ? "primary big on" : "primary big")
    );
    container.append(g);
  } else if (m.control === "bombs") {
    const out = (st.bout || 0) & 15, fuses = (st.bout || 0) >> 4, bt = st.btarget || 0, tgt = (bt & 15) - 1;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(5, 1fr)";
    g.append(mgBtn("Nearest", () => mgLiveSet(m, 0, 255), tgt < 0 ? "primary on" : "primary"));
    for (let k = 0; k < 4; k++) {
      const gone = !!(out & (1 << k));
      g.append(mgBtn(`${mgHeroName(k)}<small>${gone ? "out" : tgt === k ? "TARGET" : ""}</small>`, () => mgLiveSet(m, 0, k), tgt === k ? "primary on" : "primary", gone));
    }
    const cnt = (slot) => { MgState.bombCnt[slot] = (MgState.bombCnt[slot] + 1) % 250; window.BowserSend("mg_live", slot, MgState.bombCnt[slot]); };
    const g2 = document.createElement("div"); g2.className = "pick-grid"; g2.style.gridTemplateColumns = "repeat(2, 1fr)";
    g2.append(
      mgBtn(`${K("A")} Big Bob-omb`, () => cnt(1), "primary big"),
      mgBtn(`${K("B")} Light All Fuses (${fuses})`, () => cnt(2), "primary big", fuses <= 0),
      mgBtn(`${K("X")} Walker`, () => cnt(3), "primary"),
      mgBtn(`${K("Y")} Runner`, () => cnt(4), "primary")
    );
    container.append(g, g2);
  } else if (m.control === "order") {
    const live = m.live || [], o0 = st.ostage || 0, bombAt = (o0 >> 4) & 3;
    const order = [(live[6] ?? 255) & 15, (live[6] ?? 255) >> 4, (live[7] ?? 255) & 15, (live[7] ?? 255) >> 4].map(v => (v < 5 ? v : -1));
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(4, 1fr)";
    for (let k = 0; k < 4; k++) {
      const nxt = ((order[k] + 1) % 5);
      g.append(mgBtn(`Spot ${k + 1}<small>${order[k] >= 0 ? ORDER_FOODS[order[k]] : "Pick"}</small>`, () => mgLiveSet(m, k, nxt), "primary"));
    }
    const g2 = document.createElement("div"); g2.className = "pick-grid"; g2.style.gridTemplateColumns = "repeat(4, 1fr)";
    for (let k = 0; k < 4; k++) g2.append(mgBtn(`Bomb #${k + 1}`, () => mgLiveSet(m, 4, k), bombAt === k ? "primary on" : ""));
    container.append(g, g2, mgBtn("LOCK IN ORDER", () => { MgState.orderLock = (MgState.orderLock + 1) % 250; window.BowserSend("mg_live", 5, MgState.orderLock); }, "primary big"));
  } else if (m.control === "crane") {
    const b = mgBtn(MgState.craneHeld ? "RELEASE TO DROP CLAW" : "HOLD TO SWING CLAW (or Hold A)", () => {}, MgState.craneHeld ? "primary big on" : "primary big");
    b.onpointerdown = (e) => { e.preventDefault(); window.BowserCraneHold(true); };
    container.append(b);
  } else if (m.control === "ring") {
    const fl = st.rflags || 0, alive = (st.ralive0 || 0) | ((st.ralive1 || 0) << 8), picking = !!(fl & 4), key = st.rkey ?? 255;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(8, 1fr)";
    for (let i = 0; i < 16; i++) {
      const up = !!(alive & (1 << i)) || picking;
      g.append(mgBtn(`${i + 1}<small>${i === key ? "KEY" : up ? "" : "out"}</small>`, () => mgLiveSet(m, 0, i), i === key ? "primary on" : up ? "primary" : "", !picking));
    }
    container.append(g);
  } else if (m.control === "chests") {
    const fl = st.cflags || 0, fit = st.cfit ?? 255, closed = st.cclosed || 0, canPick = !!(fl & 2), canShake = !!(fl & 4);
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(5, 1fr)";
    for (let c = 0; c < 5; c++) {
      const shut = !!(closed & (1 << c));
      const box = document.createElement("div"); box.className = "pick-grid";
      box.append(
        mgBtn(`Chest ${c + 1}<small>${fit === c ? "KEY" : shut ? "hide key" : "open"}</small>`, () => { MgState.chestPicks = (MgState.chestPicks + 1) % 31; mgLiveSet(m, 0, c + 8 * MgState.chestPicks); }, fit === c ? "primary on" : "primary", !shut || !canPick),
        mgBtn("Shake", () => { MgState.chestShakes = (MgState.chestShakes + 1) % 31; mgLiveSet(m, 1, c + 8 * MgState.chestShakes); }, "", !shut || !canShake)
      );
      g.append(box);
    }
    container.append(g);
  } else if (m.control === "pokeys") {
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(4, 1fr)";
    for (let k = 0; k < 4; k++) {
      const v = st[`pseg${k}`] || 0, left = v & 127, mine = !!(v & 128);
      g.append(mgBtn(`${mgHeroName(k)}<small>${left} segs${mine ? " · GROWING" : ""}</small>`, () => mgLiveSet(m, 0, k), mine ? "primary on" : "primary"));
    }
    container.append(g);
  } else if (m.control === "countdown") {
    const bits = (st.npan0 || 0) | ((st.npan1 || 0) << 8) | (((st.npan2 || 0) & 3) << 16), me = st.nbow ?? 15;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(3, 1fr)";
    for (let i = 0; i < 9; i++) {
      const v = (bits >> (i * 2)) & 3, here = (me & 15) === i;
      g.append(mgBtn(`${here ? "YOU" : "&middot;"}<small>${["gone", "dropping", "low", "ok"][v]}</small>`, () => {}, here ? "primary on" : v > 1 ? "primary" : "", true));
    }
    container.append(g);
  } else if (m.control === "lift") {
    const fl = st.lflags || 0, left = (st.ltime || 0) * 2;
    const h = document.createElement("div"); h.className = "livehead";
    h.textContent = `Floor ${st.lfloor || 0} / 200 · ${Math.floor(left / 60)}:${String(left % 60).padStart(2, "0")} left`;
    const g = document.createElement("div"); g.className = "pick-grid"; g.style.gridTemplateColumns = "repeat(4, 1fr)";
    for (let k = 0; k < 4; k++) g.append(mgBtn(`${mgHeroName(k)}<small>${(st.lalive || 0) & (1 << k) ? "on lift" : "out"}</small>`, () => {}, (st.lalive || 0) & (1 << k) ? "primary" : "", true));
    container.append(h, g);
  } else {
    // Rich controller-driven status card for all direct-pad minigames (Funderwall, Magmagical, Funstacle, Chain Chomp, Goalie, Slime, etc.)
    const d = document.createElement("div"); d.className = "banner win";
    d.innerHTML = `<h3 style="margin:0 0 6px">${m.name || "Bowser Minigame"}</h3><p style="margin:0">${m.how || "Your controller is LIVE!"}</p>`;
    container.append(d);
    const statBits = Object.entries(st).map(([k, v]) => `${k}: ${v}`).join(" · ");
    if (statBits) {
      const sdiv = document.createElement("div"); sdiv.className = "livestat";
      sdiv.textContent = statBits;
      container.append(sdiv);
    }
  }
}

window.BowserMinigames = { renderLiveMinigame, MP7L, MgState, bookSync };
