---
key: AutoDeath.OnOwnerChange.ComputerToHuman
scope: aircrafttype
summary: "Whether a change from a computer owner to a human-controlled one kills the object."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "the AutoDeath.OnOwnerChange value"
---

This Phobos key and [`AutoDeath.OnOwnerChange.HumanToComputer`](/keys/autodeath.onownerchange.humantocomputer/) decide which owner changes mark the object to die. With both on, every change does. With only this one on, only a change from a computer house to a human player's house does. With both off, none does.
