#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Double Rainbow's own sounds for the CZ-1 and PROPHET engines, written for this project (no one else's tone data):

  CZ_TONES      16 native CZ-1 tones, set as a CZ programmer would on the panel (rates and levels 0..99, SUS, END)
                and encoded as firmware/src/cz_legacy.h lcz_sx_encode does. Glint's TONE knob steps through them,
                Flitter plays ACCORDION, and the full Melodee has them as its CZ-1 presets and default BANK A.
  P5_PROGRAMS   PROPHET programs, field by field on top of prophet_patch.c p5_patch_init: VESPER (as dr.c makes
                her), HERMIT's brass and HOLLOW's flute. The full Melodee has them as its PROPHET presets and the
                first slots of its native collection.

tools/gen_cz1_factory.py and tools/gen_prophet_factory.py turn them into build/gen headers; this file is the source.
  python3 tools/own_sounds.py        checks every tone and program and prints them
"""

# ---- CZ-1 ----------------------------------------------------------------------------------------------------
# Panel values, as the CZ-1 EDIT pages show them (firmware/src/cz_edit.h). Waves: SAW SQUARE PULSE NULL DBLSINE
# SAWPULSE MULTISIN PULSE2. Windows: OFF SAWDN TRIANGLE TRAPEZ. LINE: LINE1 LINE2 1+2 1+1 (1+1: line 2 plays line 1
# a second time, 1+2: line 2 its own values). An envelope is [(rate, level), ...] up to END (whose level is 0), and
# SUS the step it holds at while the key is down.
WAVES = ["SAW", "SQUARE", "PULSE", "NULL", "DBLSINE", "SAWPULSE", "MULTISIN", "PULSE2"]
WINDOWS = ["OFF", "SAWDN", "TRIANGLE", "TRAPEZ"]
LINES = ["LINE1", "LINE2", "1+2", "1+1"]
VWAVES = ["TRI", "SAWUP", "SAWDN", "SQR"]


def line(wave, wave2=None, window="OFF", level=15, dca=None, dcw=None, dco=None, ka=0, kw=0):
    return {"wave": wave, "wave2": wave2, "window": window, "level": level, "ka": ka, "kw": kw,
            "dca": dca or ([(99, 99), (60, 0)], 0), "dcw": dcw or ([(99, 0), (99, 0)], 8), "dco": dco or ([(99, 0)], 8)}


def tone(name, l1, l2=None, lines="1+1", oct=1, fine=0, note=0, down=False, vib=("TRI", 0, 0, 0), mod="OFF"):
    """vib: (wave, delay, rate, depth) 0..99; oct: 0 down, 1 normal, 2 up; fine 0..60 and note 0..47 detune line 2
    (up, or down with down=True)"""
    return {"name": name, "l1": l1, "l2": l2 or l1, "lines": lines, "oct": oct, "fine": fine, "note": note,
            "down": down, "vib": vib, "mod": mod}


CZ_TONES = [
    # Bright brass: two saws a little apart, the wave opening fast as the note speaks, then settling back
    tone("BRASS", line("SAW", dca=([(78, 99), (55, 99), (40, 0)], 1), dcw=([(76, 94), (52, 86), (40, 0)], 1), kw=2),
         line("SAW", dca=([(76, 99), (55, 98), (40, 0)], 1), dcw=([(74, 99), (52, 92), (40, 0)], 1), kw=2),
         lines="1+2", note=12, down=True, fine=3, vib=("TRI", 40, 52, 8)),
    # Strings: slow to come in and slow to go, saw and a darker saw on line 2, a vibrato after a moment
    tone("STRINGS", line("SAW", dca=([(48, 99), (40, 95), (46, 0)], 1), dcw=([(46, 48), (40, 44), (44, 0)], 1), kw=3),
         line("SAW", dca=([(44, 99), (40, 92), (44, 0)], 1), dcw=([(44, 36), (40, 32), (44, 0)], 1), kw=3),
         lines="1+2", fine=7, vib=("TRI", 50, 46, 12)),
    # Bass: an octave down, a pluck in the wave that closes quickly to a round tone
    tone("BASS", line("SAW", dca=([(96, 99), (60, 86), (78, 0)], 1), dcw=([(96, 74), (70, 22), (80, 0)], 1)),
         oct=0, fine=2),
    # Electric piano: a double sine bell on top of a soft tone, both fading while the key is held
    tone("E.PIANO", line("DBLSINE", dca=([(92, 99), (50, 70), (44, 0)], 8), dcw=([(90, 60), (66, 8), (60, 0)], 8), kw=2),
         line("SAW", dca=([(90, 92), (42, 66), (44, 0)], 8), dcw=([(90, 12), (60, 4), (60, 0)], 8)),
         lines="1+2", fine=3),
    # Clav: a thin pulse plucked hard, short
    tone("CLAV", line("PULSE", dca=([(99, 99), (62, 60), (80, 0)], 8), dcw=([(99, 88), (70, 30), (80, 0)], 8), kw=2),
         fine=2),
    # Organ: square and double sine together, on and off like a switch
    tone("ORGAN", line("SQUARE", "DBLSINE", dca=([(97, 99), (90, 0)], 0), dcw=([(99, 42), (90, 0)], 0)),
         line("SAW", dca=([(97, 90), (90, 0)], 0), dcw=([(99, 20), (90, 0)], 0)), lines="1+2", fine=1, note=0,
         oct=2),
    # Accordion: two square reeds tuned a little apart so they beat, the bellows quick to fill
    tone("ACCORDION", line("SAW", dca=([(80, 88), (70, 86), (99, 0)], 1), dcw=([(82, 99), (66, 96), (99, 0)], 1)),
         line("SQUARE", dca=([(80, 74), (70, 72), (99, 0)], 1), dcw=([(82, 94), (66, 90), (99, 0)], 1)),
         lines="1+2", fine=10, mod="NOISE"),
    # Flute: nearly a sine, breathed in, a late vibrato
    tone("FLUTE", line("SAW", dca=([(70, 99), (50, 94), (66, 0)], 1), dcw=([(72, 22), (50, 12), (66, 0)], 1)),
         fine=1, vib=("TRI", 44, 54, 10), oct=2),
    # Choir: the resonant wave through a triangle window, slow, with a wide vibrato
    tone("CHOIR", line("MULTISIN", window="TRIANGLE", dca=([(46, 99), (40, 94), (48, 0)], 1),
                       dcw=([(44, 40), (36, 30), (48, 0)], 1)),
         fine=8, vib=("TRI", 30, 44, 16)),
    # Music box: a high double sine plucked, ringing down
    tone("MUSIC BOX", line("DBLSINE", dca=([(99, 99), (46, 0)], 8), dcw=([(99, 50), (60, 0)], 8)),
         line("SAW", dca=([(99, 80), (40, 0)], 8), dcw=([(99, 8), (60, 0)], 8)), lines="1+2", oct=2, note=0, fine=4),
    # Bells: line 2 an octave and a fifth up, ring-modulated against line 1, a long ring
    tone("BELLS", line("SAW", dca=([(99, 99), (40, 0)], 8), dcw=([(99, 30), (50, 0)], 8)),
         line("SAW", dca=([(99, 99), (36, 0)], 8), dcw=([(99, 20), (50, 0)], 8)), lines="1+2", note=7, mod="RING"),
    # Marimba: a wooden knock, short
    tone("MARIMBA", line("DBLSINE", dca=([(99, 99), (58, 0)], 8), dcw=([(99, 30), (78, 0)], 8), ka=3), fine=0),
    # Lead: the saw-pulse wide open, a vibrato
    tone("LEAD", line("SAWPULSE", dca=([(90, 99), (70, 96), (72, 0)], 1), dcw=([(90, 80), (60, 70), (70, 0)], 1)),
         fine=6, vib=("TRI", 36, 58, 12)),
    # Sweep: the resonance swept up and back down while the key is held
    tone("SWEEP", line("MULTISIN", window="SAWDN", dca=([(56, 99), (40, 94), (50, 0)], 1),
                       dcw=([(40, 90), (34, 10), (34, 70), (50, 0)], 8)),
         fine=6),
    # Sitar: a buzzing saw-pulse that keeps ringing, its wave closing slowly
    tone("SITAR", line("SAWPULSE", dca=([(99, 99), (44, 50), (44, 0)], 8), dcw=([(99, 90), (40, 30), (50, 0)], 8)),
         line("SAW", dca=([(99, 80), (44, 40), (44, 0)], 8), dcw=([(99, 60), (40, 20), (50, 0)], 8)),
         lines="1+2", fine=5),
    # Harp: plucked, a little bright, ringing
    tone("HARP", line("SAW", dca=([(99, 99), (48, 0)], 8), dcw=([(99, 50), (60, 6), (70, 0)], 8), ka=2), fine=2),
]


def lcz_sx_rate(e, a):
    return a * 127 // 99 if e == 0 else 8 + a * 119 // 99 if e == 1 else a * 119 // 99


def lcz_sx_level(e, a):
    return a + (4 if a > 63 else 0) if e == 0 else a * 127 // 99 if e == 1 else a + 28 if a else 0


def lcz_sx_vdata(n, kind):
    group = 0 if n < 32 else (n - 16) // 16
    step = 1 << group
    if kind == 1:
        start = [0x20, 0x460, 0x8e0, 0x11e0, 0x23e0, 0x47e0]
        return start[group] + 32 * step * (n - (16 + 16 * group if group else 0))
    v = (n - 16 - 16 * group) * step + ((17 << group) - 1) if group else n
    return (0x300 if n == 99 else v + step) if kind == 2 else v


def cz_encode(t):
    """firmware/src/cz_legacy.h lcz_sx_encode(native=1), from the panel values above"""
    d = bytearray(144)
    ln = LINES.index(t["lines"])
    d[0] = (3 if ln == 2 else 2 if ln == 3 else ln) | (2 if t["oct"] == 0 else 1 if t["oct"] == 2 else 0) << 2
    d[1] = 1 if t["down"] else 0
    f = t["fine"]
    d[2] = ((f + ((f - 1) // 15 if f else 0)) << 2) & 255
    d[3] = t["note"]
    vw, vdel, vrate, vdep = t["vib"]
    d[4] = [8, 4, 32, 2][VWAVES.index(vw)]
    for j, val in enumerate((vdel, vrate, vdep)):
        v = lcz_sx_vdata(val, j)
        d[5 + j * 3], d[6 + j * 3], d[7 + j * 3] = val, v & 255, v >> 8 & 255
    ka_t, kw_t = [0, 8, 17, 26, 36, 47, 58, 69, 82, 95], [0, 31, 44, 57, 70, 83, 96, 111, 146, 255]
    mod = {"OFF": 0, "RING": 1, "NOISE": 2}[t["mod"]]
    for li, key in enumerate(("l1", "l2")):
        L, o = t[key], 71 if li else 14
        w1, w2 = WAVES.index(L["wave"]), (WAVES.index(L["wave2"]) + 1 if L["wave2"] else 0)
        win, m = WINDOWS.index(L["window"]), 0 if li else mod
        d[o] = w1 << 5 | ((w2 - 1) << 2 | 2 if w2 else 0) | win >> 2
        d[o + 1] = (win & 3) << 6 | (4 if m == 1 else 3 if m == 2 else 0) << 3
        d[o + 2] = L["ka"] | (15 - L["level"]) << 4
        d[o + 3] = ka_t[L["ka"]]
        d[o + 4] = L["kw"]
        d[o + 5] = kw_t[L["kw"]]
        for e, env in ((0, "dco"), (1, "dcw"), (2, "dca")):
            steps, sus = L[env]
            end = len(steps) - 1
            off = o + (6 if e == 2 else 23 if e == 1 else 40)
            d[off] = end                                   # (velocity: none, the FM-1's keys have one velocity)
            prev = 0
            for j in range(8):
                r, lv = steps[j] if j < len(steps) else (0, 0)
                d[off + 1 + 2 * j] = lcz_sx_rate(e, r) | (128 if lv < prev else 0)
                d[off + 2 + 2 * j] = lcz_sx_level(e, lv) | (128 if sus == j else 0)
                prev = lv
    d[128:144] = t["name"].ljust(16).encode()[:16]
    return bytes(d)


def cz_valid(b):
    """firmware/src/cz_patch.h cz_patch_valid"""
    if (b[0] & 0xF0) or (b[0] >> 2) > 2 or b[1] > 1 or (b[2] & 3) or b[3] > 47:
        return False
    for off in (0, 57):
        if (b[16 + off] & 15) > 9 or (b[16 + off] >> 4) > 14 or b[18 + off] > 9:
            return False
    return not any(b[e] & 8 for e in (54, 37, 20, 111, 94, 77))


def cz_check(t):
    for key in ("l1", "l2"):
        L = t[key]
        for env in ("dca", "dcw", "dco"):
            steps, sus = L[env]
            if not 1 <= len(steps) <= 8 or steps[-1][1] != 0 or not (sus == 8 or sus < len(steps) - 1):
                raise SystemExit(f"{t['name']}: {key} {env}: up to 8 steps, the last (END) at level 0, SUS before it")
            if any(not (0 <= r <= 99 and 0 <= lv <= 99) for r, lv in steps):
                raise SystemExit(f"{t['name']}: {key} {env}: rates and levels 0..99")
    if len(t["name"]) > 12 or not t["name"].isascii():
        raise SystemExit(f"{t['name']}: a name of 12 characters at most (the preset list shows 12)")
    b = cz_encode(t)
    if not cz_valid(b):
        raise SystemExit(f"{t['name']}: not a valid native tone")
    return b


def cz_tones():
    return [cz_check(t) for t in CZ_TONES]


# ---- PROPHET ---------------------------------------------------------------------------------------------------
# Field numbers as firmware/src/prophet_patch.c numbers them
P5 = {n: i for i, n in enumerate((
    "FREQ_A", "FREQ_B", "FINE_B", "SAW_A", "PULSE_A", "SAW_B", "TRI_B", "PULSE_B", "PW_A", "PW_B",
    "SYNC", "LOW_B", "KEY_B", "GLIDE", "LEVEL_A", "LEVEL_B", "NOISE", "CUTOFF", "RESONANCE", "KEY_FILTER", "FILTER_REV",
    "LFO_RATE", "LFO_INITIAL", "LFO_SAW", "LFO_TRI", "LFO_PULSE", "WHEEL_MIX", "WHEEL_FREQ_A", "WHEEL_FREQ_B",
    "WHEEL_PW_A", "WHEEL_PW_B", "WHEEL_FILTER", "POLY_ENV", "POLY_B", "POLY_FREQ", "POLY_PW", "POLY_FILTER", "VINTAGE",
    "PRESS_FILTER", "PRESS_LFO", "ENV_FILTER", "VEL_FILTER", "VEL_AMP", "ATTACK_FILTER", "ATTACK_AMP", "DECAY_FILTER",
    "DECAY_AMP", "SUSTAIN_FILTER", "SUSTAIN_AMP", "RELEASE_FILTER", "RELEASE_AMP", "RELEASE_ON", "UNISON",
    "UNISON_COUNT", "UNISON_DETUNE"))}
P5.update(NAME=65, BEND=86, RETRIGGER=87)
P5_RAW, P5_NAME_LEN = 133, 20

P5_PROGRAMS = [
    # Vesper's, as dr.c dr_vesper_program sets it (kept there too: she is made in code)
    ("VESPER", dict(LEVEL_A=120, CUTOFF=70, FREQ_A=24, FREQ_B=24, FINE_B=18, SAW_A=1, SAW_B=1, PULSE_B=1, PW_A=64,
                    PW_B=76, KEY_B=1, LEVEL_B=104, NOISE=6, RESONANCE=20, KEY_FILTER=1, FILTER_REV=0, LFO_RATE=66,
                    LFO_TRI=1, WHEEL_FREQ_A=1, WHEEL_FREQ_B=1, VEL_FILTER=1, VEL_AMP=1, ENV_FILTER=40,
                    ATTACK_FILTER=40, DECAY_FILTER=74, SUSTAIN_FILTER=62, RELEASE_FILTER=84, ATTACK_AMP=36,
                    DECAY_AMP=100, SUSTAIN_AMP=118, RELEASE_AMP=88, RELEASE_ON=1, UNISON_COUNT=5, BEND=2)),
    # Hermit's horn: two saws a few cents apart through the Curtis filter, the filter envelope blowing it open and
    # settling to a held brightness, the amplifier quick and full. His knobs set the cutoff, the envelope amount, the
    # attacks, the resonance and the vintage drift.
    ("HERMIT", dict(SAW_A=1, SAW_B=1, FREQ_A=0, FREQ_B=48, FINE_B=6, KEY_B=1, LEVEL_A=29, LEVEL_B=36,
                    CUTOFF=30, RESONANCE=8, KEY_FILTER=1, FILTER_REV=1, ENV_FILTER=86, ATTACK_FILTER=30,
                    DECAY_FILTER=64, SUSTAIN_FILTER=70, RELEASE_FILTER=96, ATTACK_AMP=14, DECAY_AMP=64,
                    SUSTAIN_AMP=120, RELEASE_AMP=98, RELEASE_ON=1, LFO_RATE=70, LFO_TRI=1, LFO_INITIAL=4,
                    WHEEL_FREQ_A=1, WHEEL_FREQ_B=1, VEL_FILTER=1, VINTAGE=60, UNISON_COUNT=5, BEND=2)),
    # Hollow's flute: oscillator B's triangle with a little of A's narrow pulse, a breath of noise, the filter
    # following the keys, a soft attack and a slow vibrato. His knobs set the noise, resonance, cutoff and attack.
    ("HOLLOW", dict(SAW_A=0, PULSE_A=1, PW_A=64, SAW_B=1, FREQ_A=24, FREQ_B=24, FINE_B=4, KEY_B=1, LEVEL_A=6,
                    LEVEL_B=38, NOISE=30, CUTOFF=60, RESONANCE=30, KEY_FILTER=1, FILTER_REV=1, ENV_FILTER=10,
                    ATTACK_FILTER=40, DECAY_FILTER=60, SUSTAIN_FILTER=100, RELEASE_FILTER=50, ATTACK_AMP=34,
                    DECAY_AMP=60, SUSTAIN_AMP=124, RELEASE_AMP=82, RELEASE_ON=1, LFO_RATE=60, LFO_TRI=1,
                    LFO_INITIAL=10, WHEEL_FREQ_A=1, WHEEL_FREQ_B=1, VINTAGE=20, UNISON_COUNT=5, BEND=2)),
]


def p5_init():
    """firmware/src/prophet_patch.c p5_patch_init"""
    r = bytearray(P5_RAW)
    r[P5["FREQ_A"]] = r[P5["FREQ_B"]] = 24
    r[P5["SAW_A"]] = r[P5["KEY_B"]] = 1
    r[P5["PW_A"]] = r[P5["PW_B"]] = 64
    r[P5["LEVEL_A"]] = r[P5["CUTOFF"]] = 127
    r[P5["FILTER_REV"]] = 1
    r[P5["DECAY_FILTER"]] = r[P5["DECAY_AMP"]] = 60
    r[P5["SUSTAIN_FILTER"]] = r[P5["SUSTAIN_AMP"]] = 127
    r[P5["RELEASE_FILTER"]] = r[P5["RELEASE_AMP"]] = 35
    r[P5["RELEASE_ON"]] = 1
    r[P5["UNISON_COUNT"]] = 5
    return r


# (field: highest value, as prophet_edit.h P5_PANEL allows)
P5_MAX = {**{k: 127 for k in P5}, **{k: 1 for k in (
    "SAW_A", "PULSE_A", "SAW_B", "TRI_B", "PULSE_B", "SYNC", "LOW_B", "KEY_B", "LFO_SAW", "LFO_TRI", "LFO_PULSE",
    "WHEEL_FREQ_A", "WHEEL_FREQ_B", "WHEEL_PW_A", "WHEEL_PW_B", "WHEEL_FILTER", "POLY_FREQ", "POLY_PW",
    "POLY_FILTER", "PRESS_FILTER", "PRESS_LFO", "VEL_FILTER", "VEL_AMP", "RELEASE_ON", "UNISON", "FILTER_REV")},
    "KEY_FILTER": 2, "UNISON_COUNT": 5, "UNISON_DETUNE": 7, "BEND": 11, "RETRIGGER": 3}


def p5_programs():
    """[(name, raw 133 bytes)], each p5_patch_init's, then its own fields and its name"""
    out = []
    for name, fields in P5_PROGRAMS:
        r = p5_init()
        for k, v in fields.items():
            if k not in P5 or not 0 <= v <= P5_MAX[k]:
                raise SystemExit(f"{name}: {k}={v} is not a PROPHET field in its range")
            r[P5[k]] = v
        if len(name) > P5_NAME_LEN or not name.isascii():
            raise SystemExit(f"{name}: a name of 20 characters at most")
        r[P5["NAME"]:P5["NAME"] + P5_NAME_LEN] = name.ljust(P5_NAME_LEN).encode()
        out.append((name, bytes(r)))
    return out


if __name__ == "__main__":
    for t, b in zip(CZ_TONES, cz_tones()):
        print(f"CZ-1     {t['name']:<12} {b[:16].hex()}")
    for name, r in p5_programs():
        print(f"PROPHET  {name:<12} {r[:20].hex()}")
