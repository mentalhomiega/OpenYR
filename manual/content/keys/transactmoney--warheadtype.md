---
key: TransactMoney
scope: warheadtype
label: Credits on impact
summary: "The credits the firing house gains where the warhead bursts; a negative number takes them."
see_also: [TransactMoney.Display.AtFirer]
when_omitted:
  kind: value
  value: "0"
---

`TransactMoney` is a Phobos key. A projectile burst of this warhead gives the firing house the credits, or takes them with a negative value, and the house cannot go below 0 credits. A burst with no firing house pays nobody.

`TransactMoney.Display=yes` shows the change as green `+$` or red `-$` text that rises from the burst point, to the local player. `TransactMoney.Display.Houses` (default `all`) lists the players who see it, judged from the firing house: `owner`, `allies`, `enemies`, `neutral`, `team` or `all`. `TransactMoney.Display.Offset` (default `0,0`) moves the text by that many pixels. See [`TransactMoney.Display.AtFirer`](/keys/transactmoney.display.atfirer/) to show it over the firer.

```ini title="rulesmd.ini"
[BountyWH]
TransactMoney=300
TransactMoney.Display=yes
TransactMoney.Display.Offset=0,-10
```

`LaunchSW.DisplayMoney`, `LaunchSW.DisplayMoney.Houses` and `LaunchSW.DisplayMoney.Offset` work the same way for the `Money.Amount` of a superweapon that [`LaunchSW`](/keys/launchsw/) fires.
