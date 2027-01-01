# Phobos entries that need nothing here

An entry stands here only when a mod cannot see a difference for any value of it, the default and "off" included. `tools/tag_progress.py` counts these as done. Each row gives the test or the place in the code that shows it.

| Entry | In Phobos | Why no value changes anything here | Shown by |
|---|---|---|---|
| `-HideVersionWarning=<version>` | Hides the warning about a test build when the value is that build's version. Only builds compiled as test builds read it. | The warning is about a build of Phobos. The game shows none, so there is nothing to hide for any value, and it skips a launch option it does not know. | `Parse_Command_Line` in `code/init.cpp` |
| `AutoDeath.PlayerMoneyLessThan` | Documented as the amount of money under which an object dies. | No version of the Phobos source reads it. The same text explains the keys it reads, `AutoDeath.PlayerMoney.Max` and `AutoDeath.PlayerMoney.Min`, and we have both. | `TechnoTypeExt::ExtData::LoadFromINIFile` in `src/Ext/TechnoType/Body.cpp` of Phobos |
| `AutoDeath.PlayerMoneyMoreThan` | Documented as the amount of money over which an object dies. | As above. | As above |
| `CenterPauseMenuBackground` | Puts the picture behind the pause menu in the middle of the screen. | We draw no picture behind the pause menu for any value: the battlefield shows there. | No file of `code/` names the pictures `bkgdsm.shp`, `bkgdmd.shp` and `bkgdlg.shp` |
