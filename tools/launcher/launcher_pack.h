/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "launcher_content.h"

/*
 * Recognises a mission pack in a zip or folder by what it holds, with or without a mod.ini: mission maps, a mission list of
 * the original launcher, and archives and INI files named after the game they belong to. Nothing in the source is run or
 * changed. docs/INSTALLER.md describes the rules.
 */
namespace launcher::content {

// The files of a zip or an unpacked folder, read without unpacking it.
class SourceReaderType
{
	public:
		struct FileType
		{
			// The path below the source, with /.
			std::wstring Name;
			std::uint64_t Size = 0;
		};

		SourceReaderType(void);
		~SourceReaderType(void);
		SourceReaderType(SourceReaderType const &) = delete;
		SourceReaderType & operator=(SourceReaderType const &) = delete;

		// False with the reason for a file that is no zip, a zip with a password and one packed in a way that is not read.
		bool Open(std::wstring const & path, std::wstring & error);

		std::vector<FileType> const & Files(void) const { return Listed; }

		// The bytes of a file; empty when it is larger than the limit or cannot be read.
		std::string Read(FileType const & file, std::uint64_t limit) const;

	private:
		struct ZipType;
		std::unique_ptr<ZipType> Zip;
		std::wstring Folder;
		std::vector<FileType> Listed;
};

// A game a pack may go on: Yuri's Revenge, whose folder is empty, or a total conversion.
struct PackGameType
{
	std::wstring Folder;
	std::wstring Name;

	// The names of the files that belong to this game, as patterns: RULESMO.INI, EXPANDMO??.MIX, MapsMO.
	std::vector<std::wstring> Names;
	bool Installed = true;
};

// The names a game gives its files, from its mod.ini; an empty text gives those of Yuri's Revenge.
std::vector<std::wstring> Pack_Game_Names(std::string const & manifest);

struct PackPlanType
{
	// What to install: the folder, the name, Root, Added and LeaveOut are filled in.
	ModType Mod;

	// The games the pack can be for, by folder. One when the files say so, several when they fit more than one game, and none
	// when they do not say; For is then empty and the caller decides.
	std::vector<std::wstring> Games;

	// Set when the pack names its game itself, in its mod.ini or the data file.
	bool GameIsNamed = false;

	// The mission maps, by file name without a folder, and the types of the objects on them that the maps do not declare, for
	// the comparison with a game's rules. Types are upper case.
	std::vector<std::wstring> Maps;
	std::vector<std::wstring> Types;

	// Whether the pack has a mission list, its own or one made from its maps. A pack of archives alone may have neither.
	bool HasList = false;

	// What the unpacked pack takes on the disk, and the files that are left out because only the original launcher needs them.
	std::uint64_t Bytes = 0;
	std::vector<std::wstring> LeftOut;
};

// True when the source is a mission pack. When it is not, `error` says why; is_mod is set for a mod of another kind, which the
// Mods screen installs.
bool Identify_Pack(DataType const & data, std::vector<PackGameType> const & games, std::wstring const & path, PackPlanType & plan, bool & is_mod, std::wstring & error);

// Puts the game the pack goes on in the mod.ini that is written for it. An empty folder is Yuri's Revenge.
void Set_Pack_Game(PackPlanType & plan, std::wstring const & game);

// Gives the pack a folder name, and a shown name to match, that no mod in the Mods folders has: "Name 2".
void Rename_Pack_Copy(PackPlanType & plan, PlacesType const & places);

// The folder names of a pack that are taken already, in either Mods folder.
bool Is_Folder_Taken(PlacesType const & places, std::wstring const & folder);

// mod.ini's text with one key of a section set, and everything else as it was.
// The name in the installed pack's mod.ini, which the player may have changed. An update keeps it when the pack brings no
// mod.ini of its own. Empty when there is none.
std::wstring Installed_Pack_Name(PackPlanType const & plan, PlacesType const & places);
void Keep_Installed_Name(PackPlanType & plan, PlacesType const & places);

std::string Set_Ini_Value(std::string const & text, char const * section, char const * key, std::string const & value);

// Files that a program would run or load: these are never unpacked, whatever the mod.
bool Is_Program_File(std::wstring const & name);

}
