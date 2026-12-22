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

#include <string>
#include <vector>

/*
 * The one file layer under the setup, the updater and the mod install. A move, a copy or a delete retries
 * while an antivirus scan holds the file, uses long paths, and on failure says which file and which Windows
 * error stopped it. Nothing else in OpenYR's install code calls MoveFileExW or renames a folder.
 */
namespace setup {

// How long a move or delete keeps trying while another program holds a file (an antivirus scan of fresh files does).
inline constexpr unsigned FileRetryMs = 5000;

// What stopped an operation: the Windows error, the file (the path, or below the folder for a folder operation) and the action.
struct FileFailureType
{
	DWORD Error = 0;
	std::wstring File;
	std::wstring Action;
};

// The path in the \\?\ form that lifts the 260 character limit. Relative paths are returned unchanged.
std::wstring Long_Path(std::wstring const & path);

// True for the errors a scanner or another program holding a file causes, which are worth retrying.
bool Is_Busy_Error(DWORD error);

// The failure in plain words: the action, the file, the system's text and the error number.
std::wstring Failure_Text(FileFailureType const & failure);

// Moves a file, replacing the target when asked. Works across drives. Retries busy errors for retry_ms.
bool Move_File(std::wstring const & from, std::wstring const & to, bool replace, unsigned retry_ms, FileFailureType & failure);

// Deletes a file, clearing a read-only flag. A missing file is not a failure.
bool Delete_File(std::wstring const & path, unsigned retry_ms, FileFailureType & failure);

// Copies a file, then checks the copy has the same size. Replaces the target.
bool Copy_File(std::wstring const & from, std::wstring const & to, unsigned retry_ms, FileFailureType & failure);

// Copies a folder tree and checks every file. A failed copy removes what it made, when `to` did not exist before.
bool Copy_Folder(std::wstring const & from, std::wstring const & to, FileFailureType & failure);

// Moves a folder to a name that does not exist. Tries a rename for retry_ms; with copy_fallback a rename that still
// fails (or that cannot cross drives) copies the tree, checks it and removes the source. On failure the folder is
// where it was and `failure` names the first file that was locked or could not be copied.
bool Move_Folder(std::wstring const & from, std::wstring const & to, unsigned retry_ms, bool copy_fallback, FileFailureType & failure);

// Removes a folder and everything in it, retrying busy files. A missing folder is not a failure.
bool Remove_Folder(std::wstring const & folder, unsigned retry_ms, FileFailureType & failure);

// The first file below the folder that another program holds locked against deletion, relative to it, or empty.
std::wstring Find_Blocked_File(std::wstring const & folder);

// True when the path (below a folder, either slash) matches one of the patterns. * matches any run of characters,
// ? one character, both also across folders; case does not matter.
bool Path_Matches(std::vector<std::wstring> const & patterns, std::wstring const & relative);

// Like Path_Matches, but also true when only the end of the path matches (below any of its folders). For a copy
// that starts before the mod's own root folder is known; the exact filter runs once it is.
bool Path_Matches_Below(std::vector<std::wstring> const & patterns, std::wstring const & relative);

// What Keep_Matching_Files left out.
struct FilterResultType
{
	std::vector<std::wstring> Skipped;	// relative paths of the files removed
	std::size_t Kept = 0;
};

// Deletes every file below the folder that matches none of the patterns (and the folders that end up empty). The
// files named in `always` (paths below the folder) stay. Nothing outside the folder is touched. False when a file
// cannot be removed.
bool Keep_Matching_Files(std::wstring const & folder, std::vector<std::wstring> const & patterns, std::vector<std::wstring> const & always, FilterResultType & result, FileFailureType & failure);

// Moves every file below the folder that matches one of the patterns up into the folder itself, under its own file name, and
// removes the folders that empties. A file whose name is already taken there stays where it is and is named in `kept`.
// `moved` gets the relative paths of the files that moved. False when a move fails.
bool Flatten_Matching_Files(std::wstring const & folder, std::vector<std::wstring> const & patterns, std::vector<std::wstring> & moved, std::vector<std::wstring> & kept, FileFailureType & failure);

// What a step created or replaced, so a failure can undo it. Rollback restores replaced files from their backups and
// removes created files and folders, newest first. Commit drops the backups.
class JournalType
{
	public:
		void Created_File(std::wstring const & path);
		void Created_Folder(std::wstring const & path);

		// Moves an existing file to a backup beside it and records it. False when the file could not be moved aside.
		bool Back_Up_File(std::wstring const & path, FileFailureType & failure);

		// Keeps the steps in a file as they are made, so that a run that is killed can be rolled back by the next one.
		// Rollback and Commit delete the file.
		void Persist(std::wstring const & file);

		// Rolls back the steps a killed run left in the file, then deletes it. A run that was killed after Commit had begun is
		// complete, so only its backups go. True when steps were undone.
		static bool Recover(std::wstring const & file);

		void Rollback(void);
		void Commit(void);
		bool Empty(void) const { return Steps.empty(); }

	private:
		struct StepType
		{
			std::wstring Path;
			std::wstring Backup;
			bool IsFolder = false;
		};
		void Add(StepType const & step);

		std::vector<StepType> Steps;
		std::wstring File;
};

}
