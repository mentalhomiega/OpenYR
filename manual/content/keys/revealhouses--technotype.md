---
key: RevealHouses
scope: technotype
summary: "The houses that see what the object sees, such as `owner`, `team`, `all` or `none`."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "the owner, and its allies with `AllyReveal`"
---

`RevealHouses` is a Phobos key. The section of a country and `[AudioVisual]` can have a default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
RevealHouses=all
```
