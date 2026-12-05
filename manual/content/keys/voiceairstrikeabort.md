---
key: VoiceAirstrikeAbort
summary: "The sound played when a designator of this type, or one calling aircraft of this type, is lost while its airstrike is out."
see_also: [VoiceAirstrikeAttack, Airstrike]
when_omitted:
  kind: inherited
  note: "The aircraft type's value, then [AudioVisual] AirstrikeAbortSound."
---

`VoiceAirstrikeAbort` is an Ares key. When one of the player's designators is destroyed or leaves the map while the planes of its [`Airstrike`](/keys/airstrike/) are still out, the designator's `VoiceAirstrikeAbort` plays in place of `[AudioVisual] AirstrikeAbortSound`. A designator type without the key uses the value on the type of the strike's aircraft, and with neither the `[AudioVisual]` sound plays. An empty value or `none` plays nothing.

```ini title="rulesmd.ini"
[BORIS]
VoiceAirstrikeAbort=none
```
