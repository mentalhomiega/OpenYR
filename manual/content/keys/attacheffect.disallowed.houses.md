---
key: AttachEffect.Disallowed.Houses
summary: "The houses whose effects count for the weapon's disallowed effect tests, judged from the firer's owner toward each effect's invoker."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "all"
---

An effect's house is its invoker's owner, or the house that attached it once the invoker is gone. Takes the values of other Phobos `AffectsHouse` keys, such as `owner`, `allies` and `enemies`. See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
