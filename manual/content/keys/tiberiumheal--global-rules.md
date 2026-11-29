---
key: TiberiumHeal
scope: global-rules
label: Healing interval
see_also: ["system:repair"]
when_omitted:
  kind: value
  value: ".0167"
---

Without Ares tiberium healing, the game reads this value and counts it in the rules checksum, but nothing uses it, and `0` is safe.

With [`TiberiumHealEnabled=yes`](/keys/tiberiumhealenabled/) in `[General]`, it is the number of minutes between heal steps for an object on Tiberium, unless the Tiberium type sets its own [`Heal.Delay`](/keys/heal.delay/). Keep it above 0 there: a value under one frame heals every frame.
