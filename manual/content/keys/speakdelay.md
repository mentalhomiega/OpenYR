---
key: SpeakDelay
summary: Minutes an EVA announcement waits before it may be repeated.
see_also: ["system:power"]
when_omitted:
  kind: value
  value: "2"
---

After EVA announces one of these warnings, the same warning waits this many minutes before it can be announced again:

- funds are low;
- Tiberium storage is nearly full.

The two warnings share one wait, so either one holds back the other. The [attack warnings](/systems/base-attacked/#what-the-house-announces) do not use this wait, and neither does the [low power warning](/systems/power/#player-feedback), which plays once for each spell of low power. A larger value spaces the warnings further apart.

The wait is scaled by the game speed setting, so it lasts roughly the same real time at any speed.
