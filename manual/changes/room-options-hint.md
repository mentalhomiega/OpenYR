---
title: Show only the hints of its own settings in the Game Options window
category: fix
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

The hint line at the foot of the Game Options window showed the hint of the button that the player had pointed at before opening the window, such as adding a computer player. The line now stays empty until the pointer or the focus is on a setting of the window.
