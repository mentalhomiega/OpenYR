---
title: Let a campaign computer go on past a structure it cannot place
category: fix
release: 0.2.0
targets:
- type: key
  id: AIPlacementSearchFailures
  effect: changed
- type: system
  id: ai-base-building
  effect: changed
credit:
- MentalHomiega
---

In a campaign game, a computer house whose next structure could not be placed started and abandoned it for as long as the mission lasted, and built nothing after it in its plan. This happened when another structure stood on the planned cell, or when the house was short of power and its extra power plant did not fit beside the yard. After `AIPlacementSearchFailures` failures, 3 by default, the house now builds the rest of its plan and then tries again. Before that it also searches the whole base for a place, as it does in a skirmish. No structure leaves the plan. This departs from Yuri's Revenge, which keeps trying; `AIPlacementSearchFailures=0` brings that back.
