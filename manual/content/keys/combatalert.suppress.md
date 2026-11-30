---
key: CombatAlert.Suppress
summary: "With yes, a hit from this warhead raises no combat alert."
when_omitted:
  kind: value
  value: "yes when Malicious=no, else no"
---

`CombatAlert.Suppress` is a Phobos key. With `no`, a warhead with [`Malicious=no`](/keys/malicious/) raises combat alerts.

```ini title="rulesmd.ini"
[MyQuietWH] ; example Warhead
CombatAlert.Suppress=yes
```
