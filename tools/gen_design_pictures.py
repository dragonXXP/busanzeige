#!/usr/bin/env python3
"""Erzeugt src/design_pictures.h: ein Bild jedes Designs für die Auswahl auf der Webseite.

    pio run -e sim && SIM_PORT=8032 .pio/build/sim/program.exe      (in einem zweiten Fenster)
    python tools/gen_design_pictures.py http://127.0.0.1:8032       (braucht Pillow)

Gezeichnet wird mit dem Code der Anzeige selbst, über /api/preview. Neu erzeugen, sobald sich ein Design ändert.
Mit --sheet DATEI entsteht stattdessen eine Übersicht mit fünf Zeilen je Design, mit --dark bei Nacht.
"""
import argparse
import io
import json
import pathlib
import urllib.request

from PIL import Image, ImageDraw, ImageFont

OTHER, TRAM, METRO, SBAHN, TRAIN, FAST, BUS = range(7)  # Kind in lib/busdata/departures.h
# Netz -> Haltestelle, dann Linie, Ziel, Verkehrsmittel
STOPS = {
    "kvg-kiel": ("Kiel Dreiecksplatz", [("11", "Dietrichsdorf", BUS), ("81", "Suchsdorf", BUS), ("62", "Projensdorf", BUS), ("32", "Mettenhof", BUS), ("12", "Strande", BUS)]),
    "svg-sylt": ("ZOB/Bahnhof", [("1", "List", BUS), ("2", "Hörnum", BUS), ("RE6", "Hamburg", TRAIN), ("3", "Kampen", BUS), ("4", "Keitum", BUS)]),
    "hvv": ("Borgweg", [("U3", "Barmbek", METRO), ("6", "Speicherstadt", BUS), ("179", "S Poppenbüttel", BUS), ("X35", "Meiendorf", BUS), ("S1", "Wedel", SBAHN)]),
    "cvag-chemnitz": ("Hauptbahnhof", [("4", "Hutholz", TRAM), ("3", "Technopark", TRAM), ("C13", "Aue", TRAM), ("51", "Gablenz", BUS), ("5", "Hutholz", TRAM)]),
    "dvb-dresden": ("Riegelplatz", [("64", "Striesen", BUS), ("4", "Weinböhla", TRAM), ("64", "Reick", BUS), ("12", "Striesen", TRAM), ("80", "Omsewitz", BUS)]),
    "vvo": ("Meißen, Busbahnhof", [("C", "Bohnitzsch", BUS), ("401", "Coswig", BUS), ("411", "Weinböhla", BUS), ("B", "Korbitz", BUS), ("422", "Rüsseina", BUS)]),
    "vrr": ("Bochum, Hbf", [("308", "Gerthe", TRAM), ("U35", "Herne", METRO), ("345", "Dahlhausen", BUS), ("316", "Grumme", TRAM), ("302", "Buer", TRAM)]),
    "ruhrbahn": ("Essen, Hbf", [("107", "Bredeney", TRAM), ("U17", "Margarethenhöhe", METRO), ("146", "Heisingen", BUS), ("105", "Frintrop", TRAM), ("SB16", "Bottrop", BUS)]),
    "rsvg": ("Hennef, Bahnhof", [("510", "Siegburg", BUS), ("S 12", "Köln", SBAHN), ("531", "Uckerath", BUS), ("577", "Bödingen", BUS), ("592", "Lichtenberg", BUS)]),
    "kvv": ("Marktplatz", [("1", "Durlach", TRAM), ("S2", "Rheinstetten", TRAM), ("4", "Waldstadt", TRAM), ("5", "Rintheim", TRAM), ("3", "Rappenwört", TRAM)]),
    "evag-erfurt": ("Anger", [("3", "Urbicher Kreuz", TRAM), ("5", "Zoopark", TRAM), ("6", "Rieth", TRAM), ("1", "Thüringenhalle", TRAM), ("2", "Messe", TRAM)]),
    "jnv-jena": ("Löbdergraben", [("4", "Lobeda-West", TRAM), ("5", "Jena-Nord", TRAM), ("2", "Winzerla", TRAM), ("1", "Lobeda-Ost", TRAM), ("15", "Rautal", BUS)]),
    "bvg": ("Alexanderplatz", [("M4", "Falkenberg", TRAM), ("100", "S+U Zoo", BUS), ("U2", "Pankow", METRO), ("200", "Michelangelostr.", BUS), ("M5", "Zingster Str.", TRAM)]),
}
OTHER_STOP = {"vrr-led": ("Düsseldorf, Hbf", [("701", "Rath", TRAM), ("U79", "Duisburg", METRO), ("708", "Mörsenbroich", TRAM), ("834", "Belsenplatz", BUS), ("704", "Universität", TRAM)])}
WHEN = [(2, 0), (7, 0), (12, 2), (18, 0), (25, 0)]  # Minuten, Verspätung


