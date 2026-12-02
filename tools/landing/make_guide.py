#!/usr/bin/env python3
"""The guide's pictures (landing/guide/), from the firmware itself:
  node tools/landing/guide_shots.mjs build/emu/melodee.wasm RAW_DIR     the screens, as the FM-1 draws them
  DEVICE.png                                                          the browser version's FM-1 (web/emu/index.html,
                                                                      switched on, wide, at 2x), a screenshot of #device
  python3 tools/landing/make_guide.py RAW_DIR DEVICE.png
writes screen-NAME.png (480 x 480, pixels kept sharp) and panel.png (the FM-1 with a numbered badge on every control
Double Rainbow uses, FX, ENV and LFO dimmed; the numbers are the guide's list)."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "landing"))
from make_landing import screen  # noqa: E402

OUT = ROOT / "landing" / "guide"
FONT = str(ROOT / "assets" / "fonts" / "InterTight[wght].ttf")
GOLD, INK = (255, 205, 96), (16, 11, 34)
GX, GY, GW, GH, DX, DY = 582, 174, 54, 48, 63, 62          # web/emu/index.html LAYOUTS.wide: the button grid


def btn(col, row):
    return GX + col * DX + GW / 2, GY + row * DY + GH / 2


def panel(device):
    im = Image.open(device).convert("RGB")
    k = im.width / 1000                                     # the panel's viewBox is 1000 wide
    f = ImageFont.truetype(FONT, int(15 * k))
    f.set_variation_by_axes([800])
    d = ImageDraw.Draw(im, "RGBA")
    for c in (0, 2, 3):                                     # FX, ENV, LFO: not used in Double Rainbow
        x, y = btn(c, 0)
        d.rounded_rectangle([(x - GW / 2) * k, (y - GH / 2) * k, (x + GW / 2) * k, (y + GH / 2) * k], 6 * k,
                            fill=(16, 11, 34, 190))
    marks = [(1, (135, 175)), (2, (500, 460)), (3, (766, 48)), (4, (245, 175)), (5, (245, 70)), (6, (135, 70)),
             (7, (160, 249))] + [(8 + i, (x + 22, y - 20)) for i, (x, y) in
                                 enumerate([btn(1, 0), btn(4, 0), btn(5, 0)] + [btn(c, 1) for c in range(6)])]
    for n, (x, y) in marks:
        r = 11 * k
        d.ellipse([x * k - r, y * k - r, x * k + r, y * k + r], fill=GOLD, outline=INK, width=int(1.5 * k))
        d.text((x * k, y * k + 1), str(n), font=f, fill=INK, anchor="mm")
    d.line([(600 * k, 74 * k), (932 * k, 74 * k)], fill=GOLD, width=int(2 * k))   # the four knobs, one badge
    im = im.resize((1400, round(im.height * 1400 / im.width)), Image.LANCZOS)
    im.save(OUT / "panel.png", optimize=True)


def main():
    raw, device = Path(sys.argv[1]), sys.argv[2]
    OUT.mkdir(parents=True, exist_ok=True)
    for r in sorted(raw.glob("*.raw")):
        screen(r).resize((480, 480), Image.NEAREST).save(OUT / f"screen-{r.stem}.png", optimize=True)
    panel(device)
    print(f"guide: {len(list(raw.glob('*.raw')))} screens and panel.png -> {OUT}")


if __name__ == "__main__":
    main()
