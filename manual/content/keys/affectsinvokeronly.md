---
key: AffectsInvokerOnly
summary: "Whether the warhead acts only on the object that fired it."
see_also: [AffectsInvokerOnly.Reverse, AllowDamageOnSelf, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`AffectsInvokerOnly` is a Phobos key. Area damage reaches the firer only with `DamageSelf` or `AllowDamageOnSelf`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AffectsInvokerOnly=yes
```
