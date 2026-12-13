"""Compare the Windows and SDL presentation matrix captures.

Run the Windows presentation_matrix_field and presentation_matrix_battle CTest
targets. Run the SDL --presentation-matrix driver on the same two checkpoints,
placing its output in presentation-matrix-linux-{field,battle} in BUILD_DIR.
"""

import argparse
from pathlib import Path

from PIL import Image, ImageChops


def compare(build_dir):
    for state in ("field", "battle"):
        windows = build_dir / f"presentation-matrix-{state}"
        linux = build_dir / f"presentation-matrix-linux-{state}"
        for size in ("1280x720", "1280x960", "1280x1024"):
            stem = f"parity-{size}"
            reference = (windows / f"{stem}.txt").read_text().split()
            candidate = (linux / f"{stem}.txt").read_text().split()
            if candidate != reference:
                raise RuntimeError(f"{state} {size} layout differs\nWindows: {reference}\nLinux: {candidate}")
            with Image.open(windows / f"{stem}-scene.png") as win, Image.open(linux / f"{stem}-scene.bmp") as sdl:
                if win.size != sdl.size:
                    raise RuntimeError(f"{state} {size} capture dimensions differ")
                diff = ImageChops.difference(win.convert("RGB"), sdl.convert("RGB"))
                if bounds := diff.getbbox():
                    raise RuntimeError(f"{state} {size} scene RGB differs inside {bounds}")
            print(f"{state} {size}: identical geometry and scene RGB")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build_dir", type=Path)
    compare(parser.parse_args().build_dir)
