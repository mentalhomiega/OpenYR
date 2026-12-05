---
key: IdleAnim.OfflineAction
scope: shieldtype
summary: "What the idle animation does while the shield is off line."
see_also: ["system:shields"]
when_omitted:
  kind: value
  value: "hides"
---

One of `none`, `hides`, `temporal`, `paused` and `pausedtemporal`. `hides` removes the animation, `paused` stops it and `temporal` draws it as an object under a temporal weapon is drawn; `none` leaves it running. A shield is off line only with [`Powered=yes`](/keys/powered/#scope-shieldtype). See [Idle animation](/systems/shields/#idle-animation).
