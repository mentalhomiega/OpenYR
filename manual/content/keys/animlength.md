---
key: AnimLength
summary: The frames of animation each facing of a rotating projectile has.
see_also: [Rotates, AnimRate, AnimLow]
when_omitted:
  kind: value
  value: "1"
---

`AnimLength` is an Ares key for a projectile type. With [`Rotates=yes`](/keys/rotates/) and a value above 1, the projectile's image holds that many frames for each of the 32 facings, one facing after another: facing 0 takes the first `AnimLength` frames, facing 1 the next, and so on, so the image needs `32 * AnimLength` frames. The animation steps once every [`AnimRate`](/keys/animrate/) game frames, counted from the start of the game rather than from the shot, so a projectile can start on any frame of its facing. With `AnimRate=0` it holds the first frame of the facing; Ares crashes in that case. A value below 1 counts as 1, which is the stock one frame per facing.

A flight animation from [`AnimLow`](/keys/animlow/) or [`AnimHigh`](/keys/animhigh/) still takes precedence, and the key has no effect without `Rotates=yes`.

```ini title="rulesmd.ini"
[MyShell] ; a BulletType
Image=MYSHELL
AnimLength=4
```

```ini title="artmd.ini"
[MYSHELL]
Rotates=yes
AnimRate=3
```
