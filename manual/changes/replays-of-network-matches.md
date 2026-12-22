---
title: Record multiplayer matches as replays
category: feature
release: 0.2.0
targets:
- type: key
  id: RecordReplays
  effect: changed
credit: [MentalHomiega]
---

[`RecordReplays=yes`](/keys/recordreplays/) also records LAN games, matches of the built-in online room and matches a launch file starts. The replay plays back on one machine, holds a map that does not come with the game or a mod, and leaves out chat and the players' addresses. A match that went out of sync leaves a replay up to that point on each machine that recorded it, and the out-of-sync report includes it.

The oldest recordings are deleted once there are more than 50 or they take more than 200 MB. A renamed recording, and one marked with Keep in the Replays list, is never deleted.

The replay file has a new format revision, so replays recorded by earlier builds do not play.
