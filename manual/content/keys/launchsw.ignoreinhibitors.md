---
key: LaunchSW.IgnoreInhibitors
summary: "With yes, the superweapons of LaunchSW fire even where an enemy inhibitor covers the cell."
see_also: [LaunchSW, SW.Inhibitors, SW.AnyInhibitor, InhibitorRange]
when_omitted:
  kind: value
  value: "no"
---

`LaunchSW.IgnoreInhibitors` is a Phobos key. Without it, a [`LaunchSW`](/keys/launchsw/) weapon is skipped when one of the enemy objects its [`SW.Inhibitors`](/keys/sw.inhibitors/) lists, or any enemy object with [`SW.AnyInhibitor`](/keys/sw.anyinhibitor/), reaches the burst cell. With `yes` the weapon fires anyway.
