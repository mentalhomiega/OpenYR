---
key: OpenTopped.IgnoreRangefinding
scope: aircrafttype
summary: "With yes, this open-topped transport keeps its own weapon range when it carries passengers."
see_also: [OpenTopped, "system:transports"]
when_omitted:
  kind: value
  value: "the [General] value"
---

`OpenTopped.IgnoreRangefinding` is a Phobos key for an [`OpenTopped=yes`](/keys/opentopped/) transport. An open-topped transport with passengers normally treats its own weapons as reaching no farther than the shortest primary weapon among them, so it drives that close to a target before it fires and looks for targets only that far away. With `yes`, it uses its own weapon's range.

When the type leaves the key out, the [`[General]` value](/keys/opentopped.ignorerangefinding/#scope-global-rules) applies.

```ini title="rulesmd.ini"
[MyGunTruck] ; example VehicleType
OpenTopped=yes
OpenTopped.IgnoreRangefinding=yes
```
