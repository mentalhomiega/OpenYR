---
key: PathUnrestrictedFallback
scope: global-rules
label: Search without a corridor before giving up
summary: Lets a route search that failed inside its corridor five times run once more with no corridor, so a unit whose corridor crosses a blocked link still finds its way.
see_also: [PathDelay]
when_omitted:
  kind: value
  value: "no"
---

`PathUnrestrictedFallback=yes` adds a last pass to a route search. When all five corridor passes of [the route search](/systems/route-search/#effort-retries-and-failure) fail, one more pass of the cell stage runs with no corridor. It may spread across the whole map, as a search with no corridor does. If it reaches the destination, the object takes that route. If it fails too, the request ends with no route, as it does without the key.

This diverges from the original game, which gives up after the fifth failed pass. Some corridors run through a link between two blocks that a vehicle cannot cross, for example a diagonal step between two blocked cells. Each retry strikes out links around the place the search stopped, but five passes may not be enough to steer round every such link, and the object then stops. The extra pass is not tied to the corridor, so it finds the way when the cells allow one.

`PathUnrestrictedFallback=no` keeps the behavior of the original game.

The value is read from the rules, so every player in a multiplayer game must use the same rules. A map's own `[General]` section may set it. The extra pass costs a full cell search for each request that would have failed, so a map where many objects cannot reach their goal spends more time on searches with the key on. A request that failed is remembered, as it is without the key, and a repeat of it is answered without a new search while nothing it depends on has changed.

Set it in the `[General]` section.

```ini title="rulesmd.ini"
[General]
PathUnrestrictedFallback=yes
```
