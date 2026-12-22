---
title: "Keep a planted bomb through a sale or a deploy in Ares rules"
category: fix
release: 0.2.0
targets:
- type: system
  id: ivan-bombs
  effect: changed
- type: key
  id: IvanBomb.DetonateOnSell
  effect: changed
credit:
- MentalHomiega
---

In Ares rules, a bomb goes off as the sale of its structure starts unless its weapon sets [`IvanBomb.DetonateOnSell=no`](/keys/ivanbomb.detonateonsell/), and it stays on a structure that changes owner, a vehicle that deploys and a structure that packs up, as in Ares. Before, a player could get rid of a Crazy Ivan bomb in each of these ways.
