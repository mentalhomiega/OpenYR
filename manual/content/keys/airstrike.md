---
key: Airstrike
summary: "Makes a weapon call its firer's airstrike planes onto the target."
see_also: [AirstrikeTeam, AirstrikeTeamType, AirstrikeRechargeTime, CanC4]
when_omitted:
  kind: value
  value: "no"
---

A weapon whose warhead sets `Airstrike=yes` does no damage. Its shot flies to the object it was fired at, and when the shot detonates on an object, its firer calls [`AirstrikeTeam`](/keys/airstriketeam/) planes of its [`AirstrikeTeamType`](/keys/airstriketeamtype/) to attack that object, and plays `AirstrikeAttackVoice` for the player. All planes of one call start together on the playable cell nearest one point of its owner's map edge. While those planes are still out, firing again sends the ones with ammunition left at the new target instead of calling more. A new call also waits until [`AirstrikeRechargeTime`](/keys/airstrikerechargetime/) frames have passed since the last of those planes left the map or was destroyed. Planes that run out of ammunition fly off the map.

When the firer changes or drops its target, for example on a stop order, or the structure the planes attack is destroyed, the planes still out turn for their map edge and keep the ammunition they have left. If the firer fires on an object again before they have left, the planes with ammunition attack that object. When those planes have different amounts of ammunition left, the firing recalls them all again instead and the object is not marked.

A warhead that also sets `MindControl`, `IvanBomb`, `Parasite`, `Temporal` or `IsLocomotor` calls no planes; its firer uses that flag's effect instead. With `ElectricAssault`, no planes are called only when the target is an overpowerable building.

When the planes are called onto a structure, the structure is drawn tinted. The tint adds the entry of the `[ColorAdd]` table that `LaserTargetColor=` in `[AudioVisual]` numbers to each colour of the structure. Entry 0 adds nothing, so it is the default and no structure is tinted. The tint lifts when the firer changes its target, or when the firer or the structure leaves the map, and it stays on after the planes have gone. If another firer's planes attack the same structure, the tint stays until that firer lets go too.

While tinted, the structure also pulses: it flashes to double brightness and back over about 30 frames, then swings between its normal and double brightness, 64 frames each way. The tint covers the structure's image and its animations, on whichever palette they are drawn; a structure drawn with the terrain palette, and a structure whose centre cell is under the shroud, are drawn untinted.

While the structure is marked, whatever `LaserTargetColor=` is, a laser line runs from the firer's first weapon to the middle of the structure, and the same events that lift the tint remove the line. Every player sees the line, also under the shroud and fog, except in planning mode. It is three pixels wide and fades in four steps from the firer to the structure. It is red, a little brighter or darker each time it is drawn, and now and then orange. Its end at the structure jitters by a pixel or two. Objects and terrain nearer the viewer hide the line. When the structure's middle is higher on the screen than the firer's weapon, a small solid red dot is drawn there, over everything.

A unit whose second weapon has an airstrike warhead uses it against structures that allow C4 ([`CanC4`](/keys/canc4/)), except a structure that is both a [`ResourceGatherer`](/keys/resourcegatherer/) and a [`ResourceDestination`](/keys/resourcedestination/), such as a deployed Slave Miner. It uses its first weapon against everything else.

```ini title="rulesmd.ini"
[MyFlare] ; example Weapon
Warhead=MyAirstrikeWH

[MyAirstrikeWH] ; example Warhead
Airstrike=yes
```
