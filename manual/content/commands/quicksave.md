---
command_id: QuickSave
---

Saves a campaign to `QUICKSAVE.SAV` and a skirmish to `QUICKSAVE_SKIRMISH.SAV`, replacing the previous quick save of that kind. A [total conversion](/formats/save-games/#saves-of-a-total-conversion) has files of its own. The file is written at the end of the frame, behind the saving box a menu save shows. The message list then shows `Game saved.` or `The game could not be saved.` The file goes in the [saved games folder](/formats/save-games/#where-the-files-are), and [Save games](/formats/save-games/#quick-saves) says how the load dialog lists it.

Control with F5 is its key in both control schemes. The command saves nothing, and the message list shows `Cannot save right now`, in any of these cases:

- the game is not a campaign or a skirmish;
- a scripted sequence has locked input;
- the game is already being won or lost.

While a recording plays back, the command does nothing.
