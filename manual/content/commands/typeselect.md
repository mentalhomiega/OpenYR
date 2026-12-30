---
command_id: TypeSelect
---

Selects the player's units on screen that are of the same type as a selected unit. When none of them is left unselected, the command selects every such unit the player owns on the map, and it keeps doing so until the selection is changed another way.

The command acts when its key is released. A press held for half a second or longer does nothing by itself. The default key is T in both control schemes.

A unit matches when it is in the [`GroupAs`](/keys/groupas/) group of a selected unit's type, or of the type that unit deploys into or undeploys from. Under Ares rules, [`TypeSelectUseDeploy=no`](/keys/typeselectusedeploy/) leaves the deployed and undeployed forms out. A structure matches only when it can undeploy into a vehicle, as a construction yard can, unless [`BuildingTypeSelectable=yes`](/keys/buildingtypeselectable/) lets every structure match.

While the key is held, a click on one of the player's units or structures selects every object the player owns on screen in the same group, and a Shift+click adds that group to the selection or takes it out again. Every kind of structure can be selected this way, as in Yuri's Revenge. No message is posted.

Each press of the key posts a message: nothing is selected, the units on the screen are selected, or the units across the map are. The units do not answer when they are selected this way. The command does nothing for a player who is watching.

[Select Same Type](/commands/selecttype/) selects by type across the map in one press.
