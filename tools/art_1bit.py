"""Turn any picture into a pure black-and-white Playdate image.

Usage: python3 tools/art_1bit.py IN.png OUT.png WIDTH HEIGHT [--contrast N]

Scales the picture to cover WIDTH x HEIGHT, crops the middle, then dithers
it to 1 bit with Atkinson dithering (the classic Mac look, which keeps
blacks solid). Needs Pillow (pip install pillow).
"""
import sys

from PIL import Image, ImageEnhance, ImageOps


def atkinson(gray):
    w, h = gray.size
    px = [float(v) for v in gray.getdata()]
    out = Image.new("1", (w, h))
    o = out.load()
    spread = ((1, 0), (2, 0), (-1, 1), (0, 1), (1, 1), (0, 2))
    for y in range(h):
        for x in range(w):
            i = y * w + x
            old = px[i]
            new = 255.0 if old >= 128.0 else 0.0
            o[x, y] = 1 if new else 0
            err = (old - new) / 8.0
            for dx, dy in spread:
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and ny < h:
                    px[ny * w + nx] += err
    return out


def main():
    args = sys.argv[1:]
    contrast = 1.0
    if "--contrast" in args:
        k = args.index("--contrast")
        contrast = float(args[k + 1])
        del args[k:k + 2]
    if len(args) != 4:
        sys.exit(__doc__)
    src, dst, w, h = args[0], args[1], int(args[2]), int(args[3])

    img = Image.open(src).convert("L")
    img = ImageOps.fit(img, (w, h), Image.LANCZOS)
    if contrast != 1.0:
        img = ImageEnhance.Contrast(img).enhance(contrast)
    atkinson(img).save(dst)


if __name__ == "__main__":
    main()
