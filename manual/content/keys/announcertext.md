---
key: AnnouncerText
label: Announcer text
summary: Writes the announcer's lines among the messages at the top left of the map.
when_omitted:
  kind: value
  value: "no"
---

With `AnnouncerText=yes`, each line the announcer starts to say also appears among the messages at the top left of the map, such as "Low power." or "Unit Ready.", so a player who has the sound off or cannot hear it misses none. The text is the `Text=` of the line's section in the announcer file, `EVAMD.INI`; a line without one shows nothing. The language is the one the file is written in.

The **Announcer text** switch on the Accessibility settings page sets the key. It changes only what the player sees, never the game.

```ini title="RA2MD.INI"
[Options]
AnnouncerText=yes
```
