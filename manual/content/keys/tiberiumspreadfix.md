---
key: TiberiumSpreadFix
summary: Whether a queued ore cell that can no longer spread leaves the spread queue.
see_also: [TiberiumSpreads, Spread, SpreadPercentage, "system:tiberium"]
when_omitted:
  kind: value
  value: "no"
---

With `no`, as in Yuri's Revenge, a cell that has been harvested bare or too low stays in the [spread queue](/systems/tiberium/#spread) while two or more of its neighbors could take ore. It goes back to the front each time and uses up one spread of the pass, so ore spreads more slowly the more of it has been harvested, and in the end hardly at all.

With `yes`, such a cell leaves the queue at no cost to the pass, and ore keeps spreading at full speed around a harvested field. Phobos has this key too, where it is on by default.

```ini title="rulesmd.ini"
[General]
TiberiumSpreadFix=yes
```
