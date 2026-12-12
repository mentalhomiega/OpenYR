---
key: MapFavorites
scope: client-settings
label: Favourite and recent maps
summary: Shows a star beside each map in the map picker, with a Favourites list and a Recent list, and remembers the maps played.
see_also: [MapFavorites]
when_omitted:
  kind: value
  value: "yes"
---

With `MapFavorites=yes`, the default, the **Select Map** screen shows an outline star beside every map. A click turns the star solid, which makes the map a favourite. The **All maps**, **Favourites** and **Recent** box beside the sort order limits the list to the starred maps, or to the last ten maps a skirmish, LAN or CnCNet game started on, newest first. A map the game generated at random is not remembered.

The stars and the recent maps are kept per player in `MapFavorites.ini` in the user folder, by map file name, so they work for the maps of a mod too. With `MapFavorites=no` the stars and the box are hidden and no map is remembered; the file is left as it is.

The **Favourite and recent maps** switch on the Graphics settings page sets the key. A mod can force it for every player with `MapFavorites` in `[Lobby]` of its `mod.ini`.

```ini title="RA2MD.INI"
[Options]
MapFavorites=no
```
