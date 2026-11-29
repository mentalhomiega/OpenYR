---
key: IdleAnim
scope: shieldtype
label: Shield idle animation
summary: "The looping animation shown on the object while the shield is up."
see_also: ["system:shields", "IdleAnim.ConditionYellow", "IdleAnim.ConditionRed", "IdleAnimDamaged"]
when_omitted:
  kind: value
  value: "none"
---

The animation loops until the shield goes down, goes off line (see [`IdleAnim.OfflineAction`](/keys/idleanim.offlineaction/)) or the object leaves the map or cloaks. It is attached to the object and draws at its centre. See [Idle animation](/systems/shields/#idle-animation).
