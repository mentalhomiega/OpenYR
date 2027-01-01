---
title: Add the Phobos keys for open transports and killed drivers
category: feature
release: 0.2.0
targets:
- type: system
  id: transport-passengers
  effect: changed
credit: [MentalHomiega]
---

The `OpenTopped.*` keys set when the passengers of an open transport fire, and the `DriverKilled.*` keys what becomes of them when the driver is killed. The `Operator` of a vehicle now dies with `KillDriver=yes`, and a vehicle without a driver can no longer be mind controlled. [Passengers of a transport](/systems/transport-passengers/) lists the keys.
