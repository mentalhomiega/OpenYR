---
key: AutoDeath.Behavior
scope: aircrafttype
summary: "How an object of this type ends when one of its AutoDeath conditions is met."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "none (no AutoDeath)"
---

`AutoDeath.Behavior` is a Phobos key. It takes one of three values:

| Value | Effect |
|---|---|
| `kill` | The object takes damage equal to its strength from the `C4Warhead`, with no attacker, and dies as it would in combat: death weapon, explosion, wreck and loss counts. |
| `vanish` | A random [`AutoDeath.VanishAnimation`](/keys/autodeath.vanishanimation/) plays where the object is, its passengers and garrison die, and the object is removed with no death weapon, explosion or wreck. It counts as a loss of its own owner. |
| `sell` | A structure with a build-up animation is sold as the player would sell it, unless it is already being sold. Any other object is killed as with `kill`. |

Without this key the other AutoDeath keys of the type do nothing. An object that is a passenger when a condition is met is always removed as with `vanish`, without the animation, whatever this key says. [Automatic death](/systems/automatic-death/) gives the order in which the conditions are checked. An unknown value is ignored and written to the debug log.

```ini title="rulesmd.ini"
[MyDecoy] ; example VehicleType
AutoDeath.Behavior=vanish
AutoDeath.AfterDelay=900 ; gone a minute after it first appears
```
