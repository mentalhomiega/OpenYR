---
key: CameoLabelPlates
scope: global-rules
label: Rules and map setting
summary: Turns the dark plates behind cameo labels on or off for every player.
when_omitted:
  kind: context-dependent
  note: UIMD.INI's value applies, and without one each player's own setting.
---

`CameoLabelPlates=yes` in the rules' `[Sidebar]` section draws dark plates behind the queued unit count and the Hold and Ready labels for every player, and `no` removes them. A map can set it in its own `[Sidebar]` section. The rules win over UIMD.INI, and both win over the player's setting. Any other value, such as `auto`, takes back a choice an earlier file made.

The modern interface style alone has plates; the original style never draws them.

```ini title="RULESMD.INI"
[Sidebar]
CameoLabelPlates=yes
```
