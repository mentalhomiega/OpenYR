---
key: AirstrikeRechargeCue
scope: client-settings
label: Show airstrike recharge
summary: Shows when the player's airstrike call is refused because the airstrike is recharging.
see_also: [AirstrikeRechargeCue, AirstrikeRechargeTime, Airstrike]
when_omitted:
  kind: value
  value: "yes"
---

With `AirstrikeRechargeCue=yes`, the default, a designator of the player's, such as Boris, that marks a target while its airstrike is recharging keeps a steady red laser line on the target, and the messages show its name followed by "Charging...", at most once every five seconds. The line goes when the recharge ends or the designator drops the target. With `no`, nothing shows, as in Yuri's Revenge.

The **Show airstrike recharge** switch in the Interface group of the Graphics settings page sets the key. A mod or map can force the cue on or off for every player with [`AirstrikeRechargeCue`](/keys/airstrikerechargecue/#scope-global-rules) in `[AudioVisual]`, and that choice wins over this key. The cue changes only what the player sees, never the game.

```ini title="RA2MD.INI"
[Options]
AirstrikeRechargeCue=no
```
