---
key: Limit
scope: sounds
label: Copies at once
see_also: [Priority, Control, Channels]
when_omitted:
  kind: value
  value: "3"
---

How many copies of this sound can play at once; `0` allows any number. A copy counts from the moment the game plays it, including while it waits out a `PREDELAY` silence, waits for a voice under `QUEUE`, or sits in the silence between cycles of a loop with a [`Delay=`](/keys/delay/).

When a new copy goes past the limit, the counted copies and the new one are ranked, loudest first, and the copy ranked last stops. If the new copy ranks last, it is refused. A copy's loudness here is its [`Volume=`](/keys/volume/#scope-sounds) times its distance fade or the loudness the game asked for; the [`VShift=`](/keys/vshift/) draw does not count. Copies whose loudness differs by less than a tenth of the sound's `Volume=` rank as equals, and among equals:

- A new copy ranks behind the copies asked for in earlier game updates. With `INTERRUPT` in the sound's [`Control=`](/keys/control/), it ranks ahead of them, and the oldest of them ranks last.
- Copies asked for in the same game update rank in the order they were asked for with `INTERRUPT`, and in the reverse order without it.

So when all copies are equal, a new copy at the limit is refused without `INTERRUPT` and stops the oldest playing copy with it. A burst of equal copies in one update keeps its first copies with `INTERRUPT` and its last ones without it.

A copy placed anywhere in the view gets no distance fade unless the sound's [`Type=`](/keys/type/#scope-sounds) includes `LOCAL`, so copies placed in the view rank as equals.

A refused copy does not play. With `QUEUE` in `Control=`, a copy refused when the game plays it keeps trying for up to two seconds first.

```ini title="sound01.ini"
[GUN5]
Limit=2
```

The limit compares only copies of the same sound, and it applies before the new copy looks for a voice. A new copy that stops the quietest copy must still get a voice under [`Channels=`](/keys/channels/) and [`Priority=`](/keys/priority/#scope-sounds). If the new copy is refused there, the stopped copy does not resume. `Priority=` decides between different sounds when all voices are in use.
