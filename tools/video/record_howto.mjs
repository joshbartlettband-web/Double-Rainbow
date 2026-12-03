// Double Rainbow, how to play (the guide's video): raw RGB frames (30 fps), a WAV, captions, and on each frame the keys
// held and lit, the buttons held and the knobs just turned, so compose_howto.py can light each control as it is used.
//   node tools/video/record_howto.mjs build/emu/melodee.wasm OUT_DIR [NARRATION_DIR]   then compose_howto.py in OUT_DIR
// With NARRATION_DIR (tools/video/narrate.py's output), a scene shorter than its spoken line is stretched to fit it,
// and the narration's start times go into captions.json for mix_narration.py.
// Played on the browser build, as a player would (after record_tour.mjs): SCRY is answered and TRACE followed by
// pressing the keys the firmware asks for, so the screen shows what the firmware did. The chapters follow
// landing/guide/.
import fs from "fs";
const [wasmPath, out, narrDir] = process.argv.slice(2);
const SAID = narrDir ? JSON.parse(fs.readFileSync(`${narrDir}/narration.json`, "utf8")).lengths_ms : [];
const SAY_AT = 400, SAY_TAIL = 1300;                                // a line starts this long into its scene, and the
                                                                    // scene lasts at least this long after it ends
const B = { FX: 0, SCL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 };
const EN = { SELECT: 0, ALGO: 1, PRESETS: 2, K1: 3, K2: 4, K3: 5, K4: 6 };
const K = { F3: 0, G3: 2, A3: 4, B3: 6, C: 7, D: 9, E: 11, F: 12, G: 14, A: 16, B: 18, C2: 19, D2: 21, E2: 23, F2: 24, G2: 26 };
const BK = { IV: 1, V: 3, vi: 5, I: 8, ii: 10, IVmaj7: 13, V7: 15, vi7: 17, Imaj7: 20, ii7: 22, iv: 25 };
const { instance } = await WebAssembly.instantiate(fs.readFileSync(wasmPath), {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_master(1023); ex.web_boot();
let keysNow = 0, btnNow = 0, nowMs = 0;
const turned = {};                                                  // encoder role -> when it last moved (ms)
const setKeys = (m) => { keysNow = m; ex.web_keys(m); };
const setBtn = (m) => { btnNow = m; ex.web_buttons(m); };
const enc = (r, d) => { turned[r] = nowMs; ex.web_enc(r, d); };
const ev = [], watchers = [], cap = [], cues = [], arrows = [];
const at = (t, f) => ev.push([t, f]);
const C = (t, chapter, title, sub) => cap.push([t, chapter, title, sub]);
const CUE = 1100;                                                   // a control glows this long before it is used
const note = (t, k, len) => { at(t, () => setKeys(1 << k)); at(t + len, () => setKeys(0)); };
const hold = (t, keys, len) => { at(t, () => setKeys(keys.reduce((a, k) => a | (1 << k), 0))); at(t + len, () => setKeys(0)); };
const tap = (t, b, len = 220) => { cues.push([t - CUE, t + len + 500, "b", b, "PRESS"]); at(t, () => setBtn(1 << b)); at(t + len, () => setBtn(0)); };
const press = (t, b, len) => { cues.push([t - CUE, t + len + 300, "b", b, "HOLD"]); at(t, () => setBtn(1 << b)); at(t + len, () => setBtn(0)); };
const tapq = (t, b, len = 160) => { at(t, () => setBtn(1 << b)); at(t + len, () => setBtn(0)); };   // (no cue: a quick repeat)
// a knob turned n detents (+ to the right, clockwise), gap ms apart; its rainbow arrow shows from the cue to just after
const turn = (t, r, n, gap = 260) => {
  arrows.push([t - CUE, t + (Math.abs(n) - 1) * gap + 900, r, Math.sign(n)]);
  for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => enc(r, Math.sign(n)));
};
const turnq = (t, r, n, gap = 60) => { for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => enc(r, Math.sign(n))); };
const tune = (t, keys, step) => keys.forEach((k, i) => k !== null && note(t + i * step, k, step - 60));
const watch = (t, f) => at(t, () => watchers.push(f));
const scry = (t, n, think = 1100) => { let done = 0, since = -1; watch(t, (ms) => {
  if (ex.web_dr_scry(6) !== 1) { since = -1; return done >= n; }
  if (since < 0) since = ms;
  if (ms - since >= think) { const k = ex.web_dr_scry(8) - 53; note(ms, k, 260); done++; since = 1e9; }
  return false; }); };
const trace = (t, n, step) => { let done = 0, next = 0; watch(t, (ms) => {
  if (ms < next) return false;
  const k = ex.web_dr_trace(4);
  if (k >= 0) { note(ms, k, step - 90); done++; }
  next = ms + step; return done >= n; }); };

