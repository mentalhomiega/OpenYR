---
title: Floating credit text (Phobos)
category: feature
release: 0.2.0
targets:
- type: key
  id: TransactMoney
  effect: added
- type: key
  id: TransactMoney.Display.AtFirer
  effect: added
- type: key
  id: DisplayIncome.AllowAI
  effect: added
- type: key
  id: DisplayIncome.Delay
  effect: added
- type: key
  id: DrainMoneyDisplay.OnTarget
  effect: added
- type: key
  id: DrainMoneyDisplay.OnTarget.UseDisplayIncome
  effect: added
- type: key
  id: PassengerDeletion.DisplaySoylentOffset
  effect: added
credit: [MentalHomiega]
---

Warheads can pay or take credits with `TransactMoney` and show the change as text, `LaunchSW.DisplayMoney` shows a launched superweapon's cost, `DisplayIncome` shows what a refinery, slave miner or grinder earns, and `DrainMoneyDisplay` shows drained credits. Each display key has `.Houses` and `.Offset` forms.
