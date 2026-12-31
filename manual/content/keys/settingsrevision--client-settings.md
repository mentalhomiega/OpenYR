---
key: SettingsRevision
scope: client-settings
summary: Marks which defaults a settings file was written with.
see_also: [CombatSelectionFirst]
when_omitted:
  kind: value
  value: "0"
---

The game writes `SettingsRevision=1` to the `[Options]` section of `RA2MD.INI` with every save of the settings. It is not meant to be edited.

Each save stores every setting, also one that was never changed, so a new default does not reach an existing file by itself. A file with a lower number, or without the key, starts once with the new default of [`CombatSelectionFirst`](/keys/combatselectionfirst/). The next save stores the number, and the values in the file count from then on.
