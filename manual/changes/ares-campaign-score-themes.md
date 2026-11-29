---
title: Read the Ares campaign score themes and plate per side
category: feature
release: 0.2.0
targets:
- type: key
  id: CampaignScore.UnderParTheme
  effect: added
- type: key
  id: CampaignScore.OverParTheme
  effect: added
- type: key
  id: CampaignScore.Transition
  effect: added
credit: [MentalHomiega]
---

A side can name the theme its campaign score screen plays after a mission won under par time and after one won over par time, with `CampaignScore.UnderParTheme` and `CampaignScore.OverParTheme`, and the plate shape of the classic layout with `CampaignScore.Transition`. Sides without the keys play `SCORE` and draw the stock plate as before.
