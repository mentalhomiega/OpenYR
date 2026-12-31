---
key: EngineerCaptureLevel
summary: The fraction of maximum strength at or below which an engineer captures an enemy structure instead of damaging it.
see_also: ["system:capture", EngineerDamage, EngineerAlwaysCaptureTech]
when_omitted:
  kind: value
  value: "1"
---

An engineer that enters a non-allied structure captures it when the structure's strength is at or below this fraction of its maximum. Above it, the structure loses [`EngineerDamage`](/keys/engineerdamage/) of its maximum strength and keeps its owner. The engineer is used up either way.

The value applies outside a campaign while the Multi Engineer option is on. In a campaign, and with the option off, one engineer captures a structure at any strength. [Damaging it instead](/systems/capture/#damaging-it-instead) lists every combination and the structures that are exempt.

The pointer of a player's engineer follows the same rule. Over a structure that the engineer can capture now, it is the enter cursor; over one that he only damages, it is the detonate cursor, or the cursor [`[MouseCursors]`](/systems/superweapons/#named-cursors) defines as `EngineerDamage`.

```ini title="rulesmd.ini"
[General]
EngineerCaptureLevel=35%
EngineerDamage=34%
```

With these values three engineers take a structure at full strength: the first leaves it at 66%, the second at 32%, and the third captures it.
