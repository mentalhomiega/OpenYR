---
key: BlockedPlacementCross
scope: global-rules
label: Force the cross on blocked building spots on or off from the rules or a map
summary: Turns the cross over blocked placement cells on or off for every player.
see_also: [BlockedPlacementCross]
when_omitted:
  kind: value
  value: "auto, so the player decides"
---

`BlockedPlacementCross=yes` in `[AudioVisual]` shows every player [the cross on blocked building spots](/keys/blockedplacementcross/#scope-client-settings), `no` hides it, and any other value, such as `auto`, takes back a force that an earlier file set. It wins over the player's option.

The game reads the key from the rules file, from a mod's rules overlay and from a map's own rule overrides, in that order, and the last file that names it decides. The setting is kept in saved games with the rest of the rules. It changes only what players see, never the game.

```ini title="rulesmd.ini"
[AudioVisual]
BlockedPlacementCross=no
```
