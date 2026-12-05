---
key: RemoveDisguise
summary: "With yes, a hit from this warhead strips the disguise of a soldier or vehicle, a permanent one included."
see_also: [PermaDisguise, DisguiseWhenStill, EffectsRequireVerses, "system:disguises"]
when_omitted:
  kind: value
  value: "no"
---

`RemoveDisguise` is a Phobos key. With `yes`, a soldier or vehicle this warhead hits loses its disguise, as long as it is alive when the hit lands. A spy goes back to its own look. A [`DisguiseWhenStill`](/keys/disguisewhenstill/) vehicle loses its terrain look and takes a new one once it stands still again.

The key also works on a [`PermaDisguise=yes`](/keys/permadisguise/) object, which damage alone never strips, and that object stays undisguised for the rest of the game. It reaches the same objects as the warhead's other extra effects, so [`EffectsRequireVerses`](/keys/effectsrequireverses/) and [`EffectsRequireDamage`](/keys/effectsrequiredamage/) apply. An object under the Iron Curtain loses its disguise too.

```ini title="rulesmd.ini"
[MySpyFinderWH] ; example Warhead
RemoveDisguise=yes
```