def ask(url, body=None):
    data = None if body is None else json.dumps(body).encode()
    return urllib.request.urlopen(urllib.request.Request(url, data, {"Content-Type": "application/json"}), timeout=20).read()


def picture(base, design, rows, dark=False, delays=True):
    net = design["net"] or "kvv"
    stop, trips = OTHER_STOP.get(design["id"], STOPS[net])
    body = {"provider": net, "stops": [{"lid": "x", "name": stop, "lines": ["1"], "walk": 0}], "hide": [],
            "look": {"design": design["id"], "colors": {}, "festive": False, "title": stop, "rows": rows},
            "demo": [{"line": l, "dest": d, "kind": k, "in": m * 60 + 20, "late": late * delays, "live": True, "stop": 0} for (l, d, k), (m, late) in zip(trips, WHEN)]}
    head, _, data = ask(f"{base}/api/preview?dark={int(dark)}", body).partition(b"\n")
    out = bytearray()
    for i in range(0, len(data) // 3 * 3, 3):
        c = data[i + 1] | data[i + 2] << 8
        out += bytes(((c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31)) * (data[i] + 1)
    im = Image.frombytes("RGB", (320, 240), bytes(out))
    meta, px = json.loads(head), im.load()
    if "dots" in meta:  # die LEDs, die aus sind, malt die Seite selbst
        off = tuple(bytes.fromhex(meta["off"][1:]))
        for y0, y1, size in meta["dots"]:
            for y in range(y0, y1, size):
                for x in range(0, 320, size):
                    if px[x, y] == (0, 0, 0):
                        px[x, y] = off
    return im


def main():
    a = argparse.ArgumentParser()
    a.add_argument("url")
    a.add_argument("--sheet")
    a.add_argument("--dark", action="store_true")
    a = a.parse_args()
    state = json.loads(ask(a.url + "/api/state"))
    designs, cities = state["designs"], {p["id"]: p["name"] for p in state["providers"]}
    if a.sheet:
        cols, gap, cap = 4, 14, 26
        try:
            font = ImageFont.truetype("seguisb.ttf", 15)  # Windows
        except OSError:
            font = ImageFont.load_default(15)  # ohne Umlaute
        sheet = Image.new("RGB", (cols * (320 + gap) + gap, -(-len(designs) // cols) * (240 + cap + gap) + gap), "#2a2e31")
        for i, d in enumerate(designs):
            x, y = gap + i % cols * (320 + gap), gap + i // cols * (240 + cap + gap)
            sheet.paste(picture(a.url, d, 5, a.dark), (x, y))
            ImageDraw.Draw(sheet).text((x + 160, y + 240 + cap / 2 + 1), ", ".join(filter(None, [cities.get(d["net"]), d["type"]])), "#dfe3e6", font, "mm")
        sheet.save(a.sheet, optimize=True)
        return print(a.sheet, sheet.size)
    strip = Image.new("RGB", (320, 240 * len(designs)))
    for i, d in enumerate(designs):
        strip.paste(picture(a.url, d, 4, delays=False), (0, 240 * i))
    png = io.BytesIO()
    strip.quantize(128, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(png, "PNG", optimize=True)
    data = png.getvalue()
    ids = ", ".join(f'"{d["id"]}"' for d in designs)
    lines = "\n".join("    " + ",".join(map(str, data[i:i + 40])) + "," for i in range(0, len(data), 40))
    target = pathlib.Path(__file__).resolve().parent.parent / "src/design_pictures.h"
    target.write_text("// Erzeugt von tools/gen_design_pictures.py. Nicht von Hand ändern.\n#pragma once\n#include <cstdint>\n"
                      f"constexpr int DESIGN_PICTURES = {len(designs)};  // 320 x 240 each, one below the other\n"
                      f"static const char* const DESIGN_PICTURE_OF[] = {{{ids}}};\n"
                      f"static const uint8_t DESIGNS_PNG[] = {{\n{lines}\n}};\n", encoding="utf-8", newline="\n")
    print(target, len(designs), "Designs,", len(data), "Bytes")


if __name__ == "__main__":
    main()
