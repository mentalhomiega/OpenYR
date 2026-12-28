/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "replayfile.h"

#include <cstdint>
#include <string>
#include <vector>

/*
 * The replays in a folder, as a list of them shows them. Nothing here knows the engine: the folder
 * is handed in and the files are read with the replay file module.
 */
namespace ReplayList
{
	struct EntryType
	{
		// The file's name inside the folder, and its full path.
		std::string File;
		std::string Path;

		// OK when the file was read. Any other result means Header and the fields below are empty.
		ReplayFile::LoadResult Load = ReplayFile::LoadResult::OK;

		ReplayFile::HeaderType Header;

		// The last frame the recording reached, whether it ended normally, and the result it kept.
		std::uint32_t Frames = 0;
		bool IsComplete = false;
		ReplayFile::ResultType Result = ReplayFile::ResultType::UNKNOWN;

		// The frame the match was found out of sync on, or 0, and whether the player marked the recording to keep.
		std::uint32_t OutOfSyncFrame = 0;
		bool IsKept = false;

		// The file's length in bytes.
		std::uint64_t Bytes = 0;

		// When the match was recorded: the header's time, or the file's own when the header has none.
		std::uint32_t When = 0;
	};

	// Reads every .rep file in the folder, newest first. A file that is not a replay is listed with the reason.
	std::vector<EntryType> Scan(std::string const & folder);

	// The recordings that are deleted once there are more than this many, or once they take up more than this.
	constexpr std::size_t KEEP_FILES = 50;
	constexpr std::uint64_t KEEP_BYTES = 200u * 1024u * 1024u;

	// Deletes the oldest recordings until at most that many files and bytes are left, and returns the names of the deleted
	// files. The newest recording stays whatever its size. A file the player renamed or marked to keep, or that this build
	// cannot read, is never deleted and does not count.
	std::vector<std::string> Prune(std::string const & folder, std::size_t files = KEEP_FILES, std::uint64_t bytes = KEEP_BYTES);

	// The local date and time as "2026-10-28 16:11", or an empty string for zero.
	std::string Format_Date(std::uint32_t seconds);

	// A length as "m:ss", or "h:mm:ss" from an hour on.
	std::string Format_Length(std::uint32_t seconds);

	// The seats of a match as "Tester vs Classic 1, Classic 2": the people, then the computers, numbered as in the match. A match
	// without computers lists its people alone. Spectators are left out.
	std::string Describe_Players(ReplayFile::HeaderType const & header);
}
