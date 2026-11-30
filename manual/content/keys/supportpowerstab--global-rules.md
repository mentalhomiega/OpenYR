---
key: SupportPowersTab
scope: global-rules
label: Force the support powers tab on or off from the rules or a map
see_also: [SupportPowersTab, "system:sidebar", "system:superweapons"]
when_omitted:
  kind: value
  value: "auto, so UIMD.INI or the player decides"
---

`SupportPowersTab=yes` puts superweapons and support powers on a tab of their own in the modern sidebar for every player, `no` keeps them on the defense tab, and any other value, such as `auto`, takes back a force that an earlier file set. It is the same switch as [the UIMD.INI key](/keys/supportpowerstab/#scope-ui-controls), for data that cannot carry a UIMD.INI, and it wins over that key and over the player's option.

The game reads `[Sidebar]` from the rules file, from a mod's rules overlay and from a map's own rule overrides, in that order, and the last file that names the key decides. A map pack that is a [mod folder](/using/mods/) can name a rules overlay in its `mod.ini`, and a single map can carry the section in its own file. The setting is kept in saved games with the rest of the rules. The classic interface has no fifth tab, so the key changes nothing there.

```ini title="rules.ini"
[Sidebar]
SupportPowersTab=yes
```
