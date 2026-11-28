---
key: AutoDeath.OnOwnerChange
scope: aircrafttype
summary: "With yes, an object dies after its owner changes."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "no"
---

`AutoDeath.OnOwnerChange` is a Phobos key. With `yes`, any change of owner, such as mind control, its release or a capture, marks the object, and it dies on its next check under the new owner. It sets the default of [`AutoDeath.OnOwnerChange.HumanToComputer`](/keys/autodeath.onownerchange.humantocomputer/) and [`AutoDeath.OnOwnerChange.ComputerToHuman`](/keys/autodeath.onownerchange.computertohuman/); when only one of them ends up on, only a change of control in that direction counts. A passenger is not marked when [`AutoDeath.AllowLimboed`](/keys/autodeath.allowlimboed/) is off.
