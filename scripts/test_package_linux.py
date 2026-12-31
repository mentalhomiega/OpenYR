# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Checks package_linux.py on a made-up release zip: python scripts/test_package_linux.py"""

import pathlib
import sys
import tarfile
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import package_linux

FILES = list(package_linux.REQUIRED) + ["TESTERS.md", "README.txt", "Play.bat", "CnCNet setup.bat", "user/RA2MD.INI", "defaults/RA2MD.INI", "ui/a b.png"]


class PackageLinuxTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = pathlib.Path(folder.name)

    def make_zip(self, names):
        path = self.folder / "OpenYR-beta99.zip"
        with zipfile.ZipFile(path, "w") as archive:
            for name in names:
                archive.writestr(name, "content of " + name.split("OpenYR-beta99", 1)[-1][1:].replace("\\", "/"))
        return path

    def test_contents(self):
        # Compress-Archive of Windows PowerShell writes backslashes.
        path = self.make_zip(["OpenYR-beta99\\" + name.replace("/", "\\") for name in FILES])
        target = package_linux.package(path, self.folder)
        self.assertEqual(target.name, "OpenYR-beta99-linux.tar.gz")
        with tarfile.open(target) as tar:
            members = {member.name: member for member in tar.getmembers()}
            expected = {"OpenYR-beta99/" + name for name in [*package_linux.REQUIRED, "TESTERS.md", "ui/a b.png", "openyr.sh", "LINUX.md"]}
            self.assertEqual(set(members), expected)
            self.assertEqual(members["OpenYR-beta99/openyr.sh"].mode, 0o755)
            self.assertEqual(tar.extractfile("OpenYR-beta99/OpenYRGame.exe").read(), b"content of OpenYRGame.exe")
            script = tar.extractfile("OpenYR-beta99/openyr.sh").read()
            self.assertTrue(script.startswith(b"#!/bin/sh\n"))
            self.assertNotIn(b"\r\n", script)
        self.assertIn(target.name, pathlib.Path(f"{target}.sha256").read_text())

    def test_refuses(self):
        for names in (["OpenYR-beta99/OpenYRGame.exe"], ["OpenYR-beta99/../x"], ["a/x", "b/y"], ["loose.txt"]):
            with self.assertRaises(SystemExit):
                package_linux.package(self.make_zip(names), self.folder)


if __name__ == "__main__":
    unittest.main()
