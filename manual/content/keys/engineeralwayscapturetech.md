---
key: EngineerAlwaysCaptureTech
summary: With yes, an engineer captures a tech structure whatever its strength.
see_also: [EngineerCaptureLevel, MultiplayPassive, "system:capture"]
when_omitted:
  kind: value
  value: "yes"
---

`EngineerAlwaysCaptureTech` is an Ares key. A tech structure is one whose first owner was a country with [`MultiplayPassive=yes`](/keys/multiplaypassive/), such as an oil derrick placed for the neutral house; it stays a tech structure after it is captured.

With `yes`, one engineer captures a non-allied tech structure even when its strength is above [`EngineerCaptureLevel`](/keys/engineercapturelevel/), and a player's engineer shows the enter cursor over it. With `no`, a tech structure follows `EngineerCaptureLevel` like any other structure. The key matters only where [the capture level decides](/systems/capture/#damaging-it-instead).

```ini title="rulesmd.ini"
[General]
EngineerCaptureLevel=.5
EngineerAlwaysCaptureTech=no
```
