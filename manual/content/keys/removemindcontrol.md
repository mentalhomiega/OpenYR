---
key: RemoveMindControl
summary: "With yes, a hit from this warhead frees an object from conventional mind control."
see_also: [RemoveMindControl.Silent, MindClearedSound, MindControl, "system:mind-control"]
when_omitted:
  kind: value
  value: "no"
---

`RemoveMindControl` is a Phobos key. With `yes`, an object this warhead hits that a controller such as Yuri or the Mastermind holds is let go, as long as it is alive when the hit lands. It goes back to the house it was taken from and plays [`MindClearedSound`](/keys/mindclearedsound/), unless [`RemoveMindControl.Silent`](/keys/removemindcontrol.silent/#scope-warheadtype) is set. An object taken for good, by the psychic dominator or a [`MindControl.Permanent`](/keys/mindcontrol.permanent/#scope-warheadtype) warhead, stays with its new owner.

The key reaches the same objects as the warhead's other extra effects, so [`EffectsRequireVerses`](/keys/effectsrequireverses/) and [`EffectsRequireDamage`](/keys/effectsrequiredamage/) apply. The [`AffectsAllies`](/keys/affectsallies/) test is made against the owner the object has before it is freed, so a warhead meant to free the firer's own captured units needs `AffectsAllies=yes`, the default.

```ini title="rulesmd.ini"
[MyMindClearWH] ; example Warhead
RemoveMindControl=yes
RemoveMindControl.Silent=yes
```
