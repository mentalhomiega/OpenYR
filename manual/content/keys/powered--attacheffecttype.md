---
key: Powered
scope: attacheffecttype
summary: "With yes, the attached effect does nothing while its object is shut down, stunned by an EMP or a structure without power."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

The effect keeps counting down while it does nothing. [`Animation.OfflineAction`](/keys/animation.offlineaction/) decides whether its animation stays. See [Duration](/systems/attached-effect-types/#duration).
