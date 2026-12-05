---
key: RadarColor
scope: terraintype
label: Terrain object preview color
when_omitted:
  kind: computed
  note: The first color of the type's shape artwork, or black when the type has no shape loaded.
---

A cell that holds a terrain object, such as a tree, is drawn in the object type's `RadarColor`, mixed with the ground color, on the map preview the game draws itself: the random map dialog's preview, and the preview it writes into a multiplayer map it saves. Write the value as three numbers for red, green and blue, each from 0 to 255. A value that is not three numbers leaves the artwork color in place.

The in-game radar does not read it: it draws every terrain object in the same light tan.

```ini title="rulesmd.ini"
[TREE01] ; example TerrainType
RadarColor=20,90,20
```
