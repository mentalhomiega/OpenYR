---
title: Stop an audio stream without waiting for the feeder's period
category: performance
release: 0.2.0
targets:
- type: system
  id: sound-effects
  effect: changed
breaking: false
credit:
- MentalHomiega
---

Stopping a streamed sound, such as an EVA line cut off by the next one, made the game wait up to 16 ms for the audio feeder thread's next pass. The stop now starts that pass at once, so the game frame that stops a stream no longer stalls. What is heard is the same.
