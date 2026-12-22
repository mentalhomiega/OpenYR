---
title: "Use the ordinary weapon voice for elite units in Ares rules"
category: fix
release: 0.2.0
targets:
- type: key
  id: VoicePrimaryEliteWeaponAttack
  effect: changed
- type: key
  id: VoiceSecondaryEliteWeaponAttack
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, an elite unit whose type has a voice for a weapon but none for its elite rank answers with the ordinary one, as in Ares, instead of with `VoiceAttack`. In Mental Omega, Morales and the Navy SEAL lost their special lines as elites.
