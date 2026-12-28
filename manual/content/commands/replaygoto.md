---
command_id: ReplayGoTo
---

Opens a box that asks for a time of the match and goes to it in a replay. The time is minutes (`12`), minutes and seconds (`12:30`) or hours, minutes and seconds (`1:02:05`). A time that has passed is reached as [ReplayBackOne](/commands/replaybackone/) reaches it, and a time past the end goes to the end. A match that is watched live only goes forward. The skip runs as that of [ReplaySkipOne](/commands/replayskipone/) does.

During a skip the command cancels it: the replay stops skipping at the frame it has reached and goes on playing or stays paused, as it was before. The command does nothing in any other game.

The command is on Control with G in both control schemes unless [`KEYBOARDMD.INI`](/formats/keyboard-ini/) binds it to another key. A keyboard file saved before this command existed gains that key when it names no other command on it.
