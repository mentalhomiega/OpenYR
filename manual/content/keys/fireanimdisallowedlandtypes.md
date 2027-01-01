---
key: FireAnimDisallowedLandTypes
summary: "The kinds of land on which the animation lights no fire."
see_also: ["system:animation-settings"]
when_omitted:
  kind: value
  value: "water,rock,beach,ice with `Scorch=yes`, otherwise none"
---

`FireAnimDisallowedLandTypes` is a Phobos key. The list takes `clear`, `road`, `water`, `rock`, `wall`, `tiberium`, `beach`, `rough`, `ice`, `railroad`, `tunnel`, `weeds` and `none`.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
FireAnimDisallowedLandTypes=water,rock
```
