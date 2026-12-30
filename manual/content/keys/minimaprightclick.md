---
key: MinimapRightClick
label: Minimap right click
summary: Lets a right click on the minimap move the view in the Modern control scheme.
when_omitted:
  kind: value
  value: "no"
---

With `MinimapRightClick=yes`, a right click on the minimap centers the view on the place clicked and keeps the selection. Without it, a right click there clears the selection, as it does on the map.

The Classic control scheme moves the view whatever the key says, since Yuri's Revenge does. The **Minimap right click** switch on the Keyboard settings page sets the key, and shows as on in the Classic scheme.

```ini title="RA2MD.INI"
[Options]
MinimapRightClick=yes
```
