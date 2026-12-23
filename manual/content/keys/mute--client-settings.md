---
key: Mute
scope: client-settings
label: Mute
summary: Silences all sound and keeps the volume levels.
see_also: [MasterVolume]
when_omitted:
  kind: value
  value: "no"
---

`Mute=yes` in the `[Audio]` section of `RA2MD.INI` silences all sound. The volume levels are kept, so `no`, the default, brings them back as they were.

The Audio page shows the key as the **Mute** switch.

```ini title="RA2MD.INI"
[Audio]
Mute=yes
```
