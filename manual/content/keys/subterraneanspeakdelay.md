---
key: SubterraneanSpeakDelay
summary: "Minutes the subterranean unit detected line waits before it may play again."
see_also: [SpeakDelay, StealthSpeakDelay, "SensorArray.Warn", "system:cloaking"]
when_omitted:
  kind: value
  value: "0"
---

`SubterraneanSpeakDelay` is an Ares key in `[AudioVisual]`. After `EVA_SubterraneanUnitDetected` plays, it waits this many minutes before it plays again, whatever object is detected next. With the default 0 the line plays for every detection of an underground object that raises a radar event. The wait is scaled by the game speed setting, as [`SpeakDelay`](/keys/speakdelay/) is, and it is not kept in a saved game, so loading one starts it afresh.

```ini title="rulesmd.ini"
[AudioVisual]
SubterraneanSpeakDelay=1.5
```
