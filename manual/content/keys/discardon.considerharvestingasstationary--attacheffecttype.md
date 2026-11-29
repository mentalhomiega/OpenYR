---
key: DiscardOn.ConsiderHarvestingAsStationary
scope: attacheffecttype
summary: "With yes, a harvesting object counts as stationary; with no, it counts as harvesting."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: inherited
  note: "[General] DiscardOn.ConsiderHarvestingAsStationary, which is yes by default."
---

DiscardOn=harvesting works only with `no`. Then a still object sent to harvest the Tiberium it stands on, but not yet harvesting, meets no discard condition at all. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
