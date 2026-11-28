---
title: Add Ares tunnel networks
category: feature
release: 0.2.0
targets:
- type: key
  id: Tunnel
  effect: added
- type: key
  id: MaxSize
  effect: added
- type: key
  id: Passengers
  scope: tunneltype
  effect: added
- type: system
  id: tunnel-networks
  effect: added
credit: [MentalHomiega]
---

Structures with `Tunnel=` naming a network in `[TunnelTypes]` are entrances to it. A house's entrances to one network share one hold: infantry and vehicles up to the network's `Passengers` and `MaxSize` go in at one entrance and can leave by any other. The hold dies with the house's last entrance, crediting its destroyer, and comes out when the last entrance is sold. Rules without `[TunnelTypes]` are unaffected.
