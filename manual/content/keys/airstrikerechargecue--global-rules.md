---
key: AirstrikeRechargeCue
scope: global-rules
label: Force the airstrike recharge cue on or off from the rules or a map
summary: Turns the airstrike recharge cue on or off for every player.
see_also: [AirstrikeRechargeCue, AirstrikeRechargeAnyTarget, Airstrike]
when_omitted:
  kind: value
  value: "auto, so the player decides"
---

`AirstrikeRechargeCue=yes` in `[AudioVisual]` shows every player [the airstrike recharge cue](/keys/airstrikerechargecue/#scope-client-settings), `no` hides it, and any other value, such as `auto`, takes back a force that an earlier file set. It wins over the player's option.

The game reads the key from the rules file, from a mod's rules overlay and from a map's own rule overrides, in that order, and the last file that names it decides. The setting is kept in saved games with the rest of the rules. It changes only what players see, never the game.

```ini title="rulesmd.ini"
[AudioVisual]
AirstrikeRechargeCue=no
```
