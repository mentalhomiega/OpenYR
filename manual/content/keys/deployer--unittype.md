---
key: Deployer
scope: unittype
label: 'Fires its area weapon on deploy'
see_also: [AreaFire]
when_omitted:
  kind: value
  value: "no"
---

With `yes`, the Deploy command makes the vehicle fire its [`AreaFire=yes`](/keys/areafire/#scope-weapontype) weapon at its own cell. The Chaos Drone uses this to release its gas. The vehicle uses its primary weapon if that is an area weapon, and otherwise its secondary. Give the vehicle an area weapon: without one, it fires its usual weapon at its own cell. With [`DeployFire=yes`](/keys/deployfire/) as well, the vehicle fires its first weapon at its own cell instead. A vehicle that also names [`DeploysInto=`](/keys/deploysinto/) does not fire: it unfolds into that structure, as the Mental Omega Scorpion Miner, Quad and Boid do.

```ini title="rulesmd.ini"
[MYDRONE] ; example VehicleType
Deployer=yes
Primary=MyGasRelease ; AreaFire=yes
```
