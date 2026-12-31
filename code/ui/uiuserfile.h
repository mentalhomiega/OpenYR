/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The small INI files of the player's own that keep records (MissionProgress.ini, Statistics.ini). The reader is strict: a
// file with a line it cannot read is damaged, so the caller sets it aside instead of writing over it.

#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>


class UIUserFileClass
{
	public:
		struct SectionType
		{
			std::string Name;
			std::vector<std::pair<std::string, std::string>> Entries;
		};

		// Reads INI text into the file. Blank lines and lines that start with ; are passed over. Returns false when any other
		// line is not a [section] or a key=value inside one, and leaves the file empty.
		bool Parse(std::string_view text);

		// The text of the file, sections and keys in the order they were put.
		std::string Write(void) const;

		// Sets a key, adding the section when it is new. A key put again keeps its place and takes the new value.
		void Put(std::string_view section, std::string_view key, std::string_view value);

		// The value of a key, or null when the file has none. Section and key names match without regard to case.
		std::string const * Find(std::string_view section, std::string_view key) const;

		// The section, or null when the file has none.
		SectionType const * Section(std::string_view section) const;

		std::vector<SectionType> Sections;

	private:
		SectionType * Mutable_Section(std::string_view name);
};


enum class UIUserFileRead
{
	OK,
	MISSING,
	DAMAGED,
};

// Reads the file at path. A file that is not there is MISSING; one that cannot be read or does not parse is DAMAGED.
UIUserFileRead UI_User_File_Read(std::string const & path, UIUserFileClass & file);

// Writes the file to a temporary file beside path and moves it over the old one, so a failed write keeps the old file.
bool UI_User_File_Write(std::string const & path, UIUserFileClass const & file);

// Renames the file at path to the first free name of the form path.damaged, path.damaged2 and so on, so a later write cannot
// replace it. Returns the new path, or an empty string when the file could not be moved.
std::string UI_User_File_Set_Aside(std::string const & path);

// Sets the file at path aside unless it is missing or empty, for a file its reader found nothing in. Returns the new path,
// or an empty string when the file stayed.
std::string UI_User_File_Keep_Unreadable(std::string const & path);

enum class UIUserFileLoad
{
	OK,
	MISSING,

	// The file could not be read; it was moved to another name and the record is empty.
	SET_ASIDE,

	// The file could not be read and could not be moved either; the record is empty and the file is still there.
	SET_ASIDE_FAILED,
};

// Reads the record kept in the file at path. A Record has Load(UIUserFileClass const &), which returns false for a value it cannot
// read. A file that cannot be read is moved to another name, which aside receives, so the next write does not replace it.
template<class Record>
UIUserFileLoad UI_User_File_Load_Record(std::string const & path, Record & record, std::string & aside)
{
	UIUserFileClass file;
	UIUserFileRead const read = UI_User_File_Read(path, file);
	if (read == UIUserFileRead::MISSING) {
		return(UIUserFileLoad::MISSING);
	}
	if (read == UIUserFileRead::OK && record.Load(file)) {
		return(UIUserFileLoad::OK);
	}
	record = Record();
	aside = UI_User_File_Set_Aside(path);
	return(aside.empty() ? UIUserFileLoad::SET_ASIDE_FAILED : UIUserFileLoad::SET_ASIDE);
}

// Reads a whole number written in decimal digits, from 0 up to what a long long holds. Returns false for anything else.
bool UI_User_File_Parse_Count(std::string_view text, long long & value);
