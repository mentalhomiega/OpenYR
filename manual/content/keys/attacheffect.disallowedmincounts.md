---
key: AttachEffect.DisallowedMinCounts
summary: "The fewest working instances of each cumulative DisallowedTypes type that count as having it, one entry for each type."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Entries match [`AttachEffect.DisallowedTypes`](/keys/attacheffect.disallowedtypes/) in order, and a type past the end of the list takes the last entry. For groups, they match the groups' types in the order the types are defined. A type that is not cumulative ignores them. See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
