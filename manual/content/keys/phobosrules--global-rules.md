---
key: PhobosRules
scope: global-rules
summary: "Whether the mod is written for Phobos, so that what Phobos changes without a key applies."
see_also: ["system:phobos-general-keys"]
when_omitted:
  kind: computed
  note: "Yes when the rules declare any type in a Phobos list such as [ShieldTypes] or [DigitalDisplayTypes], otherwise no."
---

Phobos changes some behavior without a key of its own. With `PhobosRules=no`, or without a Phobos list of types, the game keeps the behavior of Yuri's Revenge and Ares there. Keys that a mod sets work either way.

```ini title="rulesmd.ini"
[General]
PhobosRules=yes
```
