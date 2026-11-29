---
title: Leave structures out of the type-select key unless they undeploy
category: fix
release: 0.2.0
targets:
- type: command
  id: TypeSelect
  effect: changed
credit:
- MentalHomiega
---

A tap of the type-select key now selects only structures that undeploy into a vehicle, such as a construction yard, as in Yuri's Revenge. Before this change it also selected every other structure of a selected structure's type. [`BuildingTypeSelectable=yes`](/keys/buildingtypeselectable/) lets it select every structure again.
