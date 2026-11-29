---
key: RadialIndicatorVisibility
summary: "Which other players see a selected structure's radial indicator, as seen from the structure's owner."
see_also: [HasRadialIndicator, CanTargetHouses]
when_omitted:
  kind: value
  value: "only the owner sees it"
---

`RadialIndicatorVisibility` is a Phobos key in `[AudioVisual]`. The owning player always sees the ring of a selected [`HasRadialIndicator=yes`](/keys/hasradialindicator/) structure. When the key is set, an observer sees it too, and so does any player whose house the list allows, judged from the structure's owner. The list takes the names [`CanTargetHouses`](/keys/cantargethouses/) takes, such as `allies`, `enemies` or `all`. The ring still shows only while the structure is switched on.

```ini title="rulesmd.ini"
[AudioVisual]
RadialIndicatorVisibility=allies ; allied players see each other's gap generator rings
```
