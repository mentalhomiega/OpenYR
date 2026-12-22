---
key: Cloakable
scope: aircrafttype
summary: "Whether an object of this type cloaks itself, or whether an attached effect lets its object cloak."
when_omitted:
  kind: value
  value: "no"
---

With `Cloakable=yes`, an object of this type [cloaks itself](/systems/cloaking/) whenever nothing holds it back. An aircraft does so only in Ares rules, which declare [armor types](/systems/armor-types/), and then in the air as well; otherwise it ignores the flag.
