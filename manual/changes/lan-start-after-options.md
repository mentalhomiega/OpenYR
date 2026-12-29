---
title: Send the last option change before a LAN match starts
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A LAN host now waits, for up to three seconds, until every guest has the latest options before it sends the start. A change made just before Start could arrive after it on a poor connection, and the guest then played with the old options and went out of sync.
