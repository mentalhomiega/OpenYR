---
key: File.LoadScreenWidePAL
summary: The palette the country's widescreen loading picture is drawn with.
see_also: ["system:loading-screens", "File.LoadScreenWide"]
when_omitted:
  kind: computed
  note: A PNG, JPEG or PCX widescreen picture needs none, since it carries its own colours. A SHP picture with no palette is ignored.
---

`File.LoadScreenWidePAL` is an OpenYR key. Write the file name with its `.PAL` extension. The key only has an effect together with [`File.LoadScreenWide`](/keys/file.loadscreenwide/), and only when that picture is a SHP file.
