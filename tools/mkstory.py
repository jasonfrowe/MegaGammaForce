#!/usr/bin/env python3
"""Pack a story scene, or one of the other screens with a picture, into a ROM
file for src/screen.c.

  mkstory.py scene N out.bin      scene N (1 up) of story/script.txt
  mkstory.py hiscores out.bin     the high scores' picture
  mkstory.py jukebox out.bin      the jukebox's, and story/jukebox.txt

The file, low bytes first: scr_head_t (where each picture and the pages are,
and how many pages), then the pages, PAGE bytes each, then the pictures, each:

  scr_pic_t    its height, its top row, and how its colours move
  ANIM bytes   the moving colours, step by step
  8 palettes   from nearly black up to its own, for the fades
  the pixels   320 to a row, a byte each

The pictures are images/story/<name>.png, indexed, 320 wide, up to 104 tall;
what moves in them is in images/story/anims.json. Standard library only.
"""

import json
import struct
import sys
import textwrap
from pathlib import Path

from png2bin import read_indexed_png

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "images" / "story"
PICS, PAGE, ANIM, LEVELS = 4, 384, 512, 8  # as in src/screen.h
WIDTH, TALLEST = 320, 104
COLUMNS, LINES = 36, 8


def colour(rgb, level=LEVELS):
    """A VGA colour, opaque, level / 8 as bright."""
    r, g, b = ((c >> 3) * level // LEVELS for c in rgb)
    return struct.pack("<H", b << 11 | g << 6 | 0x20 | r)


def png_palette(path):
    data, pos = path.read_bytes(), 8
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        if kind == b"PLTE":
            p = data[pos + 8:pos + 8 + n]
            rgb = [tuple(p[i:i + 3]) for i in range(0, n, 3)]
            return rgb + [(0, 0, 0)] * (256 - len(rgb))
        pos += 12 + n
    sys.exit(f"{path}: no palette")


def picture(name, top=False):
    path = ART / f"{name}.png"
    w, h, rows = read_indexed_png(str(path))
    if w != WIDTH or h > TALLEST:
        sys.exit(f"{path}: {w}x{h}: must be {WIDTH} wide and up to {TALLEST} tall")
    pal = png_palette(path)
    a = json.loads((ART / "anims.json").read_text()).get(name)
    first = n = rate = loop = steps = 0
    moves = b""
    if a:
        first, rate, loop, steps, n = a["first"], a["rate"], a["loop"], len(a["steps"]), len(a["steps"][0])
        moves = b"".join(colour(c) for s in a["steps"] for c in s)
    if len(moves) > ANIM or steps > 255 or n > 4:
        sys.exit(f"{path}: its animation is too long")
    y = 0 if top else 16 + (TALLEST - h) // 2
    out = struct.pack("<HhBBBBBB", h, y, first, n, rate, loop, steps, 0) + moves.ljust(ANIM, b"\0")
    for level in range(1, LEVELS + 1):
        out += b"".join(colour(c, level) for c in pal)
    return out + b"".join(bytes(r) for r in rows)


def page(pic, text):
    out = bytes([pic]) + text.encode("cp437") + b"\0"
    if len(out) > PAGE:
        sys.exit(f"story: a page is too long: {text[:40]}...")
    return out.ljust(PAGE, b"\0")


def write(out, pics, pages):
    at = 4 * PICS + 4 + 2
    body, where = b"".join(pages), []
    pages_at, at = at, at + len(body)
    for p in pics:
        where.append(at)
        body += p
        at += len(p)
    where += [0] * (PICS - len(where))
    Path(out).write_bytes(struct.pack(f"<{PICS}IIBB", *where, pages_at, len(pages), 0) + body)


def lines(path):
    return [ln.rstrip() for ln in path.read_text().splitlines() if not ln.startswith("#")]


def scene(n, out):
    kind = art = None
    pages, on = [], False
    for ln in lines(ROOT / "story" / "script.txt"):
        if ln.startswith("== "):
            f = ln.split()
            on = int(f[1]) == n
            if on:
                kind, art = f[2], f[3]
        elif on and ln.startswith(">> "):
            who, call = ln[3:].split(": ", 1)
            pages.append((who, call, []))
        elif on and pages:
            pages[-1][2].append(ln)
    if not pages:
        sys.exit(f"story/script.txt: no scene {n}")
    names = [art] if kind == "full" else [art, art + "_t", art + "_m"]
    packed = []
    for who, call, text in pages:
        text = "\n".join(text).strip().upper()
        body = [w for para in text.split("\n") for w in (textwrap.wrap(para, COLUMNS) or [""])]
        if len(body) > LINES or len(call) > COLUMNS:
            sys.exit(f"story/script.txt: scene {n}: {len(body)} lines, over {LINES}: {body[0]}")
        pic = 0 if kind == "full" else {"sector": 0, "thorne": 1, "maya": 2}[who]
        packed.append(page(pic, "\n".join([call.upper(), *body])))
    write(out, [picture(p) for p in names], packed)


def jukebox(out):
    tracks = []
    for ln in filter(None, lines(ROOT / "story" / "jukebox.txt")):
        stem, rest = ln.split(": ", 1)
        name, line = rest.split(" | ")
        if not (ROOT / "music" / f"{stem}.vgm").exists():
            sys.exit(f"story/jukebox.txt: no music/{stem}.vgm")
        # Fields of 24 bytes, so that the program needs no parsing.
        tracks.append(page(0, "".join(f.ljust(23)[:23] + "\0" for f in (f"ROM:{stem}.vgm\0", name + "\0", line + "\0"))))
    write(out, [picture("jukebox", top=True)], tracks)


def main():
    what, *rest = sys.argv[1:]
    if what == "scene":
        scene(int(rest[0]), rest[1])
    elif what == "jukebox":
        jukebox(rest[0])
    else:
        write(rest[0], [picture(what, top=True)], [])


if __name__ == "__main__":
    main()
