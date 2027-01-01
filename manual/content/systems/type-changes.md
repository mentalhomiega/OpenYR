---
title: Objects that change their type
summary: "Phobos keys that turn a unit into another type by its ammunition, health or owner, or as it deploys, and what it keeps."
category: units-movement
keys:
  - Ammo.AutoConvertType
  - Ammo.AutoConvertMinimumAmount
  - Ammo.AutoConvertMaximumAmount
  - Convert.Health
  - Convert.Health.AbovePercent
  - Convert.Health.BelowPercent
  - Convert.HumanToComputer
  - Convert.ComputerToHuman
  - Convert.Deploy
  - Convert.Undeploy
  - IronCurtain.KeptOnDeploy
  - ForceShield.KeptOnDeploy
  - Convert.ResetMindControl
  - InitialStrength.Cloning
related:
  - type: system
    id: capture
---

These keys go in the section of the type that changes. They follow the Phobos documentation. The new type has to be of the same kind: vehicles become vehicles, infantry becomes infantry and aircraft become aircraft. The share of its health, its rank and its orders stay with the object.

## Ammunition and health

| Key | Default | Effect |
|---|---|---|
| `Ammo.AutoConvertType` | none | The type the object becomes while its ammunition is within the two limits. |
| `Ammo.AutoConvertMinimumAmount` | `-1` | The least ammunition for the change. A negative value is no limit. |
| `Ammo.AutoConvertMaximumAmount` | `-1` | The most ammunition for the change. A negative value is no limit. |
| `Convert.Health` | none | The type the object becomes by its health. |
| `Convert.Health.AbovePercent` | none | It changes at this share of its health or more. |
| `Convert.Health.BelowPercent` | none | It changes at this share of its health or less. |

## Owner

| Key | Default | Effect |
|---|---|---|
| `Convert.HumanToComputer` | none | The type the object becomes as it goes from a human to a computer player. |
| `Convert.ComputerToHuman` | none | The type it becomes as it goes from a computer to a human player. |

## Deploying

| Key | Default | Effect |
|---|---|---|
| `Convert.Deploy` | none | The type a soldier becomes at the end of its deploy sequence. |
| `Convert.Undeploy` | none | The type a soldier becomes at the end of its undeploy sequence. |
| `IronCurtain.KeptOnDeploy` | `no` | A vehicle that deploys into a structure keeps the Iron Curtain, and so does the structure that packs up. Also in `[CombatDamage]`, for the types that do not set it. |
| `ForceShield.KeptOnDeploy` | `no` | The same for the Force Shield. Also in `[CombatDamage]`. |

The two `KeptOnDeploy` keys are `yes` by default in Phobos. Here they are `no`, as in the original game.

## Mind control and clones

| Key | Default | Effect |
|---|---|---|
| `Convert.ResetMindControl` | `no` | After a change of type, the object controls no more units than its new weapons allow, and none without such a weapon. Also in `[General]`. |
| `InitialStrength.Cloning` | none | The share of their strength with which soldiers leave this cloning structure. With two values, a random share between them. |

```ini title="rulesmd.ini"
[MTNK]
Ammo.AutoConvertMaximumAmount=0
Ammo.AutoConvertType=LTNK
Convert.HumanToComputer=HTNK
```
