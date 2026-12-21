---
title: Low-power structure wear
summary: "With Ares Degrade.Enabled, a house short of power slowly loses strength on its structures."
category: buildings-economy
keys:
  - Degrade.Enabled
---

Without this key, a house short of power [loses some of its functions](/systems/power/#what-low-power-costs) but its structures keep their strength. With [`Degrade.Enabled=yes`](/keys/degrade.enabled/) in `[General]`, a house whose power output is below its drain also loses strength on its structures, as in Tiberian Dawn and the first Red Alert.

Every [`DamageDelay`](/keys/damagedelay/) minutes, each structure of a house short of power takes damage from the [`C4Warhead`](/keys/c4warhead/), with no attacker:

- A structure that needs power (a negative `Power`) loses `Degrade.AmountConsumer` hitpoints, 1 by default; any other loses `Degrade.AmountNormal`, 0 by default. A structure type's own `Degrade.Amount` replaces both.
- A structure stops wearing down once its strength is at or below `Degrade.Percentage` of its full strength, by default the yellow health level [`ConditionYellow`](/keys/conditionyellow/). A structure type's own `Degrade.Percentage` replaces it.
- The structures of a `MultiplayPassive=yes` country do not wear down; `Degrades` on a country, or on a house in a campaign map, decides otherwise.

The damage is an ordinary hit, so armor and the Iron Curtain apply. The Ares documentation does not say how low "low power" is; we count any shortfall, as the low-power warning does.
