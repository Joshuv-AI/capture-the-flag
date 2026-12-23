#!/usr/bin/env python3
"""Structural comparison: sim framebuffer renders vs design mockups.

The mockups are HTML page screenshots (752x660) with the 320x240
landscape device screen embedded in the page; the sim renders the
real UI at 240x320 portrait. A pixel diff is meaningless across that
gap, so this compares STRUCTURE only:

  1. crop the mockup to the bounding box of pixels that differ from
     the page background (corner pixel) — the device screen is the
     dominant non-background element on those pages;
  2. rotate the sim portrait render 90 degrees to landscape;
  3. reduce both to a 16x12 grid of mean luminance, normalize, and
     report the Pearson correlation plus the fraction of grid cells
     whose "ink" (darkness vs the image's own mean) agrees in sign.

Correlation near 1 = same coarse layout. This catches a missing
header, a missing grid, a blank screen — not colors, not text.
"""
import sys
from PIL import Image
import numpy as np

SHOTS = "/tmp/ctf-sim-adv/shots"
MOCK = "/home/hatch/workspace/esp32-firmware-project/design-mockups"
PAIRS = [
    ("blue", f"{MOCK}/screen-07-7-blue-team-app-grid.png"),
    ("feed", f"{MOCK}/screen-08-8-live-detection-feed.png"),
    ("atm", f"{MOCK}/screen-17-atm-malware-wall.png"),
    ("fpv", f"{MOCK}/screen-20-fpv-watch.png"),
]
GRID = (16, 12)  # cols, rows


def crop_to_content(img: Image.Image) -> Image.Image:
    g = np.asarray(img.convert("L"), dtype=np.int16)
    bg = int(g[0, 0])
    mask = np.abs(g - bg) > 24
    ys, xs = np.where(mask)
    if len(xs) == 0:
        return img
    y0, y1 = ys.min(), ys.max() + 1
    # The page puts a caption ("7 - BLUE TEAM APP GRID") below the
    # screen panel, separated by a band of pure background. Cut at the
    # first >=20-row all-background gap below the content start so the
    # caption does not stretch the crop.
    row_has = mask.any(axis=1)
    gap = 0
    for y in range(y0, y1):
        if row_has[y]:
            gap = 0
        else:
            gap += 1
            if gap >= 20:
                y1 = y - gap + 1
                break
    return img.crop((xs.min(), y0, xs.max() + 1, y1))


def grid_lum(img: Image.Image) -> np.ndarray:
    small = img.convert("L").resize(GRID, Image.BILINEAR)
    a = np.asarray(small, dtype=np.float64)
    return (a - a.mean()) / (a.std() + 1e-9)


def main() -> int:
    print(f"{'pair':6s} {'corr':>7s} {'ink-agree':>10s}  verdict")
    for name, mock_path in PAIRS:
        sim = Image.open(f"{SHOTS}/{name}.png").rotate(-90, expand=True)  # -> 320x240 landscape
        mock = crop_to_content(Image.open(mock_path))
        a = grid_lum(sim).ravel()
        b = grid_lum(mock).ravel()
        corr = float(np.corrcoef(a, b)[0, 1])
        agree = float(np.mean((a > 0) == (b > 0)))
        # Polarity-insensitive variant: the design targets are dark-
        # theme, the scaffold UI is light-theme, so raw correlation is
        # expected near zero or negative even for identical layouts.
        # |corr| answers the narrower question "same coarse shapes,
        # ignoring which side is dark".
        verdict = ("STRUCTURE MATCH" if corr > 0.5 else
                   "weak" if corr > 0.25 else "STRUCTURE DIFFERS")
        print(f"       |corr| (polarity-blind) = {abs(corr):.3f}")
        print(f"{name:6s} {corr:7.3f} {agree:10.2f}  {verdict}")
    print("\nnot compared: splash, home, red — their mockups exist only inside")
    print("the composite sheets (mockups.png), no individual screen files.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
