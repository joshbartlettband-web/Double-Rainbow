# The how-to video's compositor: run in the folder record_howto.mjs wrote to (frames.rgb, audio.wav, captions.json).
#   python3 compose_howto.py video DEVICE.png OUT.mp4        the video (ffmpeg)
#   python3 compose_howto.py still DEVICE.png FRAME OUT.png   one frame, to check
# DEVICE.png: the browser version's FM-1 (web/emu/index.html, wide, switched on, 2x), as tools/landing/make_guide.py
# takes it. The FM-1's live screen goes in its screen; the controls light up gold as they are used, the keys held glow
# and the keys the firmware lights (TRACE, SCRY's hints) get a teal ring. In Double Rainbow's colors.
import json, pathlib, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
FONT = str(pathlib.Path(__file__).resolve().parents[2] / "assets" / "fonts" / "InterTight[wght].ttf")
def font(size, w):
    f = ImageFont.truetype(FONT, size); f.set_variation_by_name(w); return f
W, H = 1080, 1350
BG, PANEL, INK, SOFT, DIM = (16, 11, 34), (38, 26, 62), (246, 234, 210), (210, 196, 226), (156, 140, 184)
GOLD, TEAL = (255, 205, 96), (63, 224, 197)
BOW = [(160, 112, 230), (100, 150, 236), (120, 206, 140), (240, 214, 120), (240, 160, 96), (232, 96, 104)]
T1, T2, T3, TK = font(60, b"ExtraBold"), font(36, b"Medium"), font(28, b"SemiBold"), font(26, b"Bold")
CHAPTERS = ["", "Meet a character", "The four knobs", "The codex", "Beats and tempo", "Five ways to play", "The arp",
            "Your name", ""]
GUIDE = "joshbartlettband-web.github.io/Double-Rainbow/guide"

# the panel, in web/emu/index.html's units (LAYOUTS.wide, 1000 x 624)
DX0, DY0, K = 100, 762, 0.88                   # where the FM-1 sits in the frame, and its scale
SCR_Y = 262                                    # the screen at 2x above it, big enough to read on a phone
GX, GY, GW, GH, GDX, GDY = 582, 174, 54, 48, 63, 62
BTN = {1: (GX + GDX, GY), 4: (GX + 4 * GDX, GY), 5: (GX + 5 * GDX, GY), 6: (GX, GY + GDY), 7: (GX + GDX, GY + GDY),
       8: (GX + 2 * GDX, GY + GDY), 9: (GX + 3 * GDX, GY + GDY), 10: (GX + 4 * GDX, GY + GDY), 11: (GX + 5 * GDX, GY + GDY)}
OCT = {12: (60, 258, 90, 34), 13: (170, 258, 90, 34)}
KNOB = {0: (215, 100, 24), 1: (215, 205, 24), 2: (105, 205, 24), 3: (610, 100, 22), 4: (714, 100, 22), 5: (818, 100, 22),
        6: (922, 100, 22)}
WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]
BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25]
BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]
PITCH, KW, KH = (928 - 24) / 16, (928 - 24) / 16 * 0.78, 256 * 0.425
KEYS = {k: (36 + 12 + (i + 0.5) * PITCH, 332 + 256 * 0.75) for i, k in enumerate(WHITE)}
KEYS.update({k: (36 + 12 + (a + 1) * PITCH, 332 + 256 * 0.25) for k, a in zip(BLACK, BLACK_AFTER)})

def P(x, y): return DX0 + x * K, DY0 + y * K

meta = json.load(open("captions.json")); caps = meta["captions"]; fps = meta["fps"]; n = meta["frames"]; ST = meta["state"]

def wrap(d, text, f, width):
    words, lines, cur = text.split(), [], ""
    for w in words:
        t = (cur + " " + w).strip()
        if d.textlength(t, font=f) <= width: cur = t
        else: lines.append(cur); cur = w
    return lines + ([cur] if cur else [])

