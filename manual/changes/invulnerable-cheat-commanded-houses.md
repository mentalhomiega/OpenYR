---
title: Cover every house the player commands with the debug cheats for units
category: fix
release: 0.2.0
targets:
- type: command
  id: DebugInvulnerable
  effect: changed
credit: [MentalHomiega]
---

Some missions give the player units of a second house, which the map marks `PlayerControl=yes`. Invulnerable units left those units unprotected. The cheat now covers them, and so do the damage multiplier and the heal, promote and destroy cheats.

While invulnerable units is on, the covered units can also no longer be erased by a temporal weapon, taken over by mind control or a Psychic Dominator, abducted, culled, or have their driver killed. Trigger actions that destroy or hand over units still work.
