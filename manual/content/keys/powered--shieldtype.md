---
key: Powered
scope: shieldtype
label: Shield needs power
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "no"
---

A `Powered=yes` shield goes off line while its object is shut down or stunned by an EMP, or is a structure that is switched off or short of power. An off-line shield takes no hits, so they reach the object, and its self-healing and respawn waits pause. See [Recovering](/systems/shields/#recovering).
