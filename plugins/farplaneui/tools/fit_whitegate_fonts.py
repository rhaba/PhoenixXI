"""Fits the Whitegate dock theme's typefaces to the sizes the HUD asks for.

    python tools/fit_whitegate_fonts.py <folder with the original .ttf files>

ImGui scales a font so that its line (ascent to descent) is the size asked for. El Messiri and Cairo leave room for Arabic
marks, so their lines are tall and their Latin letters would come out much smaller than Ember's fonts at the same size. This
gives each file a shorter line: capitals as large as the Ember font it stands in for, and level with them. Only the line
metrics in the hhea and OS/2 tables change, not the letters. Originals and licences: assets/fonts/README.txt.
"""
import struct
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "assets" / "fonts"
# File -> the Ember font it stands in for.
FILES = {
    "ElMessiri-SemiBold.ttf": "Cinzel-SemiBold.ttf",
    "ElMessiri-Medium.ttf": "Cinzel-Regular.ttf",
    "Cairo-Regular.ttf": "Inter-Regular.ttf",
    "Cairo-SemiBold.ttf": "Inter-Medium.ttf",
    "Cairo-Bold.ttf": "Inter-SemiBold.ttf",
}


def tables(data):
    count = struct.unpack_from(">H", data, 4)[0]
    return {bytes(data[12 + 16 * i:16 + 16 * i]): (12 + 16 * i, *struct.unpack_from(">II", data, 20 + 16 * i)) for i in range(count)}


def checksum(data):
    data = bytes(data) + b"\0" * (-len(data) % 4)
    return sum(struct.unpack(f">{len(data) // 4}I", data)) & 0xFFFFFFFF


def metrics(data):
    """Ascent, descent (negative) and capital height, in font units."""
    t = tables(data)
    return (*struct.unpack_from(">hh", data, t[b"hhea"][1] + 4), struct.unpack_from(">h", data, t[b"OS/2"][1] + 88)[0])


def fit(data, like):
    ascent, descent, cap = metrics(like)
    line = ascent - descent
    own = metrics(data)[2]
    new_line = own * line / cap                       # capitals take the same part of the line
    new_ascent = round(new_line * ascent / line)      # and stand at the same height in it
    new_descent = new_ascent - round(new_line)
    out = bytearray(data)
    t = tables(out)
    hhea, os2, head = t[b"hhea"][1], t[b"OS/2"][1], t[b"head"][1]
    struct.pack_into(">hhh", out, hhea + 4, new_ascent, new_descent, 0)
    struct.pack_into(">hhhHH", out, os2 + 68, new_ascent, new_descent, 0, new_ascent, -new_descent)
    struct.pack_into(">I", out, head + 8, 0)
    for entry, offset, length in t.values():
        struct.pack_into(">I", out, entry + 4, checksum(out[offset:offset + length]))
    struct.pack_into(">I", out, head + 8, (0xB1B0AFBA - checksum(out)) & 0xFFFFFFFF)
    return bytes(out)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    for name, like in FILES.items():
        original = (Path(sys.argv[1]) / name).read_bytes()
        fitted = fit(original, (OUT / like).read_bytes())
        (OUT / name).write_bytes(fitted)
        print(f"{name}: ascent, descent {metrics(original)[:2]} -> {metrics(fitted)[:2]}")


if __name__ == "__main__":
    main()
