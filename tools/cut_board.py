#!/usr/bin/env python3
"""Cuts a plugin's bitmaps out of its brand board.

A board is one generated picture of the whole look - logo, wordmark,
background, knob, slider, small parts, palette. Every board puts those in
different places, so WHERE they are is a small JSON file next to the board
(Assets/brand/board.json in each plugin); HOW each kind is cut is here,
shared by the family. A new board is a new JSON and one command.

  python3 -m venv /tmp/v && /tmp/v/bin/pip install pillow numpy
  /tmp/v/bin/python cut_board.py Assets/brand/board.json            # cut everything
  /tmp/v/bin/python cut_board.py Assets/brand/board.json --grid g.png  # the board with a coordinate grid
  /tmp/v/bin/python cut_board.py Assets/brand/board.json --measure  # the knob's geometry, for saads::Brand

Coordinates. "box" is in PREVIEW units: the board scaled to `preview_width`
wide (2000 by default) - read them off --grid. Everything inside a box
(paint-outs, centres, crops, a bezel) is in PIXELS of the cut, at the board
scaled to `sheet_width` wide.

Kinds:

  keyed   art on a dark ground (a logo, lettering): the ground keyed out by
          colour-to-alpha, so glows and edges keep their softness.
          {box, height}
  panel   an opaque picture (a background): {box, inset, size: [w, h]}
  knob    a knob body with its ring and pointer PAINTED OUT - the plugin
          draws those live, so the knob can move.
          {box, size, paint_out: [[x0, x1, y0, y1], ...], bezel: [cx, cy, r]}
          (bezel optional: fitted from the knob's top edge when absent)
  thumbs  slider thumbs on a dark track, keyed off the track.
          {box, track_sample: [x0, x1, y0, y1], half, size,
           thumbs: {name: [cx, cy], ...}}   -> "<name>" with %s = the thumb's name
  icon    a round-cornered app icon on a light board: {box, crop: [x0, y0, x1, y1], size}

Nothing that moves is baked in. A pointer in a picture can only point one way.
"""
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter


# --------------------------------------------------------------------------
def to_array(img):
    return np.asarray(img.convert("RGB")).astype(np.float64) / 255.0


def to_image(rgba):
    return Image.fromarray((np.clip(rgba, 0.0, 1.0) * 255.0 + 0.5).astype(np.uint8), "RGBA")


def colour_to_alpha(rgb, bg, floor=0.10, lighten_only=False):
    """GIMP's colour-to-alpha: the least alpha that explains each pixel as
    some colour laid over `bg`. Glows and antialiased edges come out as
    partial alpha, not a dark fringe. Anything below `floor` is noise in
    the background (the render is grainy) and is cut to clear. For gold
    on black, `lighten_only` ignores pixels darker than the background:
    they are grain, not ink, and would key in as dark specks."""
    bg = np.asarray(bg, dtype=np.float64)
    up = np.where(rgb > bg, (rgb - bg) / np.maximum(1.0 - bg, 1e-6), 0.0)
    down = np.where(rgb < bg, (bg - rgb) / np.maximum(bg, 1e-6), 0.0)
    if lighten_only:
        down = np.zeros_like(down)
        rgb = np.maximum(rgb, bg)
    a = np.max(np.maximum(up, down), axis=2)
    a2 = np.clip((a - floor) / (1.0 - floor), 0.0, 1.0)
    colour = np.where(a[..., None] > 1e-6, (rgb - bg) / np.maximum(a[..., None], 1e-6) + bg, bg)
    return np.dstack([np.clip(colour, 0.0, 1.0), a2])


def corner_colour(rgb, n=40):
    corners = np.concatenate([rgb[:n, :n].reshape(-1, 3), rgb[:n, -n:].reshape(-1, 3),
                              rgb[-n:, :n].reshape(-1, 3), rgb[-n:, -n:].reshape(-1, 3)])
    return np.median(corners, axis=0)


def trim(img, pad=8):
    x0, y0, x1, y1 = img.getchannel("A").point(lambda v: 255 if v > 6 else 0).getbbox()
    return img.crop((max(0, x0 - pad), max(0, y0 - pad),
                     min(img.width, x1 + pad), min(img.height, y1 + pad)))


def circle_fit(xs, ys):
    A = np.c_[2 * xs, 2 * ys, np.ones(len(xs))]
    c = np.linalg.lstsq(A, xs ** 2 + ys ** 2, rcond=None)[0]
    return c[0], c[1], float(np.sqrt(c[2] + c[0] ** 2 + c[1] ** 2))


