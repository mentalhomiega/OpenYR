---
key: AirstrikeRechargeAnyTarget
scope: global-rules
label: Airstrike recharge refuses every target
summary: Whether a recharging airstrike refuses a call on any target, or only on the last strike's target.
see_also: [AirstrikeRechargeTime, Airstrike, AirstrikeRechargeCue]
when_omitted:
  kind: value
  value: "yes"
---

`AirstrikeRechargeAnyTarget` is an OpenTS key, read from `[General]`. With `AirstrikeRechargeAnyTarget=yes`, the default, a designator such as Boris cannot call planes until [`AirstrikeRechargeTime`](/keys/airstrikerechargetime/) frames have passed since the last plane of its previous strike left the map or was destroyed, whatever it marks.

With `no`, the game uses the Yuri's Revenge rule: during the recharge, only a call on the same target as the last strike is refused. The designator forgets that target when it changes or drops its target, for example on a stop order, so a stop order followed by a new order on the same structure calls the planes at once.

```ini title="rulesmd.ini"
[General]
AirstrikeRechargeAnyTarget=no
```
