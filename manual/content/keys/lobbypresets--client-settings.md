---
key: LobbyPresets
scope: client-settings
label: Lobby presets
summary: Shows Save, Load and Delete for named skirmish setups in the skirmish lobby.
see_also: [LobbyPresets]
when_omitted:
  kind: value
  value: "yes"
---

With `LobbyPresets=yes`, the default, the skirmish lobby shows a bar with a name box and **Save**, a box of saved presets, **Load** and **Delete**. A preset holds the map, the game mode and options a mod declares, and each seat with its kind, country, colour, start and team. **Save** with a name that exists replaces that preset. **Load** puts the preset into the lobby; when the preset's map is not on hand, the lobby keeps its own map.

Presets are kept per player in `LobbyPresets.ini` in the user folder, one `Preset <name>` section each. A name is trimmed, loses the characters `[`, `]`, `=` and `;`, and holds at most 32 bytes. With `LobbyPresets=no` the bar is hidden and the file is left as it is.

The **Lobby presets** switch on the Graphics settings page sets the key. A mod can force it for every player with `Presets` in `[Lobby]` of its `mod.ini`.

```ini title="RA2MD.INI"
[Options]
LobbyPresets=no
```
