// Prüft den Taktsprung (Shift + Jog) des SZ-Mappings mit einer nachgebauten Engine.
const fs = require("fs"), vm = require("vm"), assert = require("assert");
const calls = [];
let scratching = false, clock = 1000;
const ctx = {
    engine: {
        setValue: (g, k, v) => calls.push([g, k, v]),
        isScratching: () => scratching,
        scratchTick: (d, v) => calls.push(["scratchTick", d, v]),
        scratchEnable: (d) => { scratching = true; calls.push(["scratchEnable", d]); },
        scratchDisable: (d) => { scratching = false; calls.push(["scratchDisable", d]); },
    },
    Date: { now: () => clock }, Math, print: () => {},
};
vm.createContext(ctx);
vm.runInContext(fs.readFileSync(process.argv[2], "utf8") + "\nthis.P = PioneerDDJSX;", ctx);
const P = ctx.P;
P.channelGroups = {"[Channel1]": 0, "[Channel2]": 1, "[Channel3]": 2, "[Channel4]": 3};
P.scratchMode = [true, true, true, true];
P.scratchSettings = {jogResolution: 2048, vinylSpeed: 33.3, alpha: 0.125, beta: 0.004};
const tick = (fn, group, delta) => { clock += 5; P[fn](0, 0, 0x40 + delta, 0, group); };
const jumps = () => calls.filter(c => c[1] === "beatjump");

// 1. Eine Achtel-Umdrehung vorwärts (256 Ticks) = genau ein Sprung um +4 Beats.
for (let i = 0; i < 255; i++) tick("jogPlatterTickShift", "[Channel1]", 1);
assert.strictEqual(jumps().length, 0, "vor 256 Ticks darf nichts springen");
tick("jogPlatterTickShift", "[Channel1]", 1);
assert.deepStrictEqual(jumps(), [["[Channel1]", "beatjump", 4]]);

// 2. Weiterdrehen: jede weitere Achtel-Umdrehung ein weiterer Takt.
for (let i = 0; i < 512; i++) tick("jogPlatterTickShift", "[Channel1]", 1);
assert.strictEqual(jumps().length, 3);
assert.ok(jumps().every(c => c[2] === 4));

// 3. Rückwärts über den Außenring, anderes Deck, größere Schritte pro Nachricht.
calls.length = 0;
for (let i = 0; i < 64; i++) tick("jogRingTickShift", "[Channel3]", -4);
assert.deepStrictEqual(jumps(), [["[Channel3]", "beatjump", -4]]);

// 4. Ein sehr großer Schritt in einer Nachricht wird ein Sprung über mehrere Takte.
calls.length = 0; clock += 1000;
P.barJumpFromJog("[Channel2]", 600);
assert.deepStrictEqual(jumps(), [["[Channel2]", "beatjump", 8]]);

// 5. Nach einer Pause zählt die Drehung neu (kein Sprung durch alte Reste).
calls.length = 0; clock += 1000;
for (let i = 0; i < 200; i++) tick("jogPlatterTickShift", "[Channel4]", 1);
clock += 1000;
for (let i = 0; i < 200; i++) tick("jogPlatterTickShift", "[Channel4]", 1);
assert.strictEqual(jumps().length, 0);

// 6. Platte mit Shift anfassen (Note 0x67) hält das Deck nicht an; Loslassen beendet Scratch.
calls.length = 0;
P.jogTouch(0, 0x67, 0x7F, 0x90, "[Channel1]");
assert.strictEqual(scratching, false, "Shift-Touch darf kein Scratch starten");
P.jogTouch(0, 0x36, 0x7F, 0x90, "[Channel1]");
assert.strictEqual(scratching, true, "normaler Touch startet Scratch wie bisher");
tick("jogPlatterTickShift", "[Channel1]", 300);
assert.strictEqual(jumps().length, 0, "beim Scratchen wird nicht gesprungen");
P.jogTouch(0, 0x67, 0x00, 0x90, "[Channel1]");
assert.strictEqual(scratching, false);

// 7. Ohne Shift bleibt das Jogwheel beim Anschieben (Control "jog").
calls.length = 0;
tick("jogRingTick", "[Channel1]", 5);
assert.strictEqual(calls[0][1], "jog");

// 8. Abgeschaltet verhält sich Shift + Jog wie im Original (10-fach anschieben).
calls.length = 0; P.shiftJogBarJump = false;
tick("jogRingTickShift", "[Channel1]", 5);
assert.deepStrictEqual(calls[0], ["[Channel1]", "jog", 10]);
console.log("alle 8 Prüfungen bestanden");
