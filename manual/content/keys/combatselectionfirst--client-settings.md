---
key: CombatSelectionFirst
scope: client-settings
label: Combat units first
summary: "Whether a selection box or Select View that holds combat units leaves out the unarmed ones."
see_also: [PrioritySelectionFiltering]
when_omitted:
  kind: value
  value: "no"
---

With `CombatSelectionFirst=yes`, a selection box or the Select View command that catches at least one combat unit leaves out the unarmed units it caught, such as ore miners, engineers, an MCV, an unarmed transport or a spy. A combat unit is an object with a weapon that is not an ore or vein harvester or an engineer, so a harvester with a gun counts as a miner. A vehicle that gets its weapon from the structure it deploys into, such as the Hazequad of Mental Omega, counts as a combat unit as well. A box that catches no combat unit selects what it caught, and a click, a select-by-type command and a group key are not changed. A box dragged with Shift held is judged the same way, on what it catches.

With `CombatSelectionFirst=no`, a box selects every selectable object it catches, as Yuri's Revenge does. The Debug tab of the settings (shown only while [Debug mode](/keys/debugmode/) is on) sets the key in the `[Options]` section of `RA2MD.INI`.

Beta 37 and earlier had `yes` as the default and stored it in every settings file. A file without [`SettingsRevision`](/keys/settingsrevision/) therefore starts with `no` once, and a value set after that is kept.

The Select Combatants command is not affected. It selects the units whose type has `IsSelectableCombatant=yes`, as Yuri's Revenge does.
