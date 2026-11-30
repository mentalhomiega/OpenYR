---
key: LaunchSW.IgnoreDesignators
summary: "With no, the superweapons of LaunchSW fire only where one of the firing house's designators covers the cell."
see_also: [LaunchSW, SW.Designators, SW.AnyDesignator, DesignatorRange]
when_omitted:
  kind: value
  value: "yes"
---

`LaunchSW.IgnoreDesignators` is a Phobos key. By default a [`LaunchSW`](/keys/launchsw/) weapon does not look at designators. With `no`, a weapon that lists [`SW.Designators`](/keys/sw.designators/) or sets [`SW.AnyDesignator`](/keys/sw.anydesignator/) is skipped unless an object of the firing house or its allies that matches the list reaches the burst cell. A weapon with neither key is never skipped.