# --------------------------------------------------------------------------
class Board:
    def __init__(self, config_path):
        self.path = Path(config_path)
        self.cfg = json.loads(self.path.read_text())
        base = self.path.parent
        self.sheet_width = float(self.cfg.get("sheet_width", 6144))
        self.preview_width = float(self.cfg.get("preview_width", 2000))
        sheet = Image.open(base / self.cfg["sheet"]).convert("RGB")
        if sheet.width != int(self.sheet_width):
            sheet = sheet.resize((int(self.sheet_width), int(self.sheet_width * sheet.height / sheet.width)),
                                 Image.LANCZOS)
        self.sheet = sheet
        self.k = self.sheet_width / self.preview_width
        self.out = (base / self.cfg.get("out", ".")).resolve()

    def cut(self, box):
        return self.sheet.crop(tuple(int(round(v * self.k)) for v in box))

    # ---- the kinds ---------------------------------------------------------
    def keyed(self, a):
        rgb = to_array(self.cut(a["box"]))
        img = trim(to_image(colour_to_alpha(rgb, corner_colour(rgb), floor=a.get("floor", 0.06),
                                            lighten_only=True)))
        h = a.get("height")
        if h:
            img = img.resize((round(img.width * h / img.height), h), Image.LANCZOS)
        img.save(self.out / a["name"])

    def panel(self, a):
        img = self.cut(a["box"])
        i = a.get("inset", 0)
        img = img.crop((i, i, img.width - i, img.height - i))
        # A touch of blur takes the render's grain off before the downsize.
        img = img.filter(ImageFilter.GaussianBlur(a.get("blur", 0.8))).resize(tuple(a["size"]), Image.LANCZOS)
        img.convert("RGB").save(self.out / a["name"], quality=92, subsampling=0)

    def bezel(self, a, src):
        if "bezel" in a:
            return a["bezel"]
        # Fit the knob's top edge: dark knob on a lighter board, upper half
        # only (the bottom is in its own shadow).
        lum = src.mean(axis=2)
        h, w = lum.shape
        cx0, cy0 = w / 2, h / 2
        pts = []
        for ang in np.linspace(-170, -10, 33):
            t = np.deg2rad(ang)
            for rr in range(int(min(w, h) / 2) - 2, 10, -1):
                x, y = int(round(cx0 + rr * np.cos(t))), int(round(cy0 + rr * np.sin(t)))
                if 0 <= x < w and 0 <= y < h and lum[y, x] < 0.25:
                    pts.append((x, y))
                    break
        p = np.array(pts, float)
        return circle_fit(p[:, 0], p[:, 1])

    def knob_body(self, a):
        src = to_array(self.cut(a["box"]))
        cx, cy, R = self.bezel(a, src)
        rgb = src.copy()

        # The pointer, the end dot, anything else that is the VALUE and not
        # the knob: filled across, row by row, from the columns either side.
        for x0, x1, y0, y1 in a.get("paint_out", []):
            for y in range(y0, y1):
                left, right = rgb[y, x0 - 1].copy(), rgb[y, x1 + 1].copy()
                for x in range(x0, x1 + 1):
                    t = (x - x0 + 1) / (x1 - x0 + 2)
                    rgb[y, x] = left * (1 - t) + right * t

        # The ring's colour: every warm pixel is pulled to the neutral dark
        # of the groove, by how warm it is.
        warm = np.clip((rgb[..., 0] - rgb[..., 2] - 0.01) / 0.10, 0.0, 1.0)[..., None]
        lum = rgb.mean(axis=2, keepdims=True)
        groove = np.array(a.get("groove", [0.055, 0.066, 0.086])) * np.clip(lum / 0.12, 0.35, 1.2)
        rgb = rgb * (1 - warm) + groove * warm

        # Cut to the bezel, antialiased over a pixel; the bezel then fills
        # the square exactly (radius = size / 2).
        half = int(np.ceil(R)) + 2
        x0, y0 = int(round(cx)) - half, int(round(cy)) - half
        sq = rgb[y0:y0 + 2 * half, x0:x0 + 2 * half]
        yy, xx = np.mgrid[0:2 * half, 0:2 * half]
        d = np.hypot(xx + x0 + 0.5 - cx, yy + y0 + 0.5 - cy)
        alpha = np.clip(R - d + 0.5, 0.0, 1.0)
        img = to_image(np.dstack([sq, alpha]))
        size = a.get("size", 320)
        s = size * (2 * half) / (2 * R)
        img = img.resize((round(s), round(s)), Image.LANCZOS)
        off = (img.width - size) // 2
        img.crop((off, off, off + size, off + size)).save(self.out / a["name"])

    def thumbs(self, a):
        rgb = to_array(self.cut(a["box"]))
        x0, x1, y0, y1 = a["track_sample"]
        track_bg = np.median(rgb[y0:y1, x0:x1].reshape(-1, 3), axis=0)
        h = a.get("half", 78)
        for name, (cx, cy) in a["thumbs"].items():
            sub = rgb[cy - h:cy + h, cx - h:cx + h]
            rgba = colour_to_alpha(sub, track_bg, floor=0.06)
            yy, xx = np.mgrid[-h:h, -h:h] + 0.5
            diamond = np.abs(xx) + np.abs(yy)
            rgba[..., 3] *= np.clip((h * 0.98 - diamond) / (h * 0.25), 0.0, 1.0)
            # The track's centre line would key in as a faint stripe: hide
            # the columns it runs in, outside the thumb itself.
            stripe = (np.abs(xx) < 6) & (diamond > a.get("stripe_from", round(h * 0.846)))
            rgba[..., 3] = np.where(stripe, 0.0, rgba[..., 3])
            size = a.get("size", 96)
            to_image(rgba).resize((size, size), Image.LANCZOS).save(self.out / (a["name"] % name))

    def icon(self, a):
        img = self.cut(a["box"])
        if "crop" in a:
            img = img.crop(tuple(a["crop"]))
        rgb = to_array(img)
        h, w = rgb.shape[:2]
        yy, xx = np.mgrid[0:h, 0:w] + 0.5
        r = a.get("corner", 0.22) * min(w, h)
        inset = a.get("inset", 1.5)
        qx = np.clip(np.abs(xx - w / 2) - (w / 2 - inset - r), 0.0, None)
        qy = np.clip(np.abs(yy - h / 2) - (h / 2 - inset - r), 0.0, None)
        alpha = np.clip(r - np.hypot(qx, qy) + 0.5, 0.0, 1.0)
        size = a.get("size", 512)
        to_image(np.dstack([rgb, alpha])).resize((size, size), Image.LANCZOS).save(self.out / a["name"])

    # ---- commands ----------------------------------------------------------
    def cut_all(self):
        self.out.mkdir(parents=True, exist_ok=True)
        kinds = { "keyed": self.keyed, "panel": self.panel, "knob": self.knob_body,
                  "thumbs": self.thumbs, "icon": self.icon }
        for a in self.cfg["assets"]:
            kinds[a["kind"]](a)
        for p in sorted(self.out.glob("*.*")):
            print(p.name, Image.open(p).size)

    def grid(self, out_path, step=50):
        img = self.sheet.resize((int(self.preview_width), int(self.preview_width * self.sheet.height / self.sheet.width)),
                                Image.LANCZOS)
        d = ImageDraw.Draw(img)
        for x in range(0, img.width, step):
            d.line([(x, 0), (x, img.height)], fill=(255, 0, 255) if x % 250 == 0 else (120, 0, 120), width=1)
            if x % 250 == 0: d.text((x + 2, 2), str(x), fill=(255, 255, 0))
        for y in range(0, img.height, step):
            d.line([(0, y), (img.width, y)], fill=(255, 0, 255) if y % 250 == 0 else (120, 0, 120), width=1)
            if y % 250 == 0: d.text((2, y + 2), str(y), fill=(255, 255, 0))
        for a in self.cfg.get("assets", []):
            d.rectangle(a["box"], outline=(0, 255, 0), width=2)
            d.text((a["box"][0] + 3, a["box"][1] + 3), a["name"], fill=(0, 255, 0))
        img.save(out_path)
        print("wrote", out_path)

    def measure(self):
        """Where the ring and the pointer sit on each knob, as the fractions
        saads::Brand wants: the ring is fitted to the knob's warm (lit)
        pixels in the groove."""
        for a in self.cfg["assets"]:
            if a["kind"] != "knob":
                continue
            src = to_array(self.cut(a["box"]))
            cx, cy, R = self.bezel(a, src)
            warm = src[..., 0] - src[..., 2]
            ys, xs = np.nonzero(warm > 0.1)
            dist = np.hypot(xs - cx, ys - cy)
            sel = (dist > 0.7 * R) & (dist < 0.95 * R)
            print(f"{a['name']}: bezel ({cx:.2f}, {cy:.2f}) r {R:.2f}")
            if sel.sum() > 50:
                rx, ry, rr = circle_fit(xs[sel].astype(float), ys[sel].astype(float))
                width = np.std(dist[sel]) * 2.0
                print(f"  brand.ringRadius = {rr / R:.3f}f;   // ring centre off the bezel's by "
                      f"({rx - cx:+.1f}, {ry - cy:+.1f}) px")
                print(f"  brand.ringWidth  = {width / R:.3f}f;")
            else:
                print("  no lit ring found (is the knob's gold painted out already?)")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    board = Board(sys.argv[1])
    if "--grid" in sys.argv:
        board.grid(sys.argv[sys.argv.index("--grid") + 1])
    elif "--measure" in sys.argv:
        board.measure()
    else:
        board.cut_all()


if __name__ == "__main__":
    main()
