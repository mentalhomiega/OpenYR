---
key: StealthSpeakDelay
summary: "Minutes the cloaked unit detected line waits before it may play again."
see_also: [SpeakDelay, SubterraneanSpeakDelay, "SensorArray.Warn", "system:cloaking"]
when_omitted:
  kind: value
  value: "0"
---

`StealthSpeakDelay` is an Ares key in `[AudioVisual]`. After `EVA_CloakedUnitDetected` plays, it waits this many minutes before it plays again, whatever object is detected next. With the default 0 the line plays for every detection that raises a radar event. The wait is scaled by the game speed setting, as [`SpeakDelay`](/keys/speakdelay/) is, and it is not kept in a saved game, so loading one starts it afresh.

```ini title="rulesmd.ini"
[AudioVisual]
StealthSpeakDelay=1.5
```
