"""Builds Tegel's game art (minimal flat style; the title picture is the author's).

Usage: python3 tools/make_art.py
Needs Pillow (pip install pillow). Reads art/title-playdate.png (the author's
1-bit title) and Source/fonts/X-Men.fnt. Writes pure black-and-white PNGs into Source/images/.
Transparent pixels show the black playfield.
"""
import base64
import io
import math
import os

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TITLE = os.path.join(ROOT, "art", "title-playdate.png")
FONT = os.path.join(ROOT, "Source", "fonts", "X-Men.fnt")
OUT = os.path.join(ROOT, "Source", "images")

WHITE = (255, 255, 255, 255)
BLACK = (0, 0, 0, 255)
CLEAR = (0, 0, 0, 0)


# ---- helpers ----------------------------------------------------------------

def save(img, name):
    path = os.path.join(OUT, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    # Snap every pixel to pure black, pure white or fully transparent.
    img = img.convert("RGBA")
    clean = Image.new("RGBA", img.size)
    for y in range(img.size[1]):
        for x in range(img.size[0]):
            r, g, b, a = img.getpixel((x, y))
            if a < 128:
                clean.putpixel((x, y), CLEAR)
            else:
                clean.putpixel((x, y), WHITE if r >= 128 else BLACK)
    clean.save(path)
    print("wrote", os.path.relpath(path, ROOT), clean.size)


def table(frames):
    w, h = frames[0].size
    out = Image.new("RGBA", (w * len(frames), h), CLEAR)
    for i, f in enumerate(frames):
        out.paste(f, (i * w, 0))
    return out


def font_glyphs():
    """The X-Men font as {char: 8x8 list of 0/1}."""
    text = open(FONT, "rb").read().decode("latin-1")
    data = None
    order = []
    for line in text.splitlines():
        if line.startswith("data="):
            data = line[5:]
        elif "\t" in line:
            name = line.split("\t")[0]
            order.append(" " if name == "space" else name)
    sheet = Image.open(io.BytesIO(base64.b64decode(data))).convert("RGBA")
    cols = sheet.size[0] // 8
    glyphs = {}
    for i, ch in enumerate(order):
        gx, gy = (i % cols) * 8, (i // cols) * 8
        glyphs[ch] = [[1 if sheet.getpixel((gx + x, gy + y))[3] >= 128 and
                       sheet.getpixel((gx + x, gy + y))[0] < 128 else 0
                       for x in range(8)] for y in range(8)]
    return glyphs


def draw_word(img, word, x, y, scale, glyphs, tracking=1):
    for ch in word:
        g = glyphs.get(ch)
        if g:
            for gy in range(8):
                for gx in range(8):
                    if g[gy][gx]:
                        for sy in range(scale):
                            for sx in range(scale):
                                img.putpixel((x + gx * scale + sx, y + gy * scale + sy), WHITE)
        x += (8 + tracking) * scale


def word_width(word, scale, tracking=1):
    return len(word) * (8 + tracking) * scale - tracking * scale


# ---- pieces -----------------------------------------------------------------
#
# Style: minimal and flat. Every shape is one tone: solid white, or "grey" as
# an even 50% checkerboard. No texture, no shading, square corners, lots of
# empty black. The title picture is the one illustrated exception.

def img_from(rows, w, h):
    """Rows of '#' (white), '.' (black) and ' ' (transparent)."""
    img = Image.new("RGBA", (w, h), CLEAR)
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c == "#":
                img.putpixel((x, y), WHITE)
            elif c == ".":
                img.putpixel((x, y), BLACK)
    return img


def fill(img, x0, y0, x1, y1, grey=False):
    """Fill a box (inclusive) white, or with the 50% checker when grey."""
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            if not grey or (x + y) % 2 == 0:
                img.putpixel((x, y), WHITE)


def make_bricks():
    """22x8 bricks with a 2 px gap: flat grey; the capsule brick is solid white."""
    normal = Image.new("RGBA", (24, 10), CLEAR)
    fill(normal, 0, 0, 21, 7, grey=True)
    cap = Image.new("RGBA", (24, 10), CLEAR)
    fill(cap, 0, 0, 21, 7)
    save(table([normal, cap]), "brick-table-24-10.png")


def round_ball():
    return img_from(["  ###  ",
                     " ##### ",
                     "#######",
                     "#######",
                     "#######",
                     " ##### ",
                     "  ###  "], 7, 7)


def make_ball():
    """Ball looks, 7x7: 0 plain, 1 burning (spiky), 2 Unstoppable (a ring),
    3 burning with Unstoppable (a spiky ring)."""
    fire = img_from(["#..#..#",
                     ".#####.",
                     ".#####.",
                     "#######",
                     ".#####.",
                     ".#####.",
                     "#..#..#"], 7, 7)
    unstoppable = img_from(["  ###  ",
                     " #   # ",
                     "#     #",
                     "#     #",
                     "#     #",
                     " #   # ",
                     "  ###  "], 7, 7)
    both = img_from(["#..#..#",
                     ".#####.",
                     ".#   #.",
                     "##   ##",
                     ".#   #.",
                     ".#####.",
                     "#..#..#"], 7, 7)
    save(table([round_ball(), fire, unstoppable, both]), "ball-table-7-7.png")


def make_paddle_fire():
    """Flames licking up from the paddle while fire charges wait: 3 heights
    (1, 2, 3 charges) x 3 animation frames, each 48x12, bottom row on the
    paddle top. Frame index = (charges - 1) * 3 + animation frame."""
    import random
    W, H = 48, 12
    frames = []
    for level in (1, 2, 3):
        top = (4, 8, 12)[level - 1]                    # tallest tongue
        for anim in range(3):
            rnd = random.Random(level * 10 + anim)     # fixed seed: same art every run
            heights = [1] * W                           # a solid ember line on the paddle
            x = rnd.randint(0, 2)
            while x < W:
                h = rnd.randint(top // 2, top)
                half = rnd.randint(1, 2)
                for dx in range(-half, half + 1):       # a pointed tongue
                    xx = x + dx
                    if 1 <= xx < W - 1:
                        heights[xx] = max(heights[xx], h - abs(dx) * (h // (half + 1)))
                x += rnd.randint(3, 5)
            f = Image.new("RGBA", (W, H), CLEAR)
            for xx, h in enumerate(heights):
                for dy in range(h):
                    f.putpixel((xx, H - 1 - dy), WHITE)
            for _ in range(level * 2):                  # loose sparks above
                sx, sy = rnd.randint(2, W - 3), rnd.randint(0, H - top // 2 - 1)
                if f.getpixel((sx, min(H - 1, sy + 1)))[3] == 0:
                    f.putpixel((sx, sy), WHITE)
            frames.append(f)
    save(table(frames), "paddle-fire-table-48-12.png")


BANNER_SWEEP = 16                        # frames for the glow to cross the screen
BANNER_AFTERGLOW = 12                    # frames a letter keeps glowing after it
BANNER_FRAMES = BANNER_SWEEP + BANNER_AFTERGLOW   # must match BANNER_ANIM_FRAMES in render.c


def make_paddle_unstoppable():
    """Chevrons rising at both ends of the paddle while Unstoppable charges wait: one
    chevron per charge in each column, 3 counts (1, 2, 3 charges) x 4
    animation frames, each 48x12. Frame index = (charges - 1) * 4 + frame.
    The game draws it inverted (XOR), so it also shows over the flames."""
    W, H, step = 48, 12, 4
    chevron = ["..#..", ".#.#.", "#...#"]
    frames = []
    for count in (1, 2, 3):
        for anim in range(4):
            f = Image.new("RGBA", (W, H), CLEAR)
            for n in range(count):
                top = (H - 3 - n * step - anim) % H     # rises 1 px per frame, wraps
                for x0 in (2, W - 7):
                    for dy, row in enumerate(chevron):
                        for dx, ch in enumerate(row):
                            if ch == "#":
                                f.putpixel((x0 + dx, (top + dy) % H), WHITE)
            frames.append(f)
    save(table(frames), "paddle-unstoppable-table-48-12.png")


def make_banners(glyphs):
    """Pinball-style banners shown when a capsule is caught, one per kind in
    PowerKind order (multiball, fire, Unstoppable, laser). A white glow with slanted
    edges (like "/") sweeps the screen from edge to edge, faded with a 4x4 Bayer dither; letters under it
    are black. Once it has passed, the letters glow white and fade out with
    the same dither. Unlit pixels are transparent. BANNER_FRAMES frames per
    kind, 400x32 each."""
    bayer = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
    words = ["MULTIBALL", "FIREBALL", "UNSTOPPABLE", "LASER"]
    radius = 64.0                                       # glow half-width, px
    slant = 0.75                                        # px of x per px of y: edges lean like "/"
    reach = radius + 16 * slant                         # how far past an edge the glow starts and ends
    span = 400 + 2 * reach
    frames = []
    for word in words:
        text = Image.new("RGBA", (400, 32), CLEAR)
        x0 = (400 - word_width(word, 3)) // 2
        draw_word(text, word, x0, 5, 3, glyphs)   # letters fill rows 5-25: centred in the band
        for k in range(BANNER_FRAMES):
            # The glow enters at the left screen edge and leaves at the right.
            c = -reach + span * k / (BANNER_SWEEP - 1)
            f = Image.new("RGBA", (400, 32), CLEAR)
            for y in range(32):
                for x in range(400):
                    threshold = (bayer[y % 4][x % 4] + 0.5) / 16.0
                    is_text = text.getpixel((x, y))[3] > 0
                    u = x + slant * (y - 16)            # position along the slanted sweep
                    light = 1.0 - abs(u - c) / radius
                    if light > threshold:
                        f.putpixel((x, y), BLACK if is_text else WHITE)
                    elif is_text and u < c:
                        # Afterglow: frames since the glow's centre passed u.
                        passed = k - (u + reach) * (BANNER_SWEEP - 1) / span
                        if 1.0 - passed / BANNER_AFTERGLOW > threshold:
                            f.putpixel((x, y), WHITE)
            frames.append(f)
    save(table(frames), "banner-table-400-32.png")

CLEAR_SWEEP = BANNER_SWEEP   # must match CLEAR_SWEEP_FRAMES in render.c

def make_level_clear(glyphs):
    """The LEVEL CLEAR banner, in the capsule banners' style but lasting: the
    glow sweeps in and lights the letters, which stay lit (frames 0 to
    CLEAR_SWEEP-1). Then a shine: the glow passes over the lit letters again,
    black under it (the next CLEAR_SWEEP frames). The last frame is the lit
    letters alone, held while the tally counts."""
    bayer = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
    word = "LEVEL CLEAR"
    radius = 64.0
    slant = 0.75
    reach = radius + 16 * slant
    span = 400 + 2 * reach
    text = Image.new("RGBA", (400, 32), CLEAR)
    draw_word(text, word, (400 - word_width(word, 3)) // 2, 5, 3, glyphs)

    def frame(c, lit_behind, lit_ahead):
        f = Image.new("RGBA", (400, 32), CLEAR)
        for y in range(32):
            for x in range(400):
                threshold = (bayer[y % 4][x % 4] + 0.5) / 16.0
                is_text = text.getpixel((x, y))[3] > 0
                u = x + slant * (y - 16)
                light = 1.0 - abs(u - c) / radius
                if light > threshold:
                    f.putpixel((x, y), BLACK if is_text else WHITE)
                elif is_text and ((u < c and lit_behind) or (u >= c and lit_ahead)):
                    f.putpixel((x, y), WHITE)
        return f

    frames = []
    for k in range(CLEAR_SWEEP):   # reveal: letters light up as the glow passes
        frames.append(frame(-reach + span * k / (CLEAR_SWEEP - 1), True, False))
    for k in range(CLEAR_SWEEP):   # shine over lit letters
        frames.append(frame(-reach + span * k / (CLEAR_SWEEP - 1), True, True))
    frames.append(frame(-10000.0, True, True))   # hold: lit letters, no glow
    save(table(frames), "level-clear-table-400-32.png")

def rounded_bar(y0, y1):
    """A 48 px wide bar from row y0 to y1 with its four corner pixels cut off."""
    bar = Image.new("RGBA", (48, 6), CLEAR)
    fill(bar, 0, y0, 47, y1)
    for x in (0, 47):
        for y in (y0, y1):
            bar.putpixel((x, y), CLEAR)
    return bar


def make_paddle():
    """A flat 48x4 bar with rounded ends; the squash presses it to 3 and 2 px and back."""
    save(rounded_bar(1, 4), "paddle.png")
    pressed = rounded_bar(2, 4)
    save(table([pressed, rounded_bar(3, 4), pressed]), "paddle-squash-table-48-6.png")


def make_capsule():
    """Solid white 16x8 capsules with rounded corners and a black letter, one
    per power-up kind. Frame order matches PowerKind: M multiball, F Fireball,
    U Unstoppable, L Laser."""
    letters = [
        ["#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#"],
        ["####", "#...", "###.", "#...", "#...", "#..."],
        ["#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
        ["#...", "#...", "#...", "#...", "#...", "####"],
    ]
    frames = []
    for letter in letters:
        rows = [list("#" * 16) for _ in range(8)]
        for x, y in ((0, 0), (15, 0), (0, 7), (15, 7)):
            rows[y][x] = " "   # round the corners
        left = (16 - len(letter[0])) // 2
        for y, line in enumerate(letter):
            for x, c in enumerate(line):
                if c == "#":
                    rows[1 + y][left + x] = "."
        frames.append(img_from(["".join(r) for r in rows], 16, 8))
    save(table(frames), "capsule-table-16-8.png")


def make_particles():
    """Flat squares: 1, 2 and 3 px."""
    frames = []
    for size in (1, 2, 3):
        f = Image.new("RGBA", (4, 4), CLEAR)
        fill(f, 0, 0, size - 1, size - 1)
        frames.append(f)
    save(table(frames), "particle-table-4-4.png")


def make_crank_prompt():
    """A thin circle with a square knob stepping a quarter turn per frame."""
    frames = []
    for i in range(4):
        f = Image.new("RGBA", (64, 64), CLEAR)
        d = ImageDraw.Draw(f)
        d.ellipse((8, 8, 55, 55), outline=WHITE, width=1)
        fill(f, 30, 30, 33, 33)   # hub
        a = math.radians(-90 + 90 * i)
        kx, ky = 32 + int(round(math.cos(a) * 24)), 32 + int(round(math.sin(a) * 24))
        d.line((32, 32, kx, ky), fill=WHITE, width=1)
        fill(f, kx - 4, ky - 4, kx + 3, ky + 3)   # knob
        frames.append(f)
    save(table(frames), "crank-prompt-table-64-64.png")


def make_scorebar():
    """Plain black: the score bar is just text and life squares."""
    save(Image.new("RGBA", (400, 16), BLACK), "scorebar.png")


def row_of_bricks(img, y, gaps=()):
    """Seven bricks centred on the screen, like the title's one row."""
    for c in range(7):
        if c in gaps:
            continue
        x = 116 + c * 24
        fill(img, x, y, x + 21, y + 7, grey=True)


def make_gameover():
    """The row stands; the ball has dropped below it."""
    img = Image.new("RGBA", (400, 240), BLACK)
    row_of_bricks(img, 80)
    img.alpha_composite(round_ball(), (197, 118))
    save(img, "gameover.png")


def make_win():
    """The row is gone but for scattered pieces; the ball is above it."""
    img = Image.new("RGBA", (400, 240), BLACK)
    row_of_bricks(img, 80, gaps=(1, 2, 3, 4, 5))
    for x, y, s in ((150, 70, 3), (166, 92, 2), (182, 66, 2), (205, 96, 3), (222, 72, 2),
                    (240, 90, 1), (175, 100, 1), (230, 62, 1), (194, 86, 2)):
        fill(img, x, y, x + s - 1, y + s - 1)
    img.alpha_composite(round_ball(), (197, 40))
    save(img, "win.png")


def make_title():
    """The author's title picture, unchanged."""
    out = Image.open(TITLE).convert("RGBA")
    save(out, "title.png")
    return out


def make_launcher(glyphs, title):
    # Card: a 350x155 cut from the title screen, with the name.
    card = title.crop((50, 42, 400, 197))
    d = ImageDraw.Draw(card)
    scale = 3
    w = word_width("TEGEL", scale)
    d.rectangle((14, 12, 14 + w + 12, 12 + 8 * scale + 12), fill=BLACK)
    draw_word(card, "TEGEL", 20, 18, scale, glyphs)
    save(card, "launcher/card.png")

    # Icon: three grey bricks, one white, and the square ball.
    icon = Image.new("RGBA", (32, 32), BLACK)
    for r in range(3):
        for c in range(2):
            x, y = 3 + c * 14, 4 + r * 6
            fill(icon, x, y, x + 11, y + 3, grey=not (r == 1 and c == 1))
    fill(icon, 14, 24, 17, 27)
    for cx, cy in ((14, 24), (17, 24), (14, 27), (17, 27)):
        icon.putpixel((cx, cy), BLACK)   # round off the corners
    save(icon, "launcher/icon.png")

    # Launch image: the title screen.
    save(title, "launcher/launchImage.png")


def main():
    glyphs = font_glyphs()
    make_bricks()
    make_ball()
    make_paddle_fire()
    make_paddle_unstoppable()
    make_paddle()
    make_capsule()
    make_particles()
    make_banners(glyphs)
    make_level_clear(glyphs)
    make_crank_prompt()
    make_scorebar()
    make_gameover()
    make_win()
    title = make_title()
    make_launcher(glyphs, title)


if __name__ == "__main__":
    main()
