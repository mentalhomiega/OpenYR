---
title: Crash reports
summary: A crash writes a minidump, a readable report, and the end of that run's debug log into a folder of its own beside the executable.
category: troubleshooting
source_files:
  - code/except.cpp
  - code/hangwatch.cpp
  - code/startup.cpp
  - code/init.cpp
related:
  - type: using
    id: reporting-problems
  - type: using
    id: debug-logging
  - type: command
    id: launch:exception-test
---

## Where a crash is written

A crash writes its files into a new folder under `Exceptions`, in the directory that holds the executable. The folder is named for the local time of the crash and the process id:

```
Exceptions/exception-20260817-061945-7420/
```

| File | Holds |
| --- | --- |
| `except.txt` | The readable report |
| `minidump.dmp` | A memory dump of the process, including the state of the thread that crashed. With the launch option `-FullCrashDump` it holds the whole address space |
| `debug-tail.log` | The last 256 KiB of that run's debug log |
| `fulldump.dmp` | The whole address space, written only when requested from the crash dialog |

Report a crash by attaching the whole folder. If the folder cannot be created, the files are written directly into the executable's directory instead.

The folder stays beside the executable when [`-USERDIR`](/using/command-line/user-directory/) names a user directory, so the game needs write access to the executable's directory to save a report.

At startup, the game deletes crash folders last modified more than 30 days ago.

When a debugger is attached to the game, the debugger receives the crash and no folder is written.

## What the report holds

The report opens with a header that identifies the build and the run:

- the local time of the crash;
- the version, the time the executable was linked, and whether it is a Release or Debug build;
- the executable's path and the command line the game was started with;
- the thread that crashed, marked when it is the main thread;
- a `Symbols` line, only when symbols are unavailable or do not match the executable.

The machine state at the moment of the crash follows, in this order:

1. The exception, its name, and a sentence saying what that kind of fault means. An error the engine raised itself adds its message.
2. The crash site, by function, source file, and line, and the code bytes at that address.
3. The registers.
4. Two call stacks. The first needs no symbols and follows the executable's unwind tables. The second uses the symbol file, and is skipped when no symbol handler could be started.
5. The loaded modules and the address range each occupies.
6. How much memory was free: physical memory, page file, and address space.
7. A raw scan of the stack, marking the values that could be code addresses.

The report ends by naming the folder and saying whether the minidump and the log tail were written.

If one section faults while it is being written, the section ends with a note and the rest of the report is still written. The exception is a crash while the crash handler is still starting, or on a machine where it could not start its reporting thread. A fault in the report then ends the process, and only the files already written are kept.

## Addresses and symbols

The crash handler looks for the symbol file (`OpenYRGame.pdb` or `OpenYRGameD.pdb`) in the executable's directory, whatever directory the game was launched from. Keep the symbol file beside the executable to get function names and source lines in the report.

Without a usable symbol file, the report still identifies every address by module name and offset. The `Symbols` line in the header gives the reason:

- no symbol handler could be started;
- no symbol file matching this executable was found.

## What is covered

- A crash on any thread, not only the main one.
- A crash during startup, from the first step of the game's startup code. A fault is reported before the window, sound, and renderer exist. A fault while global data is being set up, before that step, writes no crash folder.
- A stack overflow on the main thread. An overflow on another thread is reported when enough of that thread's stack is left to run the handler.
- A call to a pure virtual function, a rejected argument to a C runtime function, a `terminate` call from the C++ runtime, and an aborted run.
- An unrecoverable error the engine reported itself. Its message appears in the report.

With the launch option `-ExceptionHandler=no` the game leaves a crash to Windows and writes no folder. Hangs are reported all the same.

## The crash dialog

After writing the folder, the game shows the report and the folder's path in a dialog titled "OpenYR - crash":

- `Save full dump` writes `fulldump.dmp`, which holds the whole address space and is much larger than `minidump.dmp`. Save one for a crash that the report cannot explain. The button shows with Debug mode on or a debugger attached.
- `Debug` breaks into an attached debugger. The process ends when the debugger lets it continue. The button shows only with a debugger attached.
- `Quit` ends the process, as does closing the dialog.

