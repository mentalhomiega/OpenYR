---
key: MenuBattle
scope: client-settings
label: Player setting
summary: Plays a battle between computer players behind the modern menus.
see_also: [MenuBattleViewHeight]
when_omitted:
  kind: value
  value: "yes"
---

With `MenuBattle=yes`, the default, a battle between computer players plays behind the modern menus in place of the title art, and stops when a game starts. With `no` the title art shows. The classic menu style shows its own art either way.

The **Battle behind the menus** switch on the Debug settings page sets the key.

```ini title="RA2MD.INI"
[Options]
MenuBattle=no
```
