---
title: Keep the keys when the key file is damaged or cannot be saved
category: fix
release: 0.2.0
targets:
- type: format
  id: keyboard-ini
  effect: changed
credit: [MentalHomiega]
---

A key file that was cut off before its first key left every command without a key. It now gives the defaults of its control scheme. A new key file replaces the old one only when it is complete, so a full disk or a crash during the save no longer destroys it.
