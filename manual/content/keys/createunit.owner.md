---
key: CreateUnit.Owner
summary: "Picks the house that owns the created unit."
when_omitted:
  kind: value
  value: "Victim"
---

`CreateUnit.Owner` is a Phobos key and takes `Invoker`, `Killer`, `Victim`, `Civilian`, `Special`, `Neutral` or `Random`. `Civilian` names the first house whose side is Civilian (Neutral in the stock rules), `Special` and `Neutral` name the houses of those names and `Random` picks any house with the synced generator. `Invoker`, `Killer` and `Victim` all give the animation's own house: the firing house for an animation a warhead starts, the destroyed vehicle's house for its destroy animation. An animation started with no owner has no house, so the unit goes to the Civilian side's house.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.Owner=Civilian
```
