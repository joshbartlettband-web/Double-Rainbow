// SPDX-License-Identifier: GPL-3.0-only
// The guide's screenshots (landing/guide/), taken from the browser build (the firmware itself, in WebAssembly):
//   node tools/landing/guide_shots.mjs build/emu/melodee.wasm OUT_DIR    -> OUT_DIR/*.raw (240 x 240 RGB565)
// tools/landing/make_guide.py turns them into the PNGs in landing/guide/.
import fs from "fs";
const [wasm, out] = process.argv.slice(2);
const { instance } = await WebAssembly.instantiate(fs.readFileSync(wasm), {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_master(1023); ex.web_boot();
const render = (ms) => { const n = Math.round(ms * 44.1); for (let k = 0; k < n; k += 128) ex.web_render(Math.min(128, n - k)); };
const turn = (role, n) => { for (let i = 0; i < Math.abs(n); i++) { ex.web_enc(role, Math.sign(n)); render(20); } render(150); };
const tap = (b) => { ex.web_buttons(1 << b); render(80); ex.web_buttons(0); render(150); };
const keys = (...k) => ex.web_keys(k.reduce((m, x) => m | 1 << x, 0));
const shot = (name) => fs.writeFileSync(`${out}/${name}.raw`, Buffer.from(new Uint16Array(mem.buffer, ex.web_screen(), 57600).slice().buffer));
const B = { SCL: 1, EDIT: 4, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11 }, EN = { SELECT: 0, ALGO: 1, PRESETS: 2, K1: 3 };
const K = { C: 7, E: 11, G: 14, A: 16, C2: 19 }, BK = { vi: 5, I: 8, V7: 15 };

render(300); shot("splash");
render(1600);
keys(K.C, K.E, K.G); render(450); shot("chord"); keys(); render(1200);   // Vesper, a C chord
turn(EN.K1, 12); render(300); shot("knob"); turn(EN.K1, -12); render(300);
ex.web_buttons(1 << B.EDIT); render(250); shot("edit"); ex.web_buttons(0); render(300);
tap(B.SCL); shot("codex1"); turn(EN.PRESETS, 1); shot("codex2"); turn(EN.PRESETS, 1); shot("codex3"); tap(B.SCL); render(300);
tap(B.PLAY); render(1200);
for (let i = 0; i < 4; i++) { ex.web_buttons(1 << B.REC); render(60); ex.web_buttons(0); render(440); }
render(200); shot("beat"); tap(B.PLAY); render(800);
turn(EN.PRESETS, 1); render(600);                                         // Shard
turn(EN.ALGO, 1); render(300);                                            // WEAVE
keys(BK.vi); render(150); for (const w of [0, 2, 4, 6, 7]) { keys(BK.vi, w); render(70); } render(200); shot("weave"); keys(); render(800);
turn(EN.ALGO, 1); render(300);                                            // CAST
keys(BK.V7); render(200); keys(BK.V7, K.G); render(300); shot("cast"); keys(); render(800);
turn(EN.ALGO, 1); render(2200); shot("scry");                             // SCRY: a question
turn(EN.ALGO, 1); render(1800); shot("trace");                            // TRACE
turn(EN.ALGO, -4); render(300);                                           // SOLO
tap(B.ARP); keys(K.C, K.E, K.G); render(1400); shot("arp"); keys(); render(300);
ex.web_buttons(1 << B.ARP); render(900); ex.web_buttons(0); render(400);   // (held: off)
ex.web_buttons(1 << B.HOME); render(100); turn(EN.ALGO, 1); ex.web_buttons(0); render(300);
turn(EN.PRESETS, 19); turn(EN.ALGO, 1); turn(EN.PRESETS, 1); turn(EN.ALGO, 1); turn(EN.PRESETS, 13); render(300); shot("name");   // S A M
tap(B.HOME); render(300);
turn(EN.PRESETS, 23); render(600); keys(K.E); render(400); shot("doze"); keys(); render(500);
console.log("guide shots:", fs.readdirSync(out).length);
