---
title: Print the in-game messages in their house's color
category: fix
release: 0.2.0
targets:
- type: format
  id: ui-ini
  effect: changed
credit:
- MentalHomiega
---

`Color.Text` and `Color.Label.Text` in `[UISettings]` no longer change the messages at the top left of the map. With Mental Omega, which sets `Color.Text`, every message and chat line was gray at 3840x2160 and wherever the message size is 100 percent, so a chat line did not show which player wrote it.
