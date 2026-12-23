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

With --pan VX VY, the view's speed in window pixels a second (or a step, with --steps), the crop follows one place of the map: it
is moved by whole pixels to where the place is in each frame, for as long as it stays in the window. Two measures say whether the
place keeps its look. The change is the mean difference of a pixel from the frame before, of 255 levels. The pulse is how much the
crop's light and its detail, the mean step from one pixel to the pixel beside it, vary over the frames: the highest less the
lowest in percent of the mean, in linear light. Fence bars that turn soft and sharp by turns raise both; bars that are thin on
the left and on the right by turns raise the change alone. Choose a crop without moving things, clear of the menu's shading at the
left, which adds about a percent to the pulse of a place that passes under it. With --max-change the exit status is 1 when the
change is above that many levels.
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


def linear_light(gray: numpy.ndarray) -> numpy.ndarray:
    value = gray / 255.0
    return numpy.where(value <= 0.04045, value / 12.92, ((value + 0.055) / 1.055) ** 2.4)


def find_place(frame: numpy.ndarray, place: numpy.ndarray, x: int, y: int, reach: int = 6) -> numpy.ndarray | None:
    """The part of the frame within reach pixels of x, y that looks most like the place; None when it has left the window."""
    height, width = place.shape
    if x < reach or y < reach or x + width + reach > frame.shape[1] or y + height + reach > frame.shape[0]:
        return None
    parts = [frame[y + down:y + down + height, x + right:x + right + width] for down in range(-reach, reach + 1) for right in range(-reach, reach + 1)]
    return min(parts, key=lambda part: float(numpy.abs(part - place).mean()))


def spread_percent(values: list[float]) -> float:
    return (max(values) - min(values)) / statistics.fmean(values) * 100.0


def followed_place(files: list[Path], times: list[float], box: tuple[int, int, int, int], pan: tuple[float, float], limit: float | None) -> int:
    place = load_crop(files[0], box)
    light = []
    detail = []
    changes = []
    last = place
    for path, time in zip(files, times):
        seconds = (time - times[0]) / 1000.0
        with Image.open(path) as image:
            frame = numpy.asarray(image.convert("L"), dtype=numpy.float32)
        part = find_place(frame, place, box[0] - round(pan[0] * seconds), box[1] - round(pan[1] * seconds))
        if part is None:
            break
        changes.append(float(numpy.abs(part - last).mean()))
        last = part
        shown = linear_light(part)
        light.append(float(shown.mean()))
        detail.append(float(numpy.abs(numpy.diff(shown, axis=1)).mean()))
    if len(light) < 12:
        print(f"fence_flicker: the place is in only {len(light)} frames", file=sys.stderr)
        return 2
    change = statistics.fmean(changes[1:])
    print(f"fence_flicker: {len(light)} frames, change {change:.2f} of 255, light pulse {spread_percent(light):.2f}%, detail pulse {spread_percent(detail):.2f}%, detail {statistics.fmean(detail):.4f}")
    return 1 if limit is not None and change > limit else 0


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("folder")
    parser.add_argument("name")
    parser.add_argument("box", nargs="*", type=int, help="x0 y0 x1 y1 of the crop")
    parser.add_argument("--max-percent", type=float, default=None)
    parser.add_argument("--steps", action="store_true")
    parser.add_argument("--max-strong", type=float, default=None)
    parser.add_argument("--pan", nargs=2, type=float, metavar=("VX", "VY"), default=None)
    parser.add_argument("--max-change", type=float, default=None)
    arguments = parser.parse_args()
    box = tuple(arguments.box) if len(arguments.box) == 4 else None

    if arguments.pan is not None and box is None:
        parser.error("--pan needs a crop")

    if arguments.steps and arguments.pan is not None:
        files = sorted(Path(arguments.folder).glob(f"{arguments.name}[0-9][0-9].tga"))
        return followed_place(files, [1000.0 * index for index in range(len(files))], box, tuple(arguments.pan), arguments.max_change)
    if arguments.steps:
        return strong_share(Path(arguments.folder), arguments.name, box, arguments.max_strong)

    files = sorted(Path(arguments.folder).glob(f"{arguments.name}-[0-9]*.tga"))
    if len(files) < 12:
        print(f"fence_flicker: only {len(files)} frames named {arguments.name}", file=sys.stderr)
        return 2
    times = read_times(Path(arguments.folder), arguments.name, len(files))
    if arguments.pan is not None:
        return followed_place(files, times, box, tuple(arguments.pan), arguments.max_change)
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
