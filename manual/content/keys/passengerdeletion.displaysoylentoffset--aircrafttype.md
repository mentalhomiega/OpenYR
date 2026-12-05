---
key: PassengerDeletion.DisplaySoylentOffset
scope: aircrafttype
label: Refund text offset
summary: "The pixels, as X,Y, that the refund text of an erased passenger moves from the transport's centre."
see_also: [PassengerDeletion.DisplaySoylent]
when_omitted:
  kind: value
  value: "0,0"
---

`PassengerDeletion.DisplaySoylentOffset` is a Phobos key. It moves the text that [`PassengerDeletion.DisplaySoylent`](/keys/passengerdeletion.displaysoylent/) shows on the screen; a negative Y raises it.

```ini title="rulesmd.ini"
[FV]
PassengerDeletion.DisplaySoylentOffset=0,-20
```
