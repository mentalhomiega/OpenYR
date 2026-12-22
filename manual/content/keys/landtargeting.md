---
key: LandTargeting
summary: "How the object attacks targets on land."
see_also: [NavalTargeting]
when_omitted:
  kind: value
  value: "0"
---

Sets how the object treats a target on land, which is anywhere other than water or a beach:

| Value | Effect |
| --- | --- |
| `0` | Normal [weapon choice](/systems/target-selection/#which-weapon-the-score-assumes). |
| `1` | The object does not fire at objects on the ground on land, or at land cells. |
| `2` | The object fires its secondary weapon at objects on the ground on land, and at any cell that is not water, a beach included. A [naval](/keys/naval/) object also fires it at a bridge over water. |

With `2`, the object takes no target on its own when the target is on the ground and its cell is not water. A beach cell is not water here. An order can still set such a target.

An object on a bridge counts as on land.

```ini title="rulesmd.ini"
[BSUB] ; Boomer
LandTargeting=2
```
