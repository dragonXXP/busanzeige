#!/usr/bin/env python3
"""Turns tools/dotfont.txt into lib/busdata/dot_font.inc. Usage: python tools/gen_dotfont.py"""
from pathlib import Path

root = Path(__file__).resolve().parent.parent
lines = (root / "tools/dotfont.txt").read_text(encoding="utf-8").split("\n")
glyphs, i = {False: {}, True: {}}, 0
while i < len(lines):
    head = lines[i].split(" ")
    i += 1
    if head == [""] or (head[0] == "#" and len(head) > 1 and i < 4) or lines[i - 1].startswith("# "):
        continue
    bold = head[0] == "bold"
    chars = head[1:] if bold else head
    rows = [r.split(" ") for r in lines[i:i + 9]]
    i += 9
    for k, c in enumerate(chars):
        art = [r[k] for r in rows]
        assert len(art) == 9 and len({len(a) for a in art}) == 1 and not set("".join(art)) - {"#", "."}, (c, art)
        assert all(len(r) == len(chars) for r in rows), chars
        glyphs[bold][ord(c)] = (len(art[0]), [int(a.replace("#", "1").replace(".", "0"), 2) for a in art])
glyphs[False][32] = (3, [0] * 9)
out = ["// made by tools/gen_dotfont.py from tools/dotfont.txt: character, width, nine rows (the lowest bit is on the right)"]
for bold, name in ((False, "PLAIN_DOTS"), (True, "BOLD_DOTS")):
    out.append(f"static const DotGlyph {name}[] = {{")
    out += [f"    {{{code}, {w}, {{{', '.join(map(str, rows))}}}}}," for code, (w, rows) in sorted(glyphs[bold].items())]
    out.append("};")
(root / "lib/busdata/dot_font.inc").write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
print(len(glyphs[False]), "letters,", len(glyphs[True]), "bold ones; missing:", [chr(c) for c in range(33, 127) if c not in glyphs[False]])
