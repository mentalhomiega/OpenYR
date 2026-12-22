---
title: Keep a finished install whole when setup is stopped while cleaning up
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A power cut or a forced stop while setup removed its backups left old and new program files together at the next start. The next start now keeps the new files and removes the rest of the backups.
