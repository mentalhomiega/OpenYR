---
title: Name missing samples in the debug log
category: enhancement
release: 0.2.0
targets:
- type: format
  id: sound-ini
  effect: changed
credit: [MentalHomiega]
---

When the sound list is read, the debug log names every sample in it that no archive has, and the sound that uses it. Before, a missing sample was named only when it was to be played.
