---
title: Run the Ares team script lines 69 and 70
category: feature
release: 0.2.0
targets:
- type: mission
  id: TMISSION_SONAR_REVEAL
  effect: added
- type: mission
  id: TMISSION_DISABLE_WEAPONS
  effect: added
credit: [MentalHomiega]
---

A team that reaches Ares's script lines 69 and 70 now acts on them and takes the next line. Sonar reveal (69) decloaks the team's members and keeps them from cloaking for the line's number of frames. Disable weapons (70) keeps them from firing for that many frames. Before, a team stayed on these lines for good, so a scripted scene in a mission stopped there and the triggers that waited for the team never ran.
