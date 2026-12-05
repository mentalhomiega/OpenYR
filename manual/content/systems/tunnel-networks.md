---
title: Tunnel networks
summary: "How structures with a Tunnel= key share one hold per house, which objects may enter it, and what happens to them when the entrances are lost."
category: buildings-economy
keys:
  - Tunnel
  - MaxSize
  - Passengers
related:
  - type: system
    id: transports
---

A tunnel network joins several structures into one hold. A structure whose [`Tunnel=`](/keys/tunnel/) names a network is an entrance to it, and all of a house's entrances to the same network share that house's hold: an infantryman or vehicle that walks into one entrance can step out of any other at once. The keys follow the Ares documentation's [tunnels](https://ares-developers.github.io/Ares-docs/new/buildings/tunnels.html) page; this page describes what this engine does with them.

## Declare a network

List each network in `[TunnelTypes]` in the rules or in a map's rule overrides, one name per entry. Each name has its own section:

| Key | Default | Effect |
| --- | --- | --- |
| [`Passengers`](/keys/passengers/#scope-tunneltype) | `0` | The most objects the hold takes, each one place whatever its `Size` |
| [`MaxSize`](/keys/maxsize/) | `0` | The largest `Size` that may enter |

A name listed again keeps its place and reads its section again. A `Tunnel=` value that names no listed network makes nothing an entrance.

```ini title="rulesmd.ini"
[TunnelTypes]
0=SovTunnel

[SovTunnel]
Passengers=10
MaxSize=2

[NATUNNEL] ; example BuildingType
Tunnel=SovTunnel
```

## Entering

An entrance takes in its owner's infantry and vehicles that are sent into it, as an [`InfantryAbsorb=yes`](/keys/infantryabsorb/) or [`UnitAbsorb=yes`](/keys/unitabsorb/) structure does, while all of these hold:

1. the owner's hold in the network has fewer objects than `Passengers`;
2. the object's [`Size`](/keys/size/) is at most `MaxSize`;
3. the entrance is not being built or sold.

With the defaults of `0`, nothing enters. The entrance plays its [`EnterTransportSound`](/keys/entertransportsound/) as an object goes in, and its passenger pips show the owner's whole hold.

## Leaving

Deploying an entrance, or its unload mission, lets the objects out one at a time beside that entrance, whichever entrance they went in by, and plays its [`LeaveTransportSound`](/keys/leavetransportsound/). Leaving does not check `MaxSize`. An object with no free cell to stand on is removed from the game.

## Losing the entrances

The hold lasts while at least one of the house's entrances to the network stands. When an entrance is destroyed while another stands, nothing happens to the hold. When the house's last entrance is destroyed, every object in the hold is destroyed with it and the kills go to whoever destroyed the entrance. When the last entrance is sold, the objects come out beside it first.

An entrance that changes owner leaves the hold with its previous owner and opens the new owner's own hold.
