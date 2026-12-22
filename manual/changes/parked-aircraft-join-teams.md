---
title: Let computer players send parked aircraft out in teams
category: fix
release: 0.2.0
targets:
- type: system
  id: ai-team-production
  effect: changed
- type: key
  id: AreTeamMembersRecruitable
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A computer player's team could never take an aircraft with `AirportBound=yes` that was parked on its pad, so teams of Harriers or Black Eagles stayed empty. Such an aircraft can now join a team, as in Yuri's Revenge. An aircraft can also join an autocreated team after a team with `AreTeamMembersRecruitable=no` has used it, and so can any object while the team's script is on an Unload mission. A team no longer takes an object that a script has sent into a bio reactor, battle bunker or garrison, that is draining a structure, that sits in a tank bunker, or that a magnetron holds.
