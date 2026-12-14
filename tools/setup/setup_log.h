/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

/*
 * The install log and the pre-flight check, shared by the setup, the updater and the mod install.
 */
namespace setup {

// Starts a log for <folder>\Logs\install-<date>.log. A folder that does not exist yet is not created for it: lines are
// held until Log_Attach(folder), or until Log_Pointer needs a file, when they go to %TEMP%\OpenYR-install-<date>.log.
// A folder that cannot be written logs to %TEMP% as well. Returns the file in use, or empty while lines are held.
std::wstring Log_Open(std::wstring const & folder, std::wstring const & who);

// Writes the held lines into <folder>\Logs and carries on there. Does nothing when the log already has a file.
void Log_Attach(std::wstring const & folder);

// Adds a time-stamped line. Does nothing until Log_Open has been called.
void Log_Line(std::wstring const & line);

// The log file in use, or empty.
std::wstring Log_Path(void);

// " The log is <file>." for an error message, or empty when nothing was logged. Held lines are written to %TEMP% first.
std::wstring Log_Pointer(void);

// What a run needs to be able to do before it touches anything.
struct PreflightType
{
	// The OpenYR folder to install or update in. Created when missing (and left, if empty, on failure).
	std::wstring Folder;

	// Bytes that will be written, counting the staging copy of anything that is unpacked first.
	std::uint64_t NeededBytes = 0;

	// The longest name that will be created below the folder, to catch paths over the limit the game can read.
	std::size_t LongestName = 0;

	// Files that have to be readable (the source package, the Yuri's Revenge archives).
	std::vector<std::wstring> Sources;

	// True when a process running a program from the folder (the game, an old launcher) stops the run.
	bool CheckRunning = true;

	// A process that is allowed to run from the folder: normally the caller's own.
	DWORD IgnoreProcess = 0;
};

// Every problem found, each a plain sentence. Empty when the run can go ahead.
std::vector<std::wstring> Preflight_Check(PreflightType const & request);

// The problems as one message, one per line, with a closing line telling what to do.
std::wstring Preflight_Text(std::vector<std::wstring> const & problems);

// Free bytes for the player on the drive that holds the path (its nearest existing folder), or the largest value when unknown.
std::uint64_t Free_Space(std::wstring const & path);

}
