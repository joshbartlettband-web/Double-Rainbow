// Double Rainbow, how to play (the guide's video): raw RGB frames (30 fps), a WAV, captions, and on each frame the keys
// held and lit, the buttons held and the knobs just turned, so compose_howto.py can light each control as it is used.
//   node tools/video/record_howto.mjs build/emu/melodee.wasm OUT_DIR   then compose_howto.py in OUT_DIR
// Played on the browser build, as a player would (after record_tour.mjs): SCRY is answered and TRACE followed by
// pressing the keys the firmware asks for, so the screen shows what the firmware did. The chapters follow
// landing/guide/.
import fs from "fs";
const [wasmPath, out] = process.argv.slice(2);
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
const ev = [], watchers = [], cap = [];
const at = (t, f) => ev.push([t, f]);
const C = (t, chapter, title, sub) => cap.push([t, chapter, title, sub]);
const note = (t, k, len) => { at(t, () => setKeys(1 << k)); at(t + len, () => setKeys(0)); };
const hold = (t, keys, len) => { at(t, () => setKeys(keys.reduce((a, k) => a | (1 << k), 0))); at(t + len, () => setKeys(0)); };
const tap = (t, b, len = 160) => { at(t, () => setBtn(1 << b)); at(t + len, () => setBtn(0)); };
const press = (t, b, len) => { at(t, () => setBtn(1 << b)); at(t + len, () => setBtn(0)); };
const turn = (t, r, n, gap = 160) => { for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => enc(r, Math.sign(n))); };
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

