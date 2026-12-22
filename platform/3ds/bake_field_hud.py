"""Rebake only after editing field_hud.svg. Requires Liberation Sans, librsvg and ImageMagick."""
from pathlib import Path
import subprocess
import zlib

source = Path(__file__).with_name("field_hud.svg")
png = subprocess.check_output(["rsvg-convert", "-z", "6", str(source)])
rgba = subprocess.check_output(["magick", "png:-", "-filter", "Lanczos", "-resize",
                               "256x128", "-depth", "8", "rgba:-"], input=png)
assert len(rgba) == 256*128*4
source.with_suffix(".rgba.z").write_bytes(zlib.compress(rgba, 9))
