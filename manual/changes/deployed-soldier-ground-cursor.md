---
title: "Show when ground is out of a deployed soldier's reach"
category: fix
release: 0.2.0
targets:
- type: key
  id: DeployFire
  effect: changed
credit:
- MentalHomiega
---

With the force-fire key held, a deployed `DeployFire=yes` soldier now shows the no-move cursor over ground that its deployed weapon cannot reach, as in Yuri's Revenge. Before, it showed the attack cursor.
