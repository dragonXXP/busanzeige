#!/usr/bin/env python3
"""Erzeugt lib/busdata/line_colors.inc aus den Linienfarben von Traewelling (CC0).

    curl -LO https://raw.githubusercontent.com/Traewelling/line-colors/main/line-colors.csv
    python tools/gen_line_colors.py line-colors.csv

Pro Design eine Zeichenkette "1:ed1c24,2:0071bc". Schwarze oder weiße Schrift berechnet die Firmware selbst.
"""
import csv
import pathlib
import re
import sys

# Design -> Betreiber in der CSV; bei gleichen Liniennamen gewinnt der zuerst genannte
SOURCES = {
    "KVV": ["kvv-vbk", "kvv-avg"],
    "KVG": ["nah-sh-kvg"],
    "HVV": ["hvv-hha", "hvv-vhh", "hvv-db-sbhh", "hvv-akn", "hvv-kvi", "hvv-had"],
    "CVAG": ["vms-chemnitzbahn"],
    "DVB": ["vvo-tram", "vvo-bus", "vvo-db-regio"],
    "RUHR": ["vrr-ruhrbahn", "vrr-bogestra", "vrr-dvg", "vrr-rheinbahn", "vrr-dsw21"],
    "VRS": ["vrs-stadtbahn", "vrs-swb", "vrs-rvk"],
    "EVAG": ["vmt-evag-tram"],
    "JENA": ["vmt-jena-tram", "vmt-jena-bus"],
    "BVG": ["vbb-bvg-ubahn", "vbb-db-sbahn", "vbb-bvg-tram", "vbb-bvg-bus"],
}

# Hamburg färbt seine Busse nach Art statt nach Linie, das macht officialColor(). Hier nur U-Bahn, S-Bahn, AKN und Fähren.
ONLY = {"HVV": re.compile(r"[USA]\d|(6[1-8]|7[235])$")}


def main():
    rows = list(csv.DictReader(open(sys.argv[1], encoding="utf-8")))
    out = ["// Erzeugt von tools/gen_line_colors.py aus https://github.com/Traewelling/line-colors (CC0). Nicht von Hand ändern.\n"]
    for name, operators in SOURCES.items():
        colors = {}
        for op in operators:
            for r in rows:
                line = r["lineName"].replace(" ", "")
                if r["shortOperatorName"] != op or len(line) >= 12 or "," in line or ":" in line:
                    continue
                if name in ONLY and not ONLY[name].match(line):
                    continue
                bg, border = r["backgroundColor"].lstrip("#").lower(), r["borderColor"].lstrip("#").lower()
                if bg == "ffffff" and border and border != "ffffff":
                    bg = border  # weiße Kästchen mit farbigem Rand: der Rand ist die Linienfarbe
                if bg == "ffffff" and r["textColor"].lstrip("#").lower() not in ("000000", ""):
                    bg = r["textColor"].lstrip("#").lower()
                if len(bg) == 6:
                    colors.setdefault(line, bg)
        text = ",".join(f"{k}:{v}" for k, v in colors.items())
        out.append(f"static const char LINES_{name}[] =\n")
        out += [f'    "{text[i:i + 108]}"\n' for i in range(0, len(text), 108)]
        out[-1] = out[-1].rstrip("\n") + ";\n"
    target = pathlib.Path(__file__).resolve().parent.parent / "lib/busdata/line_colors.inc"
    target.write_text("".join(out), encoding="utf-8", newline="\n")
    print(target, target.stat().st_size, "Bytes")


if __name__ == "__main__":
    main()
