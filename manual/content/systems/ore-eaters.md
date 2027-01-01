---
title: Ore eaters
summary: "Phobos keys for soldiers, vehicles and aircraft that turn the ore under them into credits."
category: buildings-economy
keys:
  - TiberiumEater.TransDelay
  - TiberiumEater.CashMultiplier
  - TiberiumEater.AmountPerCell
  - TiberiumEater.Display
  - TiberiumEater.Display.Houses
  - TiberiumEater.DisplayToHouse
  - TiberiumEater.DisplayOffset
  - TiberiumEater.Anims
  - TiberiumEater.AnimMove
  - TiberiumEater.UnderEMP
related:
  - type: system
    id: tiberium
---

An object with `TiberiumEater.TransDelay` of zero or more takes the ore in its cell away and earns its price at once. The ore purifiers of its owner raise the price as they do for a refinery. The keys go in the section of the object and follow the Phobos documentation.

| Key | Default | Effect |
|---|---|---|
| `TiberiumEater.TransDelay` | `-1` | Frames between two meals. Below zero the object eats nothing. |
| `TiberiumEater.Cell0`, `.Cell1`, ... | | Cells to eat from, each as `X,Y`: cells ahead of the object, and cells beside it. Without these keys it eats where it stands. |
| `TiberiumEater.CashMultiplier` | `1.0` | Multiplies the price. |
| `TiberiumEater.AmountPerCell` | `0` | The most units of ore it takes from a cell in one meal. `0` takes all. |
| `TiberiumEater.Display` | `yes` | The credits show as text above the cell. |
| `TiberiumEater.Display.Houses` | `all` | The houses that see the text, seen from the owner. `TiberiumEater.DisplayToHouse` is read as well. |
| `TiberiumEater.DisplayOffset` | `0,0` | Moves the text by pixels. |
| `TiberiumEater.Anims` | | Animations at each cell. Eight of them are for the eight directions of the object, and any other number for a random choice. |
| `TiberiumEater.Anims.Tiberium0` to `.Tiberium3` | | The animations for one kind of ore. |
| `TiberiumEater.AnimMove` | `yes` | The animation moves with the object. |
| `TiberiumEater.UnderEMP` | `no` | The object goes on eating under an EMP or while it is deactivated. |
