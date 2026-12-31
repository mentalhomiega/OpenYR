---
title: No AI trigger teams for a house a person plays
category: fix
release: 0.2.0
targets:
- type: action
  id: TACTION_BEGIN_AI_TRIGGERS
  effect: changed
credit: [MentalHomiega]
---

The trigger action that switches AI triggers on no longer makes a house played by a person, or a neutral house, form its own teams, as in the original game. Before, a map that named the player's house in it could have the game take the player's units into teams.
