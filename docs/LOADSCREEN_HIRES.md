# High-resolution loading pictures

The loading screen's picture area can be drawn from a 4x copy of its picture at the screen's own resolution. The copies are made from the player's own game files by `scripts/loadscreen_hires.py`; nothing in the repository or a build holds them.

## How the game finds a copy

For the picture a loading screen draws (`LS800BkgdName=` of a campaign mission, or the country's picture), the game looks for a PNG named after the picture file, in lower case, without its extension: `LS800A01.SHP` is `ls800a01.png`. The folders searched, best first:

| Active mods | Folders searched, inside `<user folder>/HiRes/LoadScreens/` |
| --- | --- |
| None | the folder itself |
| One or more | `<mod folder name>/` for each mod, the last mod first. The folder itself is not searched. |

A mod has its own folder because it may reuse a stock picture's file name for different art. `LoadScreenClass::Hires_Folders` gives the list.

A copy is used when all of these hold:

- The picture is 4:3-compatible with the layout's picture area (within 1 percent of 800x520 for a campaign mission, 800x600 for a match) and at least as wide as the area.
- The screen draws the layout at least 1.2 times its size.
- The mod has not set `[LoadScreen] HiResPictures=no` in `mod.ini`.
- The picture has no widescreen picture of its own (`LSWideBkgdName=`, `File.LoadScreenWide=`), which covers the area itself.

Otherwise the screen is drawn as before, from the SHP. There is no player setting. The classic and modern menu styles both use the copy; the classic style still leaves the bars black.

## What is drawn

The layout is still drawn at 800x600 and enlarged as before. The copy replaces only the layout's picture area. The layout's text, the darkened boxes behind it, the preview, player rows and progress bars are enlarged over it, so they look as they did. The title bar and progress strip are not part of the picture area and are unchanged. The blurred side fill is made from the layout's own picture, so it does not depend on the copy.

The log records the result: `Loading screen: the picture LS800A01.SHP is drawn from <file>, 3200x2080, at the screen's resolution`, or `has no high-resolution copy named ls800a01.png`.

## The converter

```
python scripts/loadscreen_hires.py --user-dir <OpenYR user folder> --yr-game <Yuri's Revenge folder>
python scripts/loadscreen_hires.py --user-dir <OpenYR user folder> --mo-game <Mental Omega folder> --mo-name MentalOmega
```

It reads each picture and its palette from the game folder's MIX files, enlarges it 4x with Real-ESRGAN through ONNX Runtime, and writes `<user folder>/HiRes/LoadScreens/[<mod>/]<name>.png` and a `manifest.json`. A run skips pictures the manifest lists as made from the same source with the same model; `--force` makes them again. `--only ls800a01 ...` converts the named pictures.

- **Models.** `general-x4v3` is the default; `--quality` selects `x4plus`, which is much slower. The official weights are downloaded from the Real-ESRGAN GitHub release on first use and checked against a pinned SHA-256. Both are BSD-3-Clause. The model is exported to ONNX once, which needs `torch` and `spandrel`; the ONNX files stay in `<user folder>/HiRes/models/` with their SHA-256, which is checked on every run.
- **Packages.** `numpy`, `pillow`, `pycryptodome` (the MIX index of some archives is encrypted) and `onnxruntime`. `--gpu directml` needs `onnxruntime-directml` instead of `onnxruntime`. The Vulkan build of Real-ESRGAN is not used.
- **Pictures.** The mission pictures that `MISSIONMD.INI` (or `MISSION.INI`, `MISSIONMO.INI`) names with a palette, and the country pictures of the rules' `[Countries]` list, the stock ones for Yuri's Revenge, plus the observer's.
- **Tests.** `python -I -m unittest discover -s scripts -p test_loadscreen_hires.py` runs on generated archives and needs no game files or model.

The converted pictures are copies of the game's art. Keep them in the user folder; do not commit or share them.

## Tests

`tests/autotest/mission-load-hires*.txt` use `hirestage <name> <width> <height>`, which writes a red-left, blue-right test picture where the loading screen looks while the screen looks, and `loadhires`, which logs `AUTOTEST loadhires hires WxH left=.. right=..` (the size used and the picture's colour near its bottom corners) or `lowres` when the screen has no copy.
