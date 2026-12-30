---
key: LoadingTheme
scope: scenarios
label: Mission loading theme
summary: "The theme a campaign mission plays while it loads."
see_also: ["system:loading-screens"]
when_omitted:
  kind: value
  value: "LOADING"
---

The value names a theme from the theme file. It starts when the mission's loading screen appears and ends when the mission starts. `none` plays nothing. Without the key the theme `LOADING` plays. A name that the theme file lacks plays nothing and is reported in the debug log. An Ares key.

```ini title="map file"
[Basic]
LoadingTheme=FoehnLoad
```
