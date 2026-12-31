---
title: Keep a damaged settings, presets or favorites file
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A settings file, presets file or favorites file that could not be read as an INI file, for example one saved as UTF-16, was overwritten at the next save. It is now kept beside the new file with `.damaged` after its name.
