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

// What a mod is for. A total conversion is a game of its own and one is chosen at a time; a submod changes a total
// conversion and a mission pack adds missions to one (or to Yuri's Revenge when it names none); everything else is an
// ordinary mod, which goes with any of them.
enum class ModKindType {
	ORDINARY,
	TOTAL,
	SUBMOD,
	MISSIONS,
};

// Reads the word of Type=: total, submod or missions, whatever the case. Anything else, such as text from a mod list that
// is not ours, is an ordinary mod. The word each kind is written as, and the words the page shows for it, are empty for
// an ordinary mod.
ModKindType Mod_Kind_From_Text(std::string const & text);
char const * Mod_Kind_Word(ModKindType kind);
char const * Mod_Kind_Label(ModKindType kind);

// The folder's own name, its last part: "Mods/Name/" gives "Name". A trailing separator is ignored. The mod list and the
// mod signature name a mod this way.
inline std::string Mod_Folder_Own_Name(std::string const & folder)
{
	std::string::size_type const end = folder.find_last_not_of("\\/");
	if (end == std::string::npos) {
		return(std::string());
	}
	std::string::size_type const start = folder.find_last_of("\\/", end);
	std::string::size_type const first = (start == std::string::npos) ? 0 : start + 1;
	return(folder.substr(first, end - first + 1));
}

// What a data file (content.ini, the mod list) says of a mod's kind, found by the mod's own folder name.
struct ModKindEntryType
{
	std::string Folder;
	ModKindType Kind = ModKindType::ORDINARY;
	std::string For;
};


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

	// What the mod is for, and for a submod or mission pack the own folder name of the mod it goes on (empty: Yuri's
	// Revenge for a mission pack, nothing for a submod). Declared is set when the mod's own mod.ini names a Type; a mod
	// without one takes both from the data file, see ModChoiceClass::Apply_Kinds.
	ModKindType Kind = ModKindType::ORDINARY;
	std::string For;
	bool Declared = false;

	// Whether the mod's mod.ini names a rules file. The rules are read once for every active mod, so a mission pack that does
	// changes the rules of the game's missions and of the other packs' as well.
	bool ChangesRules = false;

	// Set by ModChoiceClass: a number naming the mod while the choice lasts, whether Mods=
	// lists it, and whether -MOD= names it.
	int Id = 0;
	bool Listed = false;
	bool CommandLine = false;
};


// What turning a mod on or off does to the others, and whether it can be done.
struct ModToggleType
{
	bool Allowed = false;

	// The other mods that turn off and the main game that turns on with the mod, by number.
	std::vector<int> Off;
	std::vector<int> On;

	// The mod only the command line names that stands in the way, or zero.
	int Locked = 0;

	// The folder name of the main game the mod goes on when it is not installed.
	std::string Needs;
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

		// Takes the kind of each mod whose mod.ini names none from the data file's entry for its folder. The data is kept
		// for the mods that are found later.
		void Apply_Kinds(std::vector<ModKindEntryType> const & data);

		// What a mod counts as once its parent is looked up: a submod that names no usable mod is an ordinary mod.
		ModKindType Role(ModChoiceType const & mod) const;

		// The installed total conversion a submod or mission pack goes on, or null for Yuri's Revenge and for a mod that
		// goes on nothing installed. Needs_Folder names the main game it goes on when that is not installed.
		ModChoiceType const * Parent_Of(ModChoiceType const & mod) const;
		std::string Needs_Folder(ModChoiceType const & mod) const;

		// The lower case own folder name of the mod a submod or mission pack names, empty when it names none (Yuri's Revenge)
		// or only itself. It is the same for a mod that names a mod that is not installed.
		static std::string Parent_Name(ModChoiceType const & mod);

		// The total conversion that is on, or null when the game is Yuri's Revenge.
		ModChoiceType const * Main_Game(void) const;

		// What turning a mod on or off, or choosing Yuri's Revenge, would change.
		ModToggleType Plan_Toggle(int id) const;
		ModToggleType Plan_Yuri(void) const;
		bool Choose_Yuri(void);

		// Why a mod that is on breaks the rules (two main games, a submod or mission pack without its game, one read
		// before its game), or empty. A list that breaks them is kept as it is until the player changes something.
		std::string Rule_Note(int id) const;
		std::string Rule_Problem(int id) const;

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
		void Apply_Plan(ModToggleType const & plan, int id);
		void Set_Listed(int id, bool listed);
		bool Is_Dependent(ModChoiceType const & mod, int main) const;
		std::vector<int> Siblings(ModChoiceType const & mod) const;
		ModChoiceType const * Find_Own(std::string const & key) const;
		int Command_Line_Place(ModChoiceType const & mod) const;
		void Arrange(void);

		std::vector<ModChoiceType> Entries;
		std::vector<std::string> CommandLineFolders;
		std::vector<std::string> Original;
		std::vector<ModKindEntryType> KindData;

		// Set by the first change the player makes: from then on the listed mods are kept in the order the rules give.
		bool Changed = false;
};
