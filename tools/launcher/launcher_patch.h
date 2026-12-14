/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "setup_core.h"

#include <cstdint>
#include <string>
#include <vector>

/*
 * The file-level update. A release lists every installed file with its size and SHA-256 in
 * OpenYR-<tag>-files.json and may offer OpenYR-<tag>-patch-from-<build>.zip, which holds only the files
 * that differ from <build>. The launcher compares the list with what is on disk, checks every file it
 * is given against the list, and swaps the changed files in with a backup that is rolled back on any
 * failure. No network, window or process is used here, so the tests drive it against temporary folders.
 * docs/LAUNCHER.md describes the flow.
 */
namespace launcher {

struct FileEntryType
{
	// Relative to the install folder, with backslashes, as the install record names it.
	std::wstring Path;
	std::uint64_t Size = 0;

	// Lower-case hex.
	std::string Sha256;
};

struct FileListType
{
	std::wstring Build;
	std::wstring Commit;
	std::vector<FileEntryType> Files;
};

// Reads OpenYR-<tag>-files.json. The paths must be names the setup would install, so a list can not
// name the player's own files (user\, OPENTS.INI, the install record) or leave the install folder.
// The list must hold OpenYRGame.exe and no name twice. On failure, error says why.
bool Parse_File_List(std::string const & json, FileListType & list, std::wstring & error);

// The SHA-256 digest of the bytes in lower-case hex, or an empty string when the system has none.
std::string Sha256_Hex(std::string const & bytes);

struct PatchPlanType
{
	// The listed files that are missing or differ from the list on disk, in the list's order.
	std::vector<FileEntryType> Changed;

	// Files the install record names that the list does not, apart from the uninstaller.
	std::vector<std::wstring> Removed;
};

// Compares the list with the files in the install folder, which are read and hashed: a damaged or
// edited file is changed even when the record says the build is right.
PatchPlanType Plan_Patch(FileListType const & target, setup::InstalledType const & installed, std::wstring const & folder);

// Reads the files of a patch zip, whose entries are stored or deflated.
bool Load_Patch_Zip(std::string const & archive, std::vector<setup::PayloadFileType> & files, std::wstring & error);

// Brings the install to the list. Every changed file must be in payload with the size and digest the
// list gives, or nothing is touched. The files are staged in a folder inside the install, the old ones
// are moved aside, the new ones moved in and the record rewritten; a failure at any step puts every
// old file back and leaves the install as it was. Files under user\ are never read or written.
// On success the stage and its backups are removed.
bool Apply_Patch(std::wstring const & folder, FileListType const & target, PatchPlanType const & plan, std::vector<setup::PayloadFileType> const & payload, setup::InstalledType const & installed, std::wstring & error);

// The folder inside the install that holds the staged and the replaced files while a patch is applied.
inline constexpr wchar_t const * const PatchStageFolder = L"openyr-update.tmp";

// Undoes an update that a killed run left half done: the files it moved aside go back and the stage folder is removed.
// An update that had finished only has the stage folder removed. True when files were put back. Apply_Patch calls it first.
bool Recover_Patch(std::wstring const & folder);

}
