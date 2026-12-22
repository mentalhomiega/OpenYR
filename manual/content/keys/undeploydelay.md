---
key: UndeployDelay
summary: "Sets how many frames a dug-in soldier stays dug in before it packs up on its own."
see_also: [Deployer, DeployFire]
when_omitted:
  kind: value
  value: "-1"
---

A [`Deployer=yes`](/keys/deployer/#scope-infantrytype) soldier with `UndeployDelay` set to a number of frames stays dug in for that many frames after it deploys, then packs up on its own. A negative value, the default, leaves packing up to orders and to the computer player rules in [Deployer](/keys/deployer/#scope-infantrytype).

```ini title="rulesmd.ini"
[MYPSYCHIC] ; example InfantryType
Deployer=yes
DeployFire=yes
UndeployDelay=150 ; frames dug in before it packs up
```

While it is dug in or packing up, neither the Deploy key nor a click on the soldier does anything. The Deploy key also does nothing while the soldier's weapon reloads. A click on a soldier that is not dug in deploys it whether its weapon is ready or not.

The key is read on every object type, but only soldiers use it.
