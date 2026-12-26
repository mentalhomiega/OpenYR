---
command_id: ReplaySkipFive
---

Skips 5 minutes of the match ahead in a replay. Pressed again during the skip, it adds 5 minutes to the target. A target past the end of the recording becomes the end.

Every frame on the way still runs, without the frame limit, without sounds and with ten pictures a second, so the replay still ends on the recorded hashes. The label at the top of the view shows the target and the percent done. After the skip the replay goes on playing or stays paused, as it was. [ReplayGoTo](/commands/replaygoto/) cancels a skip, and [ReplayPause](/commands/replaypause/) stops it and leaves the replay paused. The command does nothing in any other game.

The command is on Control with the numeric keypad's plus key in both control schemes unless [`KEYBOARDMD.INI`](/formats/keyboard-ini/) binds it to another key. A keyboard file saved before this command existed gains that key when it names no other command on it.
