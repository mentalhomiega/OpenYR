---
command_id: ReplayBackOne
---

Goes back 1 minute of the match in a replay. Pressed again, it goes back 1 minute more, and during a skip it takes 1 minute off the target. A target before the start of the match becomes the start.

While a replay plays, the game keeps the state of the match at intervals in memory. The command returns to the last state before the target and runs the frames from there as [ReplaySkipOne](/commands/replayskipone/) does, so the replay still ends on the recorded hashes. The view, the zoom and the player whose view is shown stay, and the replay goes on playing or stays paused, as it was. It also works once the replay has ended. In a match that is watched live, and in any other game, the command does nothing.

The command is on Shift with the numeric keypad's minus key in both control schemes unless [`KEYBOARDMD.INI`](/formats/keyboard-ini/) binds it to another key. A keyboard file saved before this command existed gains that key when it names no other command on it.
