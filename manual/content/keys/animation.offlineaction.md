---
key: Animation.OfflineAction
summary: "What happens to the animation while a Powered effect has no power."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "Hides"
---

`Hides` removes the animation until the power returns. `None`, `Temporal`, `Paused` and `PausedTemporal` leave it playing. See [Animation](/systems/attached-effect-types/#animation).
