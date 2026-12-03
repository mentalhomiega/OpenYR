---
title: Close planned paths into loops
category: feature
release: 0.2.0
targets:
- type: command
  id: PlanningMode
  effect: changed
credit: [MentalHomiega]
---

In planning mode, while a selected unit holds a plan, a click on a stop of that plan closes it into a loop back to that stop, as in Yuri's Revenge. The pointer turns to the plain arrow over a stop that can start a loop. A loop needs at least three stops, so the last two stops of a plan cannot start one. A click on such a stop, on a stop of an unselected unit, or on any stop of a plan that is already a loop, is refused with "You cannot place a waypoint here." The first loop of each game shows "You have created a patrol loop."

The orders before the loop's first stop run once. The unit then repeats the loop's orders in turn until it gets an order outside planning mode. A loop takes no more orders: a later planning order is refused with "You cannot give new orders to a unit once it has entered a patrol loop." The loop's last leg is drawn back to its first stop.

When several selected units hold plans, each one loops at the order as far from the end of its own plan as the clicked stop is from the end of the clicked unit's plan, which is the order the same planning click gave it. A unit whose plan has no such order, or whose order there is one of its last two, refuses the click for the whole selection.
