---
key: CameoLabelPlates
scope: ui-controls
label: Interface control
summary: Turns the dark plates behind cameo labels on or off for every player, unless the rules set them.
when_omitted:
  kind: context-dependent
  note: Each player's own setting applies, unless the rules set the key.
---

`CameoLabelPlates=yes` in UIMD.INI's `[Sidebar]` section draws dark plates behind the queued unit count and the Hold and Ready labels whatever the player has chosen, and `no` removes them. A value in the rules or the map wins over this one. Any other value, such as `auto`, leaves the choice to the player.

The modern interface style alone has plates; the original style never draws them.

```ini title="UIMD.INI"
[Sidebar]
CameoLabelPlates=no
```
