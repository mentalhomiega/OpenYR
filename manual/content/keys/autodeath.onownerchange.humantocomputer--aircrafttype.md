---
key: AutoDeath.OnOwnerChange.HumanToComputer
scope: aircrafttype
summary: "Whether a change from a human-controlled owner to a computer one kills the object."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "the AutoDeath.OnOwnerChange value"
---

This Phobos key and [`AutoDeath.OnOwnerChange.ComputerToHuman`](/keys/autodeath.onownerchange.computertohuman/) decide which owner changes mark the object to die. With both on, every change does. With only this one on, only a change from a human player's house to a computer house does. With both off, none does.
