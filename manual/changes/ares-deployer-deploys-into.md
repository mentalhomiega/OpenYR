---
title: Unfold a Deployer vehicle that has DeploysInto
category: fix
release: 0.2.0
targets:
- type: key
  id: Deployer
  effect: changed
  scope: unittype
- type: key
  id: DeploysInto
  effect: changed
credit: [MentalHomiega]
---

A vehicle with both [`Deployer=yes`](/keys/deployer/) and [`DeploysInto=`](/keys/deploysinto/) now unfolds into its structure when told to deploy. Before, it fired its area weapon and never deployed. Mental Omega's Scorpion Miner, Quad and Boid are such vehicles.