// The scenes, slow enough for a ten-year-old to read each line and watch it happen: a caption, then the control glows
// (CUE), then it is used, then a moment to listen. S(...) starts a scene and returns its start; t moves past it.
let t = 0;
const said = [];                                                    // [when each line starts, its index]
const fit = (ms) => { const i = said.length; said.push([t + SAY_AT, i]); return Math.max(ms, SAID[i] ? SAY_AT + SAID[i] + SAY_TAIL : 0); };
const S = (ch, title, sub, ms) => { C(t, ch, title, sub); const s0 = t; t += fit(ms); return s0; };
const acid = [K.C, K.C, K.C2, K.C, K.D2, K.C, K.G, K.C];
const riff = (s, times) => { for (let r = 0; r < times; r++) tune(s + r * 1700, acid, 210); };
let s;
s = S(0, "How to play Double Rainbow", "on the M-VAVE FM-1, one control at a time", 5000);

// 1. meet a character (Vesper)
s = S(1, "Meet a character", "Switch it on. This is Vesper, a moth. She is a Prophet-5 synth", 7000);
hold(s + 1800, [K.C, K.E, K.G], 1800); hold(s + 4000, [K.A3, K.C, K.E], 2200);
s = S(1, "Meet a character", "Play a few keys. The edge of the hill is the sound, drawn as a wave", 8000);
tune(s + 1500, [K.C, K.E, K.G, K.C2, K.G, K.E, K.C], 600);
s = S(1, "Meet a character", "Turn PRESETS to the right for the next character", 7500);
turn(s + 2200, EN.PRESETS, 1); tune(s + 3600, [K.E2, K.B, K.G, K.E], 380);
s = S(1, "Meet a character", "Turn it to the right again. There are 30 of them", 7000);
turn(s + 2000, EN.PRESETS, 1); note(s + 3400, K.C, 1400);
s = S(1, "Meet a character", "Hold GLO, then turn PRESETS, to jump five at a time", 9000);
press(s + 2000, B.GLO, 2600); turn(s + 3000, EN.PRESETS, 1); note(s + 5600, K.C, 1500);   // (Bog)

// 2. the four knobs (Bog)
s = S(2, "The four knobs", "Bog is a swamp toad. He squelches like a TB-303", 7000);
riff(s + 1500, 3);
s = S(2, "The four knobs", "The four cards on the screen match the four knobs", 7000);
riff(s + 800, 3);
s = S(2, "The four knobs", "Turn KNOB 1, SQUISH, to the right. Hear it open up", 9000);
riff(s + 400, 5); turn(s + 2200, EN.K1, 16, 160);
s = S(2, "The four knobs", "Turn KNOB 2, GOO, to the right too", 8500);
riff(s + 400, 4); turn(s + 2200, EN.K2, 14, 160);
s = S(2, "The four knobs", "Now turn KNOB 1 back to the left", 7500);
riff(s + 400, 4); turn(s + 2200, EN.K1, -12, 160);
s = S(2, "The four knobs", "Hold EDIT to see what the knobs really move", 8500);
press(s + 2000, B.EDIT, 5000);

// 3. the codex
s = S(3, "The codex", "Press SCL to open the codex. Page 1 is the Keeper's ledger", 9500);
tap(s + 2000, B.SCL);
s = S(3, "The codex", "Turn PRESETS to the right for page 2: the real synth", 8500);
turn(s + 2000, EN.PRESETS, 1);
s = S(3, "The codex", "Turn it right again for page 3: something to try", 8000);
turn(s + 2000, EN.PRESETS, 1);
s = S(3, "The codex", "Press SCL again to close it", 5500);
tap(s + 2000, B.SCL);

// 4. beats and tempo
s = S(4, "Beats and tempo", "Press PLAY to start Bog's beat", 7000);
tap(s + 2000, B.PLAY); riff(s + 3600, 2);
s = S(4, "Beats and tempo", "Play along on the keys", 6500);
riff(s + 300, 3);
s = S(4, "Beats and tempo", "Press SEQ to hear the next beat", 8000);
tap(s + 2000, B.SEQ); hold(s + 3600, [K.C, K.E, K.G], 1200); hold(s + 5400, [K.D, K.F, K.A], 1200);
s = S(4, "Beats and tempo", "Tap REC four times, at the speed you want", 8500);
tap(s + 2000, B.REC, 160); for (let i = 1; i < 5; i++) tapq(s + 2000 + i * 650, B.REC);
s = S(4, "Beats and tempo", "The new tempo shows at the top right of the screen", 7000);
hold(s + 800, [K.C, K.E, K.G], 1000); hold(s + 2600, [K.A3, K.C, K.E], 1000); hold(s + 4400, [K.F3, K.A3, K.C], 1000);
s = S(4, "Beats and tempo", "Press PLAY again to stop", 5000);
tap(s + 2000, B.PLAY);

