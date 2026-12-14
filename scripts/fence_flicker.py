"""Measures how much fine, one pixel wide art (fences, wires) flickers while the camera pans.

Usage: python -I scripts/fence_flicker.py <frames folder> <name> [x0 y0 x1 y1] [--max-percent N]

Reads <name>-<index>.tga and <name>-times.txt, the files `framedump` writes (see docs/AUTOTEST.md), and measures
how evenly a crop of the picture changes while the camera pans. A steady pan changes each frame by about the same
amount per millisecond; sampling that thins, dims or thickens one pixel wide lines at some positions, or a view
that jumps between whole pixels, makes some frames change more than their neighbours. The jerk is how far each
frame's change per millisecond is from the median of the frames round it, as a percent of that median: the mean
and the worst. The crop defaults to the right half of the frame, clear of the menu panel.

With --max-percent the exit status is 1 when the mean jerk is above that percent.

With --steps the files are `windowshot` pictures <name>00.tga, <name>01.tga and on, one for each step of a view moved by one
map pixel, as tests/autotest/ingame-scroll-fence-stability.txt saves them. Jerk cannot tell thin lines that change their width
from a scroll's own uneven steps, so the measure is the strong share: the percent of the crop's pixels that change by more than
96 of 255 from one step to the next. Thin lines drawn one or two pixels wide by turns change often; steady ones change less.
With --max-strong the exit status is 1 when the strong share is above that percent.
"""

import argparse
import statistics
import sys
from pathlib import Path

import numpy
from PIL import Image


def load_crop(path: Path, box: tuple[int, int, int, int] | None) -> numpy.ndarray:
    with Image.open(path) as image:
        gray = numpy.asarray(image.convert("L"), dtype=numpy.float32)
    height, width = gray.shape
    if box is None:
        box = (width // 2, height // 6, width, height * 5 // 6)
    x0, y0, x1, y1 = box
    return gray[y0:y1, x0:x1]


def read_times(folder: Path, name: str, count: int) -> list[float]:
    times_file = folder / f"{name}-times.txt"
    if times_file.exists():
        lines = [line.split() for line in times_file.read_text().splitlines() if line.strip()]
        if len(lines) >= count:
            return [float(line[1]) for line in lines[:count]]
    return [float(index) for index in range(count)]


def jerk_percents(rates: list[float], window: int = 4) -> list[float]:
    result = []
    for index in range(window, len(rates) - window):
        around = rates[index - window:index] + rates[index + 1:index + 1 + window]
        middle = statistics.median(around)
        if middle > 0.0:
            result.append(abs(rates[index] - middle) / middle * 100.0)
    return result


def strong_share(folder: Path, name: str, box: tuple[int, int, int, int] | None, limit: float | None) -> int:
    files = sorted(folder.glob(f"{name}[0-9][0-9].tga"))
    if len(files) < 12:
        print(f"fence_flicker: only {len(files)} steps named {name}", file=sys.stderr)
        return 2
    crops = [load_crop(path, box) for path in files]
    strong = sum(float((numpy.abs(crops[index] - crops[index - 1]) > 96.0).mean()) for index in range(1, len(crops))) / (len(crops) - 1) * 100.0
    print(f"fence_flicker: {len(files)} steps, strong share {strong:.3f}%")
    return 1 if limit is not None and strong > limit else 0


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("folder")
    parser.add_argument("name")
    parser.add_argument("box", nargs="*", type=int, help="x0 y0 x1 y1 of the crop")
    parser.add_argument("--max-percent", type=float, default=None)
    parser.add_argument("--steps", action="store_true")
    parser.add_argument("--max-strong", type=float, default=None)
    arguments = parser.parse_args()
    box = tuple(arguments.box) if len(arguments.box) == 4 else None

    if arguments.steps:
        return strong_share(Path(arguments.folder), arguments.name, box, arguments.max_strong)

    files = sorted(Path(arguments.folder).glob(f"{arguments.name}-[0-9]*.tga"))
    if len(files) < 12:
        print(f"fence_flicker: only {len(files)} frames named {arguments.name}", file=sys.stderr)
        return 2
    times = read_times(Path(arguments.folder), arguments.name, len(files))
    crops = [load_crop(path, box) for path in files]
    rates = [float(numpy.abs(crops[index] - crops[index - 1]).mean()) / max(1.0, times[index] - times[index - 1]) for index in range(1, len(crops))]
    percents = jerk_percents(rates)
    mean = statistics.fmean(percents)
    print(f"fence_flicker: {len(files)} frames, change {statistics.fmean(rates):.3f} per ms, jerk mean {mean:.2f}% worst {max(percents):.2f}%")
    if arguments.max_percent is not None and mean > arguments.max_percent:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
