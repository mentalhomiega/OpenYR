# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Makes OpenYR-<version>-linux.tar.gz from the normal zip of a release, for Linux through Proton or Wine.

    python scripts/package_linux.py <OpenYR-beta37.zip> [output folder]

The programs are the ones of the zip, byte for byte, so Linux and Windows players can meet online. The archive leaves out
the batch files and the default settings, so unpacking a newer one keeps settings and saves, and adds openyr.sh and LINUX.md.
The output folder is the zip's own when none is named. A .sha256 file goes beside the archive.
"""

import hashlib
import io
import pathlib
import sys
import tarfile
import time
import zipfile

SOURCE = pathlib.Path(__file__).resolve().parent.parent
REQUIRED = ("OpenYRGame.exe", "Language.dll", "OpenYR.exe", "content.ini", "OPENYR-BUILD.txt", "LICENSE.md", "ui/Arimo.ttf")


def wanted(name):
    return not name.lower().endswith(".bat") and name != "README.txt" and not name.startswith(("user/", "defaults/"))


def read_zip(path):
    """The top folder of the zip and its files as {path below it: (bytes, time)}. Windows writes some with backslashes."""
    top = None
    files = {}
    with zipfile.ZipFile(path) as archive:
        for info in archive.infolist():
            name = info.filename.replace("\\", "/")
            if name.endswith("/"):
                continue
            parts = name.split("/")
            if len(parts) < 2 or any(part in ("", ".", "..") for part in parts) or ":" in name:
                raise SystemExit(f"{path}: {name} is not below one top folder")
            if top not in (None, parts[0]):
                raise SystemExit(f"{path}: two top folders, {top} and {parts[0]}")
            top = parts[0]
            files["/".join(parts[1:])] = (archive.read(info), time.mktime(info.date_time + (0, 0, -1)))
    missing = [name for name in REQUIRED if name not in files]
    if missing:
        raise SystemExit(f"{path}: not a zip of OpenYR, it lacks {', '.join(missing)}")
    return top, files


def package(zip_path, output):
    top, files = read_zip(zip_path)
    newest = max(when for _, when in files.values())
    chosen = {name: entry for name, entry in files.items() if wanted(name)}
    for name, source in (("openyr.sh", "scripts/linux/openyr.sh"), ("LINUX.md", "docs/LINUX.md")):
        # A checkout on Windows may have carriage returns, which a shell does not accept.
        chosen[name] = ((SOURCE / source).read_bytes().replace(b"\r\n", b"\n"), newest)

    target = output / f"{top}-linux.tar.gz"
    with tarfile.open(target, "w:gz", format=tarfile.PAX_FORMAT) as tar:
        for name in sorted(chosen):
            data, when = chosen[name]
            info = tarfile.TarInfo(f"{top}/{name}")
            info.size = len(data)
            info.mtime = int(when)
            info.mode = 0o755 if name == "openyr.sh" else 0o644
            tar.addfile(info, io.BytesIO(data))
    digest = hashlib.sha256(target.read_bytes()).hexdigest()
    pathlib.Path(f"{target}.sha256").write_bytes(f"{digest}  {target.name}\n".encode())
    return target


def main(arguments):
    if len(arguments) not in (1, 2):
        raise SystemExit(__doc__)
    zip_path = pathlib.Path(arguments[0])
    output = pathlib.Path(arguments[1]) if len(arguments) == 2 else zip_path.parent
    target = package(zip_path, output)
    print(f"Packaged {target} ({target.stat().st_size / 1048576:.1f} MB)")


if __name__ == "__main__":
    main(sys.argv[1:])
