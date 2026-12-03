---
key: RadarInvisible
scope: aircrafttype
label: Object types
when_omitted:
  kind: context-dependent
  note: A BulletType, OverlayType, SmudgeType, TerrainType or VoxelAnimType section starts at yes. Every other object type starts at no.
---

`RadarInvisible=yes` keeps the object's blip off the radar of every player who is not allied to its owner, even where that player sees or senses it. Its owner and allies still see the blip. The stock crates and a few unused aircraft set it.

To hide an aircraft, infantry unit or vehicle from other players' radar only from a given rank on, list `RADAR_INVISIBLE` among its type's [veteran abilities](/systems/veterancy/#abilities) instead. Another player's radar still plots such an object while that player senses its cell. The ability has no effect on a structure's radar plot.
