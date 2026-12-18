---
key: CameoLabelPlates
scope: client-settings
label: Player setting
summary: Draws a dark plate behind the queued unit count and the Hold and Ready labels on sidebar cameos.
when_omitted:
  kind: value
  value: "yes"
---

With `CameoLabelPlates=yes`, the default, the queued unit count and the Hold and Ready labels sit on a dark plate, so they read over any cameo. With `no` they are drawn straight on the cameo. The modern interface style alone has plates; the original style never draws them.

The **Dark plates behind cameo labels** switch on the Debug settings page sets the key. A value in the rules, or in UIMD.INI, overrides it for every player.

```ini title="RA2MD.INI"
[Options]
CameoLabelPlates=no
```