## Hangs

When the main thread goes without pumping messages for longer than `HangSeconds` in the `[Debug]` section of `RA2MD.INI`, the game reports a hang. The default is 5 seconds, and `HangSeconds=0` turns the check off.

The report is a block in the debug log that starts `HANG: main thread stuck for N s`, followed by the stalled thread's processor time during the stall, the machine's memory use, the game's working set and page-fault count, and the thread's call stack with symbols. A thread that used almost all of the stall as processor time was computing; one that used little was waiting. When the thread runs again, the log says `HANG: main thread responded again after N s`.

The `Exceptions` folder beside the executable gets a folder named `exception-hang-...`, which holds `minidump.dmp` and `stall.txt`. `stall.txt` has the log block's lines plus:

- `Linked` and `PDB id`, the link time and the GUID and age of the executable's symbol file. A minidump can be read with a `OpenYRGame.pdb` only when both match.
- `PC load`, how busy all processors were during the stall, and how many threads of the whole PC could run but had no processor.
- `Priority`, the game's priority class, the main thread's base priority, and whether that thread was running, waiting, or ready to run without a processor.
- `Raised`, how many of the game's threads of low priority had been raised to normal for the stall; see [`HangSeconds`](/keys/hangseconds/).
- `Likely cause`. `PC overloaded` means that the main thread, or the thread that holds the lock it waits for, could run but got no processor. Other programs, or the game's low priority, are then the reason, and not a fault in the game's code. `another thread holds the lock` means that this thread was running or waiting itself, which can be a fault. In the remaining cases the call stack tells more: a main thread stopped in `NtWriteFile` or `NtCreateFile` waited for the disk.
- `Waiting on`, when the main thread is waiting for a critical section: its address, whether it is the process heap's lock, its owner, and how many threads wait for it. The lines describe the lock during the stall.
- A `Threads` list with every thread in the process: its identifier, its name when it has one, the processor time it has used, its base priority, what it was doing, whether another thread had suspended it or it stopped in a system wait, and its top frames. Threads with the same stack share one entry.
- The status of the minidump.

The game suspends each thread only for the moment it copies the thread's registers and the top of its stack. Listing the threads, copying them and writing a first `stall.txt` use no memory from the process heap, so a stall caused by a blocked heap still leaves that file. It has module offsets in place of symbol names and no thread names, and says `Symbols     : not resolved yet`. The game then writes `stall.txt` again with names, symbols and the minidump status. If the symbol handler stays busy for 2 seconds, the file says so and no minidump is written. A second copy of `OpenYRGame.exe`, started for that and ended at once, writes the minidump. It suspends the game for the moment the writing takes, and as it uses none of the game's own locks the game goes on afterwards. When it cannot be started, `stall.txt` gives the error and there is no minidump. A crash uses the same way, and writes the minidump from inside when the second copy fails.

A run of an autotest script also copies `OpenYRGame.pdb` to `Exceptions\symbols\OpenYRGame.pdb\<GUID and age>`, once per build, and `stall.txt` and `except.txt` name that folder as `pdb copy`. Players' runs keep no copy, since the file is over 100 MB. The linker adds one to the pdb's age at every link, so a pdb from a later build of the same sources does not match an earlier dump.

Nothing is timed before the first message pump after the game's one-time initialization. A scenario load is reported only after 60 seconds, or after `HangSeconds` when that is longer. The wait starts again when the load ends. A native message box waiting for an answer is not reported. Nothing is timed once the game begins to close.

## Raising a crash on purpose

[`-EXCEPTIONTEST=<fault>`](/using/command-line/exception-test) raises a chosen fault, so crash reporting can be checked on a given machine without waiting for a real crash.

## Before sharing a folder

The game offers to send the folder at its next start; see [Reporting a problem](/using/reporting-problems/).

Read `debug-tail.log` before attaching the folder to a public bug report. It is the end of the debug log, and can include player names and network addresses from multiplayer sessions; see [Debug logs and console](/using/debug-logging/#before-sharing-a-log).
