---
key: LiveMenuBackground
summary: Keeps the battlefield moving behind the in-game menus of a multiplayer match.
see_also: [SimulateWhileUnfocused]
when_omitted:
  kind: value
  value: "yes"
---

A multiplayer match carries on while a player has a menu open. With `LiveMenuBackground=yes`, the default, the battlefield keeps moving behind the menu. With `LiveMenuBackground=no` the picture holds still until the player returns to the match, as in the original game.

A campaign mission or a skirmish stops while a menu is open, so its picture holds still either way.

The **Live battlefield behind menus** switch in the Interface group of the Graphics settings page sets the key.

```ini title="RA2MD.INI"
[Options]
LiveMenuBackground=no
```
