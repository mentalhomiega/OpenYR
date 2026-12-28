---
key: AdvancedAIOrders
summary: Orders that an advanced computer player may give its army each second.
see_also: ["system:advanced-ai", ComputerAI]
when_omitted:
  kind: value
  value: "40"
---

`AdvancedAIOrders` in `[AI]` limits how many orders a computer player with [`ComputerAI=Advanced`](/systems/advanced-ai/) gives its soldiers, vehicles and aircraft in one second. One order to one object counts as one. What does not fit into a second waits for the next. The value is held between 1 and 1000.

A low value makes the computer player slower to answer and its attacks set out in several parts.
