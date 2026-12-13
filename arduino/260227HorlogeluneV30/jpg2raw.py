#!/usr/bin/env python3
"""Images des phases de lune -> fichiers RAW de la carte SD de l'horloge (RGB565 gros-boutiste, sans en-tête).

    python3 jpg2raw.py phases sd

Produit P1.RAW..P8.RAW (100 x 100, écran général) et P1ZOOM.RAW..P8ZOOM.RAW (200 x 200, écran zoom).
"""
import sys
from pathlib import Path
from PIL import Image


def raw565(im, taille):
    im = im.convert("RGB").resize((taille, taille), Image.LANCZOS)
    out = bytearray()
    for r, g, b in im.getdata():
        v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        out += bytes((v >> 8, v & 0xFF))
    return bytes(out)


def main(src, dst):
    src, dst = Path(src), Path(dst)
    dst.mkdir(parents=True, exist_ok=True)
    for i in range(1, 9):
        im = Image.open(src / f"P{i}.jpg")
        (dst / f"P{i}.RAW").write_bytes(raw565(im, 100))
        (dst / f"P{i}ZOOM.RAW").write_bytes(raw565(im, 200))
        print(f"P{i} : P{i}.RAW, P{i}ZOOM.RAW")


if __name__ == "__main__":
    main(*(sys.argv[1:3] if len(sys.argv) >= 3 else ("phases", "sd")))
