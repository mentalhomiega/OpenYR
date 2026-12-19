---
title: A naval transport no longer counts as the team member nearest the target
category: fix
release: 0.2.0
targets:
- type: system
  id: ai-team-execution
  effect: changed
credit:
- MentalHomiega
---

When a team picks its member nearest the target, it passes over a naval unit that can carry passengers, as the original game does. A team made up only of such transports uses its first member. Before this a landing craft close to the target could be picked.
