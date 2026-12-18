/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <vector>

/*
 * The mods a player chooses between on the Mods screen, and the Mods= list the choice makes.
 * Nothing here reads or writes a file.
 */

// Splits a Mods= list into the mods it names, in the order written, with the whitespace around
// each name dropped and empty entries passed over.
std::vector<std::string> Parse_Mod_List(char const * list);

// The folder inside a Mods folder where the launcher stages a mod download while it installs. It is not a
// mod: the mod lists skip it.
inline constexpr char const * const ModStagingFolder = "openyr-download.tmp";
bool Is_Mod_Staging_Folder(std::string const & name);

// The value Mods= holds for a list. An INI file cannot hold an empty value, so a list naming no
// mod is a lone comma, which still overrides a deployment's list.
std::string Mod_List_Setting(std::string const & list);


struct ModChoiceType
{
	// How Mods= or -MOD= names the mod: a folder in the Mods folder, or a path.
	std::string Entry;

	// The folder, ending in a separator. Two mods with the same folder are one mod.
	std::string Folder;

	std::string Name;
	std::string Description;

	// Whether the folder exists; the game skips a mod whose folder does not.
	bool Found = true;

	// Set by ModChoiceClass: a number naming the mod while the choice lasts, whether Mods=
	// lists it, and whether -MOD= names it.
	int Id = 0;
	bool Listed = false;
	bool CommandLine = false;
};


class ModChoiceClass
{
	public:
		ModChoiceClass(void) = default;
		ModChoiceClass(std::vector<ModChoiceType> const & listed, std::vector<ModChoiceType> const & commandline, std::vector<ModChoiceType> const & found);

		// The mods as the screen shows them: those Mods= lists in its order, then those only the
		// command line names in its order, then the rest by name.
		std::vector<ModChoiceType> const & Mods(void) const { return(Entries); }
		ModChoiceType const * Find(int id) const;

		// A mod is on when Mods= lists it or the command line names it. One only the command
		// line names stays on whatever the list says.
		static bool Is_On(ModChoiceType const & mod) { return(mod.Listed || mod.CommandLine); }
		static bool Is_Locked(ModChoiceType const & mod) { return(mod.CommandLine && !mod.Listed); }

		// Whether Mods= can hold the name: the list has no way to write a comma, a semicolon,
		// or whitespace at either end of a name.
		static bool Is_Listable(std::string const & entry);

		int Place(int id) const;

		// Takes in the folders found since: a new one joins as a mod that is off, and a known one takes the name,
		// description and existence given. The list and its order stay as the player has them.
		void Add_Found(std::vector<ModChoiceType> const & found);

		bool Can_Toggle(int id) const;
		bool Can_Move(int id, int step) const;
		bool Toggle(int id);
		bool Move(int id, int step);

		std::string List(void) const;
		bool Is_Changed(void) const;

	private:
		int Index_Of(int id) const;
		int Listed_Count(void) const;
		int Command_Line_Place(ModChoiceType const & mod) const;
		void Arrange(void);

		std::vector<ModChoiceType> Entries;
		std::vector<std::string> CommandLineFolders;
		std::vector<std::string> Original;
};
