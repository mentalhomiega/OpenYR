/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "launcher_content.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

/*
 * The logic behind the in-game mod browser (docs/INSTALLER.md): searching the list, choosing the newest copy of it,
 * and noticing the file a browser has just finished downloading. No window and no network.
 */
namespace launcher::content {

// True when every word of the query is found, ignoring case, in the mod's name, author, description or id.
// An empty query matches everything.
bool Mod_Matches_Search(ModType const & mod, std::wstring const & query);

// The index of the highest version, the first one on a tie; -1 for an empty list.
int Newest_List(std::vector<std::uint64_t> const & versions);

enum class DownloadKindType {
	Ignored,		// not a download we care about
	Partial,		// a browser's unfinished file (.crdownload, .part, .tmp ...)
	Zip,			// the game can install it
	Packed,			// .7z or .rar: the player unpacks it first
	Installer,		// .exe or .msi: never run by the game
};

DownloadKindType Classify_Download(std::wstring const & file_name);

struct FoundDownloadType
{
	std::wstring Path;
	std::uint64_t Size = 0;
	DownloadKindType Kind = DownloadKindType::Ignored;
};

// Watches one folder for a file that was created after a moment and has finished downloading: it is not
// partial and its size and time have not changed for StableMs. Times are Windows file times (100 ns since 1601).
class DownloadWatchType
{
	public:
		static std::uint64_t const StableMs = 1500;

		void Begin(std::wstring const & folder, std::uint64_t since);

		// The newest finished file that has not been dismissed. `active` is set when an unfinished download is
		// in the folder. `now_ms` is any steady millisecond clock.
		bool Poll(std::uint64_t now_ms, FoundDownloadType & found, bool & active);

		// The file is not offered again.
		void Dismiss(std::wstring const & path);

	private:
		struct SeenType
		{
			std::uint64_t Size = 0;
			std::uint64_t Written = 0;
			std::uint64_t Since = 0;
		};

		std::wstring Folder;
		std::uint64_t Start = 0;
		std::map<std::wstring, SeenType> Seen;
		std::set<std::wstring> Dismissed;
};

}