// 5. five ways to play (Shard)
s = S(5, "Five ways to play", "Turn PRESETS to the left to go back to Shard, the glass fox", 8000);
turn(s + 2000, EN.PRESETS, -6, 280); note(s + 6000, K.E2, 900);
s = S(5, "Five ways to play", "Turn ALGORITHM to the right. It changes what the keys do", 7500);
turn(s + 2200, EN.ALGO, 1);
const strum = (s0, bk, step = 90) => { at(s0, () => setKeys(1 << bk)); [0, 2, 4, 6, 7, 9, 11, 12, 14].forEach((w, i) => at(s0 + 300 + i * step, () => setKeys(1 << bk | 1 << w))); at(s0 + 300 + 9 * step + 400, () => setKeys(0)); };
s = S(5, "WEAVE: strum", "Hold a black key to pick a chord, then run a finger along the white keys", 11000);
strum(s + 1800, BK.I); strum(s + 4000, BK.vi); strum(s + 6200, BK.IV); strum(s + 8400, BK.V);
s = S(5, "Five ways to play", "Turn ALGORITHM to the right again for CAST", 6000);
turn(s + 2000, EN.ALGO, 1);
const cast = (s0, bk, tn, len) => { at(s0, () => setKeys(1 << bk)); tn.forEach((k, i) => { at(s0 + 300 + i * len, () => setKeys(1 << bk | 1 << k)); at(s0 + 300 + i * len + len - 80, () => setKeys(1 << bk)); }); at(s0 + 300 + tn.length * len, () => setKeys(0)); };
s = S(5, "CAST: chords under a tune", "Hold a black key for the chord, and play a tune on the white keys", 11000);
cast(s + 1600, BK.Imaj7, [K.E2, K.D2], 600); cast(s + 3200, BK.vi7, [K.C2, K.B], 600); cast(s + 4800, BK.ii7, [K.A, K.C2], 600); cast(s + 6400, BK.V7, [K.B, K.G], 700);
s = S(5, "CAST: chords under a tune", "Turn SELECT to move everything to a new key", 10000);
turn(s + 2000, EN.SELECT, 1); cast(s + 3600, BK.Imaj7, [K.D2, K.B], 600); cast(s + 5400, BK.V7, [K.A, K.F], 700);
turnq(s + 9200, EN.SELECT, -1);
s = S(5, "Five ways to play", "Turn ALGORITHM to the right again for SCRY", 6000);
turn(s + 2000, EN.ALGO, 1);
s = S(5, "SCRY: train your ear", "Listen to the note, then find it on the keys", 9000);
scry(s + 800, 2, 2200);
s = S(5, "SCRY: train your ear", "Get three right in a row and a new one joins", 9000);
scry(s + 200, 2, 2200);
s = S(5, "Five ways to play", "Turn ALGORITHM to the right again for TRACE", 6000);
turn(s + 2000, EN.ALGO, 1);
s = S(5, "TRACE: learn a song", "The next key lights up. Play it, then the next one lights up", 9000);
trace(s + 1500, 10, 700);
s = S(5, "TRACE: learn a song", "Go as slowly as you like. There are 14 songs", 7000);
trace(s + 300, 8, 750);
s = S(5, "Five ways to play", "Turn ALGORITHM to the left, all the way back to SOLO", 7000);
turn(s + 2000, EN.ALGO, -4, 320);

// 6. the arp (Vesper)
s = S(6, "The arp", "Turn PRESETS to the left once, back to Vesper", 6000);
turn(s + 2000, EN.PRESETS, -1);
s = S(6, "The arp", "Press ARP, then hold a chord", 9500);
tap(s + 2000, B.ARP); hold(s + 3200, [K.C, K.E, K.G], 6000);
s = S(6, "The arp", "The arp plays your notes one at a time, in time with the beat", 8000);
hold(s + 300, [K.A3, K.C, K.E], 7000);
s = S(6, "The arp", "Press ARP three more times for the FEEL settings", 9000);
tap(s + 2000, B.ARP); tapq(s + 3800, B.ARP); tapq(s + 5600, B.ARP);
s = S(6, "The arp", "Turn KNOB 2, HUMAN, to the right. Now it plays the way hands do", 11000);
turn(s + 2000, EN.K2, 12, 180); hold(s + 4600, [K.C, K.E, K.G], 6000);
s = S(6, "The arp", "Hold ARP for a second to turn it off", 6500);
press(s + 2000, B.ARP, 1300);

