---
title: Open the map list without a wait
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The first Change Map of a run read every listed map before the list opened, which froze the window for almost three seconds with Mental Omega's 606 maps. The list now opens at once and reads the player counts while it is open. A map whose count is not known yet shows "...".
