---
title: Give a map house the type lists of the country it plays
category: fix
release: 0.2.0
targets:
- type: key
  id: Country
  effect: changed
credit: [MentalHomiega]
---

A house of a mission map that names its country with `Country=` took the country's factors but not its `VeteranInfantry`, `VeteranUnits`, `VeteranAircraft`, `VeteranBuildings`, `AI.PowerPlants`, `ParaDrop.*` and `AttachEffect.*` keys. It now has them all, as the original does, which uses the country itself. In Mental Omega the paratroopers of a mission's American house now arrive in the American plane.
