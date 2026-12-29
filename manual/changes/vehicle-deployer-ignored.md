---
title: Offer no deploy order for a vehicle's Deployer key
category: fix
release: 0.2.0
targets:
- type: key
  id: Deployer
  effect: changed
credit: [MentalHomiega]
---

`Deployer=yes` on a vehicle no longer shows the deploy cursor or makes the vehicle fire at its own cell, since Yuri's Revenge reads [`Deployer`](/keys/deployer/) for soldiers only. Mental Omega sets it on seven flying vehicles that cannot deploy, such as the Wolfhound and the Warhawk. The Chaos Drone still releases its gas, through [`DeployFire=yes`](/keys/deployfire/).
