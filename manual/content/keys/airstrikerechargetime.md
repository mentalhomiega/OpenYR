---
key: AirstrikeRechargeTime
summary: "The frames between airstrike calls."
see_also: [EliteAirstrikeRechargeTime, Airstrike, AirstrikeRechargeAnyTarget, AirstrikeRechargeCue]
when_omitted:
  kind: value
  value: "0"
---

After the last plane of an airstrike leaves the map or is destroyed, the object cannot call another airstrike for this many frames. The count does not start when the airstrike is called. An elite object waits [`EliteAirstrikeRechargeTime`](/keys/eliteairstrikerechargetime/) instead. With [`AirstrikeRechargeAnyTarget=no`](/keys/airstrikerechargeanytarget/) the recharge refuses only a call on the last strike's target. A designator such as Boris that keeps attacking the same structure keeps marking it and calls the next airstrike at its first mark after the recharge ends.
