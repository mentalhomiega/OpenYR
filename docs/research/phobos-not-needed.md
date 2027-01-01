# Phobos entries that need nothing here

An entry stands here only when a mod cannot see a difference for any value of it, the default and "off" included. `tools/tag_progress.py` counts these as done. Each row gives the test or the place in the code that shows it.

| Entry | In Phobos | Why no value changes anything here | Shown by |
|---|---|---|---|
| `-HideVersionWarning=<version>` | Hides the warning about a test build when the value is that build's version. Only builds compiled as test builds read it. | The warning is about a build of Phobos. The game shows none, so there is nothing to hide for any value, and it skips a launch option it does not know. | `Parse_Command_Line` in `code/init.cpp` |
