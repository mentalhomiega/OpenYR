---
command_id: DumpAIBasePlan
---

Writes to the debug log the base plan of each computer player that has one: one line for each planned structure, in plan order, with its type, its cell and whether it stands. A defense node waiting for the planner to choose its spot shows the cell 0,0. It has no default key. With [`DebugKeysEnabled=no`](/keys/debugkeysenabled/) it writes nothing and shows a message instead.
