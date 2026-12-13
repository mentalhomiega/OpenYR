---
key: File.LoadScreenWide
summary: The widescreen picture behind the loading screen of a skirmish or multiplayer match for a player of the country.
see_also: ["system:loading-screens", "File.LoadScreenWidePAL", "File.LoadScreen"]
when_omitted:
  kind: computed
  note: The blurred copy of the country's own picture in the modern menu style, and black bars in the classic one.
---

`File.LoadScreenWide` is an OpenYR key. Write the file name with its extension: `.PNG`, `.JPG` and `.JPEG` files are read at 24-bit colour, a `.PCX` file as a PCX picture with its own palette, and any other as a SHP file drawn with [`File.LoadScreenWidePAL`](/keys/file.loadscreenwidepal/).

On a window wider than 4:3 the picture fills the whole window, enlarged until it covers it with its proportions kept, and the loading screen's 800 by 600 layout is drawn in the middle, over it. The country's name, special unit, description, the map preview and the player rows keep their places in that layout, and the country's own picture is replaced by the part of the wide picture beneath it. On a 4:3 window the key does nothing and the country's [`File.LoadScreen`](/keys/file.loadscreen/) or stock picture is shown. A picture the game cannot read is ignored, and the bars are filled as for a country with no key. [Loading screens](/systems/loading-screens/#a-wide-screen) describes them.

```ini title="rules.ini"
[Americans]
File.LoadScreenWide=LSWIDEUSA.PCX
```
