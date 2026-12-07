---
title: Let a failed route search run once without a corridor
category: feature
release: 0.2.0
targets:
- type: key
  id: PathUnrestrictedFallback
  effect: added
- type: system
  id: route-search
  effect: changed
credit: [MentalHomiega]
---

A route search that fails all five of its corridor passes can now run one more pass with no corridor before it gives up. The original game gives up there, which leaves some vehicles and soldiers stuck when their corridor runs through a link they cannot cross. [`PathUnrestrictedFallback`](/keys/pathunrestrictedfallback/) turns the extra pass on. It is off by default, so routes are the original game's until a mod or map sets it.
