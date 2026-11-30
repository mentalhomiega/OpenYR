---
key: LaunchSW.RealLaunch
summary: "With no, the superweapons of LaunchSW fire even when the firing house does not own them or has them uncharged."
see_also: [LaunchSW]
when_omitted:
  kind: value
  value: "yes"
---

`LaunchSW.RealLaunch` is a Phobos key. With `yes`, each [`LaunchSW`](/keys/launchsw/) weapon fires only if the firing house owns it, has it charged and has not suspended it, and the shot then starts the recharge as a click would.

With `no`, the weapon fires whatever the house owns. The house's own copy of the weapon keeps its charge and its remaining recharge time.