// 7. your name
s = S(7, "Put your name on it", "Hold HOME, then turn ALGORITHM to the right", 8000);
press(s + 2000, B.HOME, 2000); turn(s + 3200, EN.ALGO, 1);
s = S(7, "Put your name on it", "Turn PRESETS to the right to pick a letter", 8500);
turn(s + 2000, EN.PRESETS, 19, 150);
s = S(7, "Put your name on it", "Turn ALGORITHM to the right to go to the next space", 7000);
turn(s + 2000, EN.ALGO, 1);
s = S(7, "Put your name on it", "Then a letter, then a space, until your name is done", 8500);
turnq(s + 1200, EN.PRESETS, 1, 150); turnq(s + 2600, EN.ALGO, 1); turnq(s + 3800, EN.PRESETS, 13, 150);
s = S(7, "Put your name on it", "Press SAVE to keep it. Now the FM-1 says hello when it starts", 7500);
tap(s + 2200, B.SAVE);

// the end card, over Tuppence's beat
turnq(t, EN.PRESETS, 21, 60);                                       // (Tuppence)
tapq(t + 1800, B.PLAY);
C(t, 8, "There's more in the guide", "__END__");
const endLen = fit(10000);
tune(t + 2200, [K.A3, null, K.C, null, K.E, null, K.D, null, K.C, null, K.B3, null, K.C, null, K.E], 420);
tapq(t + endLen - 1400, B.PLAY);
const END = t + endLen;

ev.sort((a, b) => a[0] - b[0]);
const FPS = 30, SPF = 1470, frames = Math.ceil(END / 1000 * FPS);
const raw = fs.openSync(`${out}/frames.rgb`, "w"), pcm = [], state = [];
let e = 0, sorted = ev.length;
const resort = () => { if (ev.length !== sorted) { const rest = ev.splice(e).sort((a, b) => a[0] - b[0]); ev.push(...rest); sorted = ev.length; } };
for (let f = 0; f < frames; f++) {
  const now = f * 1000 / FPS;
  nowMs = now;
  resort();
  while (e < ev.length && ev[e][0] <= now) { ev[e++][1](); resort(); }
  for (let i = watchers.length - 1; i >= 0; i--) if (watchers[i](now)) watchers.splice(i, 1);
  resort();
  for (let k = 0; k < SPF; k += 147) {
    ex.web_render(147);
    const l = new Float32Array(mem.buffer, ex.web_out_l(), 147), r = new Float32Array(mem.buffer, ex.web_out_r(), 147);
    for (let i = 0; i < 147; i++) pcm.push(l[i], r[i]);
  }
  const recent = Object.entries(turned).filter(([, ms]) => now - ms < 450).map(([r]) => +r);
  state.push([keysNow, ex.web_lit_keys(), btnNow, recent]);
  const fb = new Uint16Array(mem.buffer, ex.web_screen(), 240 * 240), b = Buffer.alloc(240 * 240 * 3);
  for (let i = 0; i < fb.length; i++) {
    const v = ((fb[i] & 255) << 8) | (fb[i] >> 8);
    b[i * 3] = ((v >> 11) << 3) | (v >> 13); b[i * 3 + 1] = (((v >> 5) & 63) << 2) | ((v >> 9) & 3); b[i * 3 + 2] = ((v & 31) << 3) | ((v >> 2) & 7);
  }
  fs.writeSync(raw, b);
}
fs.closeSync(raw);
let pk = 0; for (const v of pcm) pk = Math.max(pk, Math.abs(v));
const g = 0.89 / pk, wav = Buffer.alloc(44 + pcm.length * 2);
wav.write("RIFF", 0); wav.writeUInt32LE(36 + pcm.length * 2, 4); wav.write("WAVEfmt ", 8); wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20); wav.writeUInt16LE(2, 22); wav.writeUInt32LE(44100, 24); wav.writeUInt32LE(44100 * 4, 28);
wav.writeUInt16LE(4, 32); wav.writeUInt16LE(16, 34); wav.write("data", 36); wav.writeUInt32LE(pcm.length * 2, 40);
pcm.forEach((v, i) => wav.writeInt16LE(Math.max(-32767, Math.min(32767, Math.round(v * g * 32767))), 44 + i * 2));
fs.writeFileSync(`${out}/audio.wav`, wav);
fs.writeFileSync(`${out}/captions.json`, JSON.stringify({ fps: FPS, frames, captions: cap, state, cues, arrows, said }));
console.log(`frames ${frames}, audio ${(pcm.length / 2 / 44100).toFixed(1)} s, peak ${pk.toFixed(3)} (gain ${g.toFixed(2)})`);
console.log(`char ${ex.web_dr_char()}, scry streak ${ex.web_dr_scry(2)}, trace pos ${ex.web_dr_trace(1)}`);
