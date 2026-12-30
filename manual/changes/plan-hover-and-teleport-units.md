---
title: Hovering and teleporting units follow their waypoints
category: fix
release: 0.2.0
targets:
- type: command
  id: PlanningMode
  effect: changed
credit: [MentalHomiega]
---

A unit that hovers at its destination, such as a Rocketeer or a Kirov, now goes on to the waypoints given to it while it carried out an order. Before, it stayed at the destination of that order for good, because it never goes idle.

A Chrono Legionnaire, or any other unit that teleports, now starts its next waypoint when the wait after a jump ends. Before, a waypoint that fell due during that wait was lost and the rest of the plan did not run.
