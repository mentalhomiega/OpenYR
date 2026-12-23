---
key: AutoSaveObjectives
label: Objective saves
summary: Saves a campaign mission each time an objective is completed.
see_also: [AutoSaveMinutes]
when_omitted:
  kind: value
  value: "yes"
---

With `AutoSaveObjectives=yes`, the default, a campaign mission saves itself when the player completes an objective, and the save is named after it. With `no` it does not. Skirmish and multiplayer games make no such saves.

The **Objective saves** switch on the Game page of the settings sets the key. [Objective saves](/formats/save-games/#objective-saves) describes when a save is made, what it is called and which files it uses.

```ini title="RA2MD.INI"
[Options]
AutoSaveObjectives=no
```