def base(device):
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    for i, c in enumerate(BOW):
        d.rectangle([i * W // 6, 0, (i + 1) * W // 6, 12], fill=c)
    dev = Image.open(device).convert("RGB")
    im.paste(dev.resize((round(1000 * K), round(624 * K)), Image.LANCZOS), (DX0, DY0))
    d.rounded_rectangle([W // 2 - 252, SCR_Y - 12, W // 2 + 252, SCR_Y + 492], 22, fill=(11, 11, 12))
    d.text((W // 2, H - 24), "The guide: " + GUIDE, font=T3, fill=TEAL, anchor="mm")
    return im

def fade(c, a, bg=BG): return tuple(round(bg[i] + (c[i] - bg[i]) * a) for i in range(3))

def frames(device, start=0, stop=None):
    BASE = base(device)
    raw = open("frames.rgb", "rb"); raw.seek(start * 240 * 240 * 3)
    cur = caps[0]
    for f in range(start, stop or n):
        t = f * 1000 / fps
        for c in caps:
            if c[0] <= t: cur = c
        a = min(1.0, (t - cur[0]) / 250)
        im = BASE.copy()
        frame = Image.frombytes("RGB", (240, 240), raw.read(240 * 240 * 3))
        im.paste(frame.resize((480, 480), Image.NEAREST), (W // 2 - 240, SCR_Y))
        im.paste(frame.resize((round(240 * K), round(240 * K)), Image.LANCZOS), tuple(round(v) for v in P(300, 52)))
        d = ImageDraw.Draw(im, "RGBA")
        held, lit, btn, turned = ST[f]
        for k, (x, y) in KEYS.items():                          # the keys: held gold, lit by the firmware teal
            x0, y0 = P(x - KW / 2, y - KH / 2); x1, y1 = P(x + KW / 2, y + KH / 2)
            if (held >> k) & 1:
                d.rounded_rectangle([x0, y0, x1, y1], KW * K / 2, fill=(255, 205, 96, 150), outline=GOLD, width=4)
            elif (lit >> k) & 1:
                d.rounded_rectangle([x0, y0, x1, y1], KW * K / 2, outline=TEAL, width=4)
        for b, (x, y) in BTN.items():                           # the buttons held
            if (btn >> b) & 1:
                d.rounded_rectangle([*P(x - 4, y - 4), *P(x + GW + 4, y + GH + 4)], 12, fill=(255, 205, 96, 70), outline=GOLD, width=5)
        for b, (x, y, w, h) in OCT.items():
            if (btn >> b) & 1:
                d.rounded_rectangle([*P(x - 4, y - 4), *P(x + w + 4, y + h + 4)], 12, fill=(255, 205, 96, 70), outline=GOLD, width=5)
        for r in turned:                                        # the knobs just turned
            if r in KNOB:
                x, y, rr = KNOB[r]
                d.ellipse([*P(x - rr - 9, y - rr - 9), *P(x + rr + 9, y + rr + 9)], outline=GOLD, width=6)
                d.ellipse([*P(x - rr - 9, y - rr - 9), *P(x + rr + 9, y + rr + 9)], fill=(255, 205, 96, 50))
        ch, title, sub = cur[1], cur[2], cur[3]
        if 1 <= ch <= 7:
            d.text((W // 2, 50), f"{ch} OF 7   ·   {CHAPTERS[ch].upper()}", font=TK, fill=fade(TEAL, a), anchor="mm")
        if sub == "__END__":
            ov = Image.new("RGBA", (W, H - 220), (16, 11, 34, int(225 * a))); im.paste(ov, (0, 220), ov)
            d = ImageDraw.Draw(im)
            d.text((W // 2, 110), title, font=T1, fill=fade(GOLD, a), anchor="mm")
            d.text((W // 2, 176), "the codex clues, the cheat sheet, the full synth", font=T2, fill=fade(SOFT, a), anchor="mm")
            d.text((W // 2, 222), "underneath, and what to do if something goes wrong", font=T2, fill=fade(SOFT, a), anchor="mm")
            cy = 640
            d.text((W // 2, cy - 90), "Read the guide", font=T1, fill=fade(INK, a), anchor="mm")
            d.text((W // 2, cy - 10), GUIDE, font=T3, fill=fade(TEAL, a), anchor="mm")
            d.text((W // 2, cy + 70), "Free, for the M-VAVE FM-1. It runs in your browser too.", font=T3, fill=fade(SOFT, a), anchor="mm")
        else:
            d.text((W // 2, 110), title, font=T1, fill=fade(GOLD, a), anchor="mm")
            for i, line in enumerate(wrap(d, sub, T2, W - 100)[:2]):
                d.text((W // 2, 176 + i * 44), line, font=T2, fill=fade(SOFT, a), anchor="mm")
        yield im

mode = sys.argv[1]
if mode == "video":
    ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
                           "-r", str(fps), "-i", "-", "-i", "audio.wav", "-c:v", "libx264", "-preset", "slow", "-crf", "20",
                           "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "160k", "-shortest", "-movflags", "+faststart",
                           sys.argv[3] if len(sys.argv) > 3 else "how-to-play.mp4"], stdin=subprocess.PIPE)
    for im in frames(sys.argv[2]):
        ff.stdin.write(im.tobytes())
    ff.stdin.close(); ff.wait()
elif mode == "still":
    next(frames(sys.argv[2], start=int(sys.argv[3]), stop=int(sys.argv[3]) + 1)).save(sys.argv[4])
