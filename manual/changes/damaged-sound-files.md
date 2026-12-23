---
title: Damaged sound files of a mod
category: fix
release: 0.2.0
targets:
- type: format
  id: aud
  effect: changed
- type: format
  id: sound-ini
  effect: changed
credit: [MentalHomiega]
---

An `.AUD` file whose last chunk states more sound than it holds plays what it holds. An `.IDX` entry that states a sample past the end of its `.BAG` is not played, and the log names it. The first could play noise or end the game, and the second could stop it for a while or end it.
