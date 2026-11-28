"""Make the black background around a drawing transparent.

Usage: python3 tools/art_clear_border.py IN.png OUT.png [FRAME_WIDTH FRAME_HEIGHT]

Art exported as 1-bit black and white has no transparency, so the space
around a shape comes out black. This makes every black pixel that is
connected to the edge of its frame (through other black pixels) transparent.
Black pixels inside the shape stay black. For an image table, pass the frame
size so each frame is handled on its own. Needs Pillow (pip install pillow).
"""
import sys

from PIL import Image


def main():
    args = sys.argv[1:]
    if len(args) not in (2, 4):
        sys.exit(__doc__)
    img = Image.open(args[0]).convert("RGBA")
    w, h = img.size
    fw, fh = (int(args[2]), int(args[3])) if len(args) == 4 else (w, h)
    px = img.load()

    def black(x, y):
        r, g, b, a = px[x, y]
        return a >= 128 and r < 128

    for fx in range(0, w, fw):
        for fy in range(0, h, fh):
            x1, y1 = min(fx + fw, w), min(fy + fh, h)
            stack = [(x, y) for x in range(fx, x1) for y in (fy, y1 - 1)]
            stack += [(x, y) for y in range(fy, y1) for x in (fx, x1 - 1)]
            seen = set()
            while stack:
                x, y = stack.pop()
                if (x, y) in seen or not (fx <= x < x1 and fy <= y < y1):
                    continue
                seen.add((x, y))
                if not black(x, y):
                    continue
                px[x, y] = (0, 0, 0, 0)
                stack += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    img.save(args[1])


if __name__ == "__main__":
    main()
