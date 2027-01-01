---
title: Limit factory plants, cloning vats and factory bonuses
category: feature
release: 0.2.0
targets:
- type: key
  id: FactoryPlant.AllowTypes
  effect: added
- type: key
  id: FactoryPlant.DisallowTypes
  effect: added
- type: key
  id: FactoryPlant.MaxCount
  effect: added
- type: key
  id: Cloning.Powered
  effect: added
- type: key
  id: ExcludeFromMultipleFactoryBonus
  effect: added
credit: [MentalHomiega]
---

Structures in `rulesmd.ini` can limit which types a factory plant makes cheaper and how many plants count, make cloning vats need power, and leave a factory out of the bonus for several factories.
