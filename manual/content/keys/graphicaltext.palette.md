---
key: GraphicalText.Palette
summary: The palette file the won and lost banners of a side are drawn with.
see_also: [GraphicalText.Image]
when_omitted:
  kind: value
  value: "GRFXTXT.PAL"
---

`GraphicalText.Palette` is an Ares key for a side. Write the file name with its `.PAL` extension. When the local player's side names a file, the banner that [`GraphicalText.Image`](/keys/graphicaltext.image/) names, or `GRFXTXT.SHP` without it, is drawn with that palette instead of `GRFXTXT.PAL`. A file that cannot be found leaves `GRFXTXT.PAL`.

```ini title="rulesmd.ini"
[Allies] ; a Side
GraphicalText.Image=ALGRTXT.SHP
GraphicalText.Palette=ALGRTXT.PAL
```
