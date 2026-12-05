---
key: GraphicalText.Image
summary: The shape whose frames are the banners shown when a mission or match is won or lost, for a side.
see_also: [GraphicalText.Palette]
when_omitted:
  kind: value
  value: "GRFXTXT.SHP"
---

`GraphicalText.Image` is an Ares key for a side. Write the file name with its `.SHP` extension. When the local player's side names a file, the banner drawn in the middle of the view at the end of a mission or match comes from that file instead of `GRFXTXT.SHP`. Its frames are, in order, a campaign mission won and lost, then a multiplayer match won and lost, so it needs at least four. A file that cannot be found leaves the text caption in place of the banner.

```ini title="rulesmd.ini"
[Allies] ; a Side
GraphicalText.Image=ALGRTXT.SHP
```
