---
key: DebugKeysEnabled
summary: "With no, the Dump Types, Dump AI Base Plan and Map Snapshot keyboard commands show a message instead of running."
see_also: [AllowParallelAIQueues]
when_omitted:
  kind: value
  value: "yes"
---

`DebugKeysEnabled` goes in `[GlobalControls]`. With `no`, the [Dump Types](/commands/dumptypes/), [Dump AI Base Plan](/commands/dumpaibaseplan/) and [Map Snapshot](/commands/mapsnapshot/) commands write nothing and show the string table's `TXT_COMMAND_DISABLED` text for five seconds in the `White` color scheme, or the player's color when the rules have none, with its first `%s` replaced by the command's name. Without that label the text is "Dump Types is disabled." The key does not stop anyone reading the game's files. An Ares key; Ares also switches off its AI Control command with it, which this engine does not have.

```ini title="rulesmd.ini"
[GlobalControls]
DebugKeysEnabled=no
```
