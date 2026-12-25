#!/usr/bin/env python3
"""Menu art. make_art.py COVER TITLE_FRAMES_DIR OUT_DIR

COVER: the game's cover (en.wikipedia.org/wiki/File:40_Winks_cover_art.jpg).
TITLE_FRAMES_DIR: PNG shots, 960x720, of the title screen, taken in an N64
emulator over several seconds: the sparkles over the logo differ between them.
Writes icon.png (48x48, the cover's art) and banner.png (256x128, the title
screen's logo cut out, given depth and a shadow)."""
import glob, sys
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as nd

cover, frames, out = sys.argv[1:4]

# Icon: the square of the cover right of the platform badge, above its name bar.
c = Image.open(cover).convert("RGB")
k = c.width / 715
icon = c.crop([round(v * k) for v in (158, 4, 704, 550)]).resize((48, 48), Image.LANCZOS)
icon.filter(ImageFilter.UnsharpMask(0.6, 70, 0)).save(f"{out}/icon.png")

# Logo: the bright value of each pixel over the frames is the one without sparkle.
a = np.stack([np.asarray(Image.open(f).convert("RGB")) for f in sorted(glob.glob(frames + "/*.png"))])
box = (190, 30, 770, 440)
logo = np.percentile(a[:, box[1]:box[3], box[0]:box[2]], 88, axis=0)
hi, lo = logo.max(2), logo.min(2)
mask = (hi > 95) & (hi - lo > 70)
mask = nd.binary_closing(np.pad(mask, 12), iterations=5)[12:-12, 12:-12]
lab, _ = nd.label(mask)
mask = nd.binary_fill_holes(lab == 1 + np.argmax(np.bincount(lab.ravel())[1:]))
mask = nd.binary_opening(mask, iterations=3)
alpha = Image.fromarray((mask * 255).astype("uint8")).filter(ImageFilter.GaussianBlur(1.6)).point(lambda v: max(0, min(255, (v - 90) * 3)))
face = Image.fromarray(logo.astype("uint8")).filter(ImageFilter.MedianFilter(3)).convert("RGBA")
face.putalpha(alpha)
face = face.crop(alpha.getbbox())

# Drawn at 4x: an outline, a side running down and right, the face, a shadow.
S, W, H = 4, 256 * 4, 128 * 4
h = 111 * S
face = face.resize((round(face.width * h / face.height), h), Image.LANCZOS)
canvas = Image.new("RGBA", (W, H))
x, y, depth = (W - face.width) // 2 - 8, 8, 22
solid = face.getchannel("A")
def stamp(shape, dx, dy, rgb):
    canvas.paste(Image.new("RGBA", shape.size, rgb + (255,)), (x + dx, y + dy), shape)
shadow = Image.new("L", (W, H))
shadow.paste(solid.point(lambda v: v * 150 // 255), (x + depth + 6, y + depth + 8))
canvas.putalpha(shadow.filter(ImageFilter.GaussianBlur(9)))
fat = Image.new("L", (face.width + 16, face.height + 16)); fat.paste(solid, (8, 8)); fat = fat.filter(ImageFilter.MaxFilter(13))
for d in range(depth, -1, -1):
    canvas.paste(Image.new("RGBA", fat.size, (28, 6, 44, 255)), (x + d - 8, y + d - 8), fat)
for d in range(depth, 0, -1):
    t = 1 - d / depth
    stamp(solid, d, d, (int(84 + 70 * t), int(20 + 40 * t), int(110 - 60 * t)))
canvas.alpha_composite(face, (x, y))
canvas.resize((256, 128), Image.LANCZOS).save(f"{out}/banner.png")