// 0. the title, over the moonbow
C(0, 0, "How to play Double Rainbow", "on the M-VAVE FM-1, one control at a time");
// 1. meet a character
let t = 3600;
C(t, 1, "Meet a character", "Switch it on. This is Vesper, a moth, and she's a Prophet-5");
hold(t + 900, [K.C, K.E, K.G], 1500); hold(t + 2500, [K.A3, K.C, K.E], 1500);
C(t + 4300, 1, "Meet a character", "The edge of the hill is the sound, drawn as a wave");
tune(t + 4600, [K.C, K.E, K.G, K.C2, K.G, K.E], 330);
C(t + 7000, 1, "Meet a character", "Turn PRESETS for the next character. There are 30");
turn(t + 7400, EN.PRESETS, 1); tune(t + 8000, [K.E2, K.B, K.G, K.E], 260);
turn(t + 9300, EN.PRESETS, 1); note(t + 9900, K.C, 700);
C(t + 11000, 1, "Meet a character", "Hold GLO while you turn it to jump five at a time");
press(t + 11300, B.GLO, 900); turn(t + 11700, EN.PRESETS, 1);
t += 13200;                                                          // (Bog, the swamp toad)
// 2. the knobs and EDIT
C(t, 2, "The four knobs", "Bog, a swamp toad, squelches like a TB-303. His knobs fit him");
const acid = [K.C, K.C, K.C2, K.C, K.D2, K.C, K.G, K.C];
for (let r = 0; r < 4; r++) tune(t + 600 + r * 1650, acid, 200);
turn(t + 1400, EN.K1, 18, 70);
C(t + 3200, 2, "The four knobs", "KNOB 1 is SQUISH. KNOB 2 is GOO");
turn(t + 3500, EN.K2, 16, 70); turn(t + 5200, EN.K1, -12, 70);
C(t + 6800, 2, "The four knobs", "Hold EDIT to see what they really move: CUTOFF, RESO");
press(t + 7100, B.EDIT, 2600);
t += 10200;
// 3. the codex
C(t, 3, "The codex", "SCL opens it. Page 1 is the Keeper's ledger");
tap(t + 300, B.SCL);
C(t + 3000, 3, "The codex", "PRESETS turns the page: the real synth, then something to try");
turn(t + 3300, EN.PRESETS, 1); turn(t + 5600, EN.PRESETS, 1);
C(t + 7800, 3, "The codex", "SCL again closes it");
tap(t + 8100, B.SCL);
t += 9000;
// 4. beats and tempo
C(t, 4, "Beats and tempo", "PLAY starts the character's beat. Play along");
tap(t + 300, B.PLAY);
for (let r = 0; r < 2; r++) tune(t + 900 + r * 1650, acid, 200);
C(t + 4400, 4, "Beats and tempo", "SEQ switches to the next beat");
tap(t + 4700, B.SEQ);
hold(t + 5400, [K.C, K.E, K.G], 700); hold(t + 6300, [K.D, K.F, K.A], 700);
C(t + 7400, 4, "Beats and tempo", "Tap REC at the speed you want. The tempo shows at the top");
for (let i = 0; i < 5; i++) tap(t + 7800 + i * 400, B.REC, 120);
hold(t + 10200, [K.C, K.E, K.G], 500); hold(t + 10900, [K.A3, K.C, K.E], 500);
tap(t + 11900, B.PLAY);
t += 12600;
// 5. the spellbook: ALGORITHM
turn(t, EN.PRESETS, -6, 110);                                       // (Shard, the glass fox)
C(t, 5, "Five ways to play", "ALGORITHM changes what the keys do");
turn(t + 1400, EN.ALGO, 1);
C(t + 1800, 5, "WEAVE: strum", "A black key picks a chord. Run a finger along the white keys");
const strum = (s, bk, step = 60) => { at(s, () => setKeys(1 << bk)); [0, 2, 4, 6, 7, 9, 11, 12, 14].forEach((w, i) => at(s + 150 + i * step, () => setKeys(1 << bk | 1 << w))); at(s + 150 + 9 * step + 250, () => setKeys(0)); };
strum(t + 2300, BK.I); strum(t + 3400, BK.vi); strum(t + 4500, BK.IV); strum(t + 5600, BK.V);
turn(t + 7000, EN.ALGO, 1);
C(t + 7200, 5, "CAST: chords under a tune", "Hold a black key for the chord, play the tune on white keys");
const cast = (s, bk, tn, len) => { at(s, () => setKeys(1 << bk)); tn.forEach((k, i) => { at(s + 200 + i * len, () => setKeys(1 << bk | 1 << k)); at(s + 200 + i * len + len - 60, () => setKeys(1 << bk)); }); at(s + 200 + tn.length * len, () => setKeys(0)); };
cast(t + 7700, BK.Imaj7, [K.E2, K.D2], 400); cast(t + 8700, BK.vi7, [K.C2, K.B], 400); cast(t + 9700, BK.ii7, [K.A, K.C2], 400); cast(t + 10700, BK.V7, [K.B, K.G], 450);
C(t + 12000, 5, "CAST: chords under a tune", "SELECT moves everything to a new key");
turn(t + 12300, EN.SELECT, 1);
cast(t + 12800, BK.Imaj7, [K.D2, K.B], 400); cast(t + 13800, BK.V7, [K.A, K.F], 450);
turn(t + 15200, EN.SELECT, -1);
turn(t + 15600, EN.ALGO, 1);
C(t + 15800, 5, "SCRY: train your ear", "Hear a note, then find it. Three right and a new one joins");
scry(t + 16400, 3);
t += 24500;
turn(t, EN.ALGO, 1);
C(t, 5, "TRACE: learn a song", "The next key lights up. Play it, at your own speed");
trace(t + 900, 12, 380);
t += 6400;
turn(t, EN.ALGO, -4, 90);
// 6. the arp
turn(t + 500, EN.PRESETS, -1);                                      // (Vesper)
C(t + 500, 6, "The arp", "ARP plays the notes you hold, in a pattern, on the beat");
tap(t + 1300, B.ARP);
hold(t + 1800, [K.C, K.E, K.G], 3400);
C(t + 5400, 6, "The arp", "Press ARP again for more settings, four at a time");
tap(t + 5700, B.ARP); tap(t + 6500, B.ARP); tap(t + 7300, B.ARP);
C(t + 8000, 6, "The arp", "HUMAN makes it play the way hands do");
turn(t + 8200, EN.K2, 12, 70);
hold(t + 9200, [K.A3, K.C, K.E], 3000);
C(t + 12500, 6, "The arp", "Hold ARP for a second to turn it off");
press(t + 12800, B.ARP, 1000);
t += 14400;
// 7. your name
C(t, 7, "Put your name on it", "Hold HOME and turn ALGORITHM");
press(t + 400, B.HOME, 900); turn(t + 800, EN.ALGO, 1);
C(t + 2000, 7, "Put your name on it", "PRESETS picks a letter. ALGORITHM moves to the next space");
turn(t + 2400, EN.PRESETS, 19, 70); turn(t + 4000, EN.ALGO, 1); turn(t + 4400, EN.PRESETS, 1); turn(t + 5000, EN.ALGO, 1);
turn(t + 5400, EN.PRESETS, 13, 70);
C(t + 6800, 7, "Put your name on it", "SAVE keeps it. Now the FM-1 says hello when it starts");
tap(t + 7600, B.SAVE);
t += 9600;
// the end card, over Tuppence's beat
turn(t, EN.PRESETS, 21, 60);                                        // (Tuppence)
tap(t + 1800, B.PLAY);
C(t, 8, "There's more in the guide", "__END__");
tune(t + 2200, [K.A3, null, K.C, null, K.E, null, K.D, null, K.C, null, K.B3, null, K.C, null, K.E], 420);
tap(t + 8600, B.PLAY);
const END = t + 10000;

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
fs.writeFileSync(`${out}/captions.json`, JSON.stringify({ fps: FPS, frames, captions: cap, state }));
console.log(`frames ${frames}, audio ${(pcm.length / 2 / 44100).toFixed(1)} s, peak ${pk.toFixed(3)} (gain ${g.toFixed(2)})`);
console.log(`char ${ex.web_dr_char()}, scry streak ${ex.web_dr_scry(2)}, trace pos ${ex.web_dr_trace(1)}`);
