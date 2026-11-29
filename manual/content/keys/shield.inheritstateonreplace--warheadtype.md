---
key: Shield.InheritStateOnReplace
scope: warheadtype
summary: "With yes, a shield attached by Shield.ReplaceOnly takes the share of strength of the shield it replaces."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

The new shield has the same share of its own `Strength` as the removed one had, so a removed shield that was down gives a shield that is down. Its respawn and self-healing timers start afresh. See [Attaching and removing](/systems/shields/#attaching-and-removing).
