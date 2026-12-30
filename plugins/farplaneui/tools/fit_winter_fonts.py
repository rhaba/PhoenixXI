"""Fits the Phoenix Winter dock theme's title typeface to the sizes the HUD asks for.

    python tools/fit_winter_fonts.py <folder with the original Cormorant Upright .ttf files>

Same fitting as tools/fit_whitegate_fonts.py: capitals as large as the Cinzel font each file stands in for, and level
with them; only the line metrics change, not the letters. Cormorant's strokes are thin, so each title weight is one
step up from Cinzel's. Winter's text and numbers stay in Ember's Inter and Oxanium: Cormorant's digits rise and drop,
which reads badly in a timer. Originals and licence: assets/fonts/README.txt.
"""
import sys
from pathlib import Path

from fit_whitegate_fonts import OUT, fit, metrics

# File -> the Ember font it stands in for.
FILES = {
    "CormorantUpright-Bold.ttf": "Cinzel-SemiBold.ttf",
    "CormorantUpright-SemiBold.ttf": "Cinzel-Regular.ttf",
}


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
