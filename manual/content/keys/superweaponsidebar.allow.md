---
key: SuperWeaponSidebar.Allow
summary: "Whether this superweapon is listed in the superweapon sidebar."
see_also: ["SuperWeaponSidebar", "system:sidebar", "system:superweapons", "SuperWeaponSidebar.AllowByDefault"]
when_omitted:
  kind: computed
  note: The value of [`SuperWeaponSidebar.AllowByDefault`](/keys/superweaponsidebar.allowbydefault/), which is yes unless the rules say otherwise.
---

SuperWeaponSidebar.Allow is a Phobos key of a superweapon type. `no` keeps the weapon out of the superweapon sidebar; its cameo stays on the second tab. A weapon must also pass [`SuperWeaponSidebar.RequiredHouses`](/keys/superweaponsidebar.requiredhouses/) to be listed.

```ini title="rulesmd.ini"
[MyNukeSpecial] ; example SuperWeaponType
SuperWeaponSidebar.Allow=no
```
