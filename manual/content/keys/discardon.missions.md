---
key: DiscardOn.Missions
summary: "Missions during which an effect with DiscardOn=mission is discarded."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Write the [mission](/reference/enums/mission/) names, such as `Guard`, `Area Guard`, `Harvest` or `Selling`. An unknown name is logged and left out. For an object of a house no player controls, [`DiscardOn.AIMissions`](/keys/discardon.aimissions/) replaces the list when it is set. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
