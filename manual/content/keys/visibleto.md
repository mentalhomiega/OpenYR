---
key: VisibleTo
summary: "The players who see the animation, as seen from its owner."
see_also: [VisibleTo.ConsiderInvokerAsOwner, "system:animation-settings"]
when_omitted:
  kind: value
  value: "`all`"
---

`VisibleTo` is a Phobos key. The list takes `owner`, `allies`, `enemies`, `neutral`, `all` and `none`. Spectators always see it.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
VisibleTo=owner,allies
```
