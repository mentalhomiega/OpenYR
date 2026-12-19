/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "modchoice.h"
#include "strutil.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <map>


static std::string Trim(std::string const & text)
{
	std::string::size_type first = text.find_first_not_of(" \t");
	if (first == std::string::npos) {
		return(std::string());
	}

	std::string::size_type last = text.find_last_not_of(" \t");
	return(text.substr(first, last - first + 1));
}


bool Is_Mod_Staging_Folder(std::string const & name)
{
	return(Equals_No_Case(name, ModStagingFolder));
}


/// <summary>
/// Splits a configured mod list into the mods it names, in the order written, with the
/// whitespace around each name dropped and empty entries passed over. Names are separated by
/// commas, since a semicolon opens a comment in the file the list is written in.
/// </summary>
std::vector<std::string> Parse_Mod_List(char const * list)
{
	std::vector<std::string> names;

	if (list == nullptr) {
		return(names);
	}

	std::string const text = list;
	std::string::size_type start = 0;

	for (;;) {
		std::string::size_type end = text.find(',', start);
		if (end == std::string::npos) {
			end = text.length();
		}

		std::string const name = Trim(text.substr(start, end - start));
		if (!name.empty()) {
			names.push_back(name);
		}

		if (end == text.length()) {
			break;
		}
		start = end + 1;
	}

	return(names);
}


std::string Mod_List_Setting(std::string const & list)
{
	return(list.empty() ? std::string(",") : list);
}


static std::string Lower(std::string const & text)
{
	std::string lower = text;
	for (char & ch : lower) {
		ch = (char)std::tolower((unsigned char)ch);
	}
	return(lower);
}


static std::string Folder_Key(std::string const & folder)
{
	std::string key = Lower(folder);
	std::replace(key.begin(), key.end(), '/', '\\');
	return(key);
}


ModKindType Mod_Kind_From_Text(std::string const & text)
{
	std::string const word = Lower(Trim(text));
	if (word == "total") {
		return(ModKindType::TOTAL);
	}
	if (word == "submod") {
		return(ModKindType::SUBMOD);
	}
	if (word == "missions") {
		return(ModKindType::MISSIONS);
	}
	return(ModKindType::ORDINARY);
}


char const * Mod_Kind_Word(ModKindType kind)
{
	switch (kind) {
		case ModKindType::TOTAL:
			return("total");
		case ModKindType::SUBMOD:
			return("submod");
		case ModKindType::MISSIONS:
			return("missions");
		default:
			return("");
	}
}


char const * Mod_Kind_Label(ModKindType kind)
{
	switch (kind) {
		case ModKindType::TOTAL:
			return("Total conversion");
		case ModKindType::SUBMOD:
			return("Submod");
		case ModKindType::MISSIONS:
			return("Mission pack");
		default:
			return("");
	}
}


// The lower case own folder name of a mod, which is how a submod or mission pack names the mod it goes on.
static std::string Own_Key(ModChoiceType const & mod)
{
	return(Lower(Mod_Folder_Own_Name(mod.Folder)));
}


// The mod a submod or mission pack names, or empty when it names none or only itself.
static std::string Named_Parent(ModChoiceType const & mod)
{
	std::string const parent = Lower(Mod_Folder_Own_Name(Trim(mod.For)));
	return((parent == Own_Key(mod)) ? std::string() : parent);
}


static bool Less_By_Name(ModChoiceType const & left, ModChoiceType const & right)
{
	std::string const leftname = Lower(left.Name);
	std::string const rightname = Lower(right.Name);
	if (leftname != rightname) {
		return(leftname < rightname);
	}
	return(Folder_Key(left.Folder) < Folder_Key(right.Folder));
}


/// <summary>
/// Gathers the mods the screen offers. A mod named a second time, by the same list or by
/// both, is one mod: a listed mod the command line also names keeps its listed place, as it
/// does when the game starts.
/// </summary>
/// <param name="listed">The mods Mods= lists, in its order.</param>
/// <param name="commandline">The mods -MOD= names, in the order given.</param>
/// <param name="found">The folders in the Mods folder.</param>
ModChoiceClass::ModChoiceClass(std::vector<ModChoiceType> const & listed, std::vector<ModChoiceType> const & commandline, std::vector<ModChoiceType> const & found)
{
	int id = 0;

	auto known = [this](std::string const & key) -> ModChoiceType * {
		for (ModChoiceType & mod : Entries) {
			if (Folder_Key(mod.Folder) == key) {
				return(&mod);
			}
		}
		return(nullptr);
	};

	for (ModChoiceType mod : listed) {
		if (known(Folder_Key(mod.Folder)) != nullptr) {
			continue;
		}
		mod.Id = ++id;
		mod.Listed = true;
		mod.CommandLine = false;
		Entries.push_back(mod);
		Original.push_back(mod.Entry);
	}

	for (ModChoiceType mod : commandline) {
		std::string const key = Folder_Key(mod.Folder);
		if (std::find(CommandLineFolders.begin(), CommandLineFolders.end(), key) != CommandLineFolders.end()) {
			continue;
		}
		CommandLineFolders.push_back(key);

		if (ModChoiceType * same = known(key)) {
			same->CommandLine = true;
			continue;
		}
		mod.Id = ++id;
		mod.Listed = false;
		mod.CommandLine = true;
		Entries.push_back(mod);
	}

	for (ModChoiceType mod : found) {
		if (known(Folder_Key(mod.Folder)) != nullptr) {
			continue;
		}
		mod.Id = ++id;
		mod.Listed = false;
		mod.CommandLine = false;
		Entries.push_back(mod);
	}

	Arrange();
}


void ModChoiceClass::Add_Found(std::vector<ModChoiceType> const & found)
{
	int id = 0;
	for (ModChoiceType const & mod : Entries) {
		id = std::max(id, mod.Id);
	}

	for (ModChoiceType mod : found) {
		std::string const key = Folder_Key(mod.Folder);
		auto const same = std::find_if(Entries.begin(), Entries.end(), [&key](ModChoiceType const & entry) { return(Folder_Key(entry.Folder) == key); });
		if (same != Entries.end()) {
			same->Name = mod.Name;
			same->Description = mod.Description;
			same->Found = true;
			same->Kind = mod.Kind;
			same->For = mod.For;
			same->Declared = mod.Declared;
			same->ChangesRules = mod.ChangesRules;
			continue;
		}
		mod.Id = ++id;
		mod.Listed = false;
		mod.CommandLine = false;
		Entries.push_back(mod);
	}

	Apply_Kinds(KindData);
}


void ModChoiceClass::Apply_Kinds(std::vector<ModKindEntryType> const & data)
{
	KindData = data;
	for (ModChoiceType & mod : Entries) {
		if (mod.Declared) {
			continue;
		}
		std::string const own = Own_Key(mod);
		auto const same = std::find_if(KindData.begin(), KindData.end(), [&own](ModKindEntryType const & entry) { return(Lower(entry.Folder) == own); });
		mod.Kind = (same != KindData.end()) ? same->Kind : ModKindType::ORDINARY;
		mod.For = (same != KindData.end()) ? same->For : std::string();
	}
	Arrange();
}


ModChoiceType const * ModChoiceClass::Find(int id) const
{
	int const index = Index_Of(id);
	return((index >= 0) ? &Entries[index] : nullptr);
}


bool ModChoiceClass::Is_Listable(std::string const & entry)
{
	if (entry.empty() || entry.find_first_of(",;") != std::string::npos) {
		return(false);
	}
	return(!std::isspace((unsigned char)entry.front()) && !std::isspace((unsigned char)entry.back()));
}


/// <summary>
/// Gives a mod's place in the order the game reads the mods, counting from one, or zero for
/// a mod that is off or whose folder does not exist.
/// </summary>
int ModChoiceClass::Place(int id) const
{
	int place = 0;
	for (ModChoiceType const & mod : Entries) {
		bool const read = Is_On(mod) && mod.Found;
		if (read) {
			place++;
		}
		if (mod.Id == id) {
			return(read ? place : 0);
		}
	}
	return(0);
}


bool ModChoiceClass::Can_Toggle(int id) const
{
	return(Plan_Toggle(id).Allowed);
}


ModChoiceType const * ModChoiceClass::Find_Own(std::string const & key) const
{
	for (ModChoiceType const & mod : Entries) {
		if (Own_Key(mod) == key) {
			return(&mod);
		}
	}
	return(nullptr);
}


/// <summary>
/// Gives what a mod counts as. A submod or mission pack that names a mod that is no total conversion goes on nothing,
/// so it counts as an ordinary mod, as does a submod that names none. One that names a total conversion that is not
/// installed keeps its kind; Needs_Folder says what it lacks.
/// </summary>
ModKindType ModChoiceClass::Role(ModChoiceType const & mod) const
{
	if (mod.Kind != ModKindType::SUBMOD && mod.Kind != ModKindType::MISSIONS) {
		return(mod.Kind);
	}

	std::string const named = Named_Parent(mod);
	if (named.empty()) {
		return((mod.Kind == ModKindType::MISSIONS) ? ModKindType::MISSIONS : ModKindType::ORDINARY);
	}

	ModChoiceType const * const parent = Find_Own(named);
	return((parent != nullptr && parent->Kind != ModKindType::TOTAL) ? ModKindType::ORDINARY : mod.Kind);
}


ModChoiceType const * ModChoiceClass::Parent_Of(ModChoiceType const & mod) const
{
	ModKindType const role = Role(mod);
	if (role != ModKindType::SUBMOD && role != ModKindType::MISSIONS) {
		return(nullptr);
	}

	std::string const named = Named_Parent(mod);
	ModChoiceType const * const parent = named.empty() ? nullptr : Find_Own(named);
	return((parent != nullptr && parent->Found) ? parent : nullptr);
}


std::string ModChoiceClass::Needs_Folder(ModChoiceType const & mod) const
{
	ModKindType const role = Role(mod);
	if (role != ModKindType::SUBMOD && role != ModKindType::MISSIONS) {
		return(std::string());
	}

	std::string const named = Named_Parent(mod);
	if (named.empty()) {
		return(std::string());
	}
	ModChoiceType const * const parent = Find_Own(named);
	return((parent == nullptr || !parent->Found) ? Mod_Folder_Own_Name(Trim(mod.For)) : std::string());
}


std::string ModChoiceClass::Parent_Name(ModChoiceType const & mod)
{
	return(Named_Parent(mod));
}


ModChoiceType const * ModChoiceClass::Main_Game(void) const
{
	for (ModChoiceType const & mod : Entries) {
		if (mod.Kind == ModKindType::TOTAL && Is_On(mod) && mod.Found) {
			return(&mod);
		}
	}
	return(nullptr);
}


// Whether the mod is a submod or mission pack of the total conversion with that number.
bool ModChoiceClass::Is_Dependent(ModChoiceType const & mod, int main) const
{
	ModChoiceType const * const parent = Parent_Of(mod);
	return(parent != nullptr && parent->Id == main);
}


/// <summary>
/// Works out what turning a mod on or off takes with it. A total conversion turned on turns off the other total
/// conversions with their submods and mission packs, and the mission packs of Yuri's Revenge; one turned off takes its
/// submods and mission packs with it. A submod or mission pack turned on brings its total conversion on, with the same
/// turning off for the others. Mission packs and submods of one game combine freely. An ordinary mod changes
/// nothing else. A mod only the command line names stays on, so a change that would turn one off cannot be made.
/// </summary>
ModToggleType ModChoiceClass::Plan_Toggle(int id) const
{
	ModToggleType plan;
	ModChoiceType const * const mod = Find(id);
	if (mod == nullptr) {
		return(plan);
	}
	if (Is_Locked(*mod)) {
		plan.Locked = mod->Id;
		return(plan);
	}
	if (!mod->Listed && !Is_Listable(mod->Entry)) {
		return(plan);
	}

	ModKindType const role = Role(*mod);
	int keep = 0;

	if (mod->Listed) {
		for (ModChoiceType const & other : Entries) {
			if (role == ModKindType::TOTAL && Is_On(other) && Is_Dependent(other, mod->Id)) {
				plan.Off.push_back(other.Id);
			}
		}

	} else if (role != ModKindType::ORDINARY) {
		plan.Needs = Needs_Folder(*mod);
		if (!plan.Needs.empty()) {
			return(plan);
		}

		ModChoiceType const * const parent = (role == ModKindType::TOTAL) ? mod : Parent_Of(*mod);
		keep = (parent != nullptr) ? parent->Id : 0;
		if (parent != nullptr && parent != mod && !Is_On(*parent)) {
			if (!Is_Listable(parent->Entry)) {
				return(plan);
			}
			plan.On.push_back(parent->Id);
		}

		for (ModChoiceType const & other : Entries) {
			if (other.Id == id || !Is_On(other)) {
				continue;
			}
			ModKindType const kind = Role(other);
			ModChoiceType const * const other_parent = Parent_Of(other);
			bool off = false;
			if (kind == ModKindType::TOTAL) {
				off = other.Id != keep;
			} else if (kind == ModKindType::SUBMOD) {
				off = other_parent != nullptr && other_parent->Id != keep;
			} else if (kind == ModKindType::MISSIONS) {
				bool const for_yuri = Named_Parent(other).empty();
				off = for_yuri ? keep != 0 : (other_parent != nullptr && other_parent->Id != keep);
			}
			if (off) {
				plan.Off.push_back(other.Id);
			}
		}
	}

	for (int off : plan.Off) {
		ModChoiceType const * const other = Find(off);
		if (other != nullptr && other->CommandLine) {
			plan.Locked = off;
			return(plan);
		}
	}
	plan.Allowed = true;
	return(plan);
}


// Choosing Yuri's Revenge turns the total conversion off with its submods and mission packs.
ModToggleType ModChoiceClass::Plan_Yuri(void) const
{
	ModToggleType plan;
	for (ModChoiceType const & mod : Entries) {
		if (!Is_On(mod)) {
			continue;
		}
		ModKindType const role = Role(mod);
		bool const goes_on_main = (role == ModKindType::SUBMOD || role == ModKindType::MISSIONS) && Parent_Of(mod) != nullptr;
		if (role == ModKindType::TOTAL || goes_on_main) {
			plan.Off.push_back(mod.Id);
			if (mod.CommandLine && plan.Locked == 0) {
				plan.Locked = mod.Id;
			}
		}
	}
	plan.Allowed = !plan.Off.empty() && plan.Locked == 0;
	return(plan);
}


bool ModChoiceClass::Choose_Yuri(void)
{
	ModToggleType const plan = Plan_Yuri();
	if (!plan.Allowed) {
		return(false);
	}
	for (int off : plan.Off) {
		Set_Listed(off, false);
	}
	Changed = true;
	Arrange();
	return(true);
}


// The words a row shows beside an active mission pack that changes the rules, after any problem with its place.
std::string ModChoiceClass::Rule_Note(int id) const
{
	std::string note = Rule_Problem(id);
	ModChoiceType const * const mod = Find(id);
	if (mod != nullptr && Is_On(*mod) && mod->ChangesRules && Role(*mod) == ModKindType::MISSIONS) {
		note += note.empty() ? "Changes rules" : ", Changes rules";
	}
	return(note);
}


std::string ModChoiceClass::Rule_Problem(int id) const
{
	ModChoiceType const * const mod = Find(id);
	if (mod == nullptr || !Is_On(*mod)) {
		return(std::string());
	}

	ModKindType const role = Role(*mod);
	if (role == ModKindType::TOTAL) {
		for (ModChoiceType const & other : Entries) {
			if (other.Id != id && Is_On(other) && Role(other) == ModKindType::TOTAL) {
				return("Two main games");
			}
		}
		return(std::string());
	}
	if (role != ModKindType::SUBMOD && role != ModKindType::MISSIONS) {
		return(std::string());
	}

	std::string const named = Named_Parent(*mod);
	if (!named.empty()) {
		ModChoiceType const * const parent = Find_Own(named);
		std::string const name = (parent != nullptr) ? parent->Name : Mod_Folder_Own_Name(Trim(mod->For));
		if (parent == nullptr || !parent->Found || !Is_On(*parent)) {
			return("Needs " + name);
		}
		if (Index_Of(parent->Id) > Index_Of(id)) {
			return("Wrong order");
		}
	} else if (role == ModKindType::MISSIONS && Main_Game() != nullptr) {
		return("Yuri's Revenge only");
	}

	return(std::string());
}


// The listed mods the mod can be moved among: the mission packs or the submods of one game, or the ordinary mods. A
// total conversion has no order to keep.
std::vector<int> ModChoiceClass::Siblings(ModChoiceType const & mod) const
{
	std::vector<int> ids;
	ModKindType const role = Role(mod);
	if (role == ModKindType::TOTAL) {
		return(ids);
	}
	for (ModChoiceType const & other : Entries) {
		if (other.Listed && Role(other) == role && (role == ModKindType::ORDINARY || Named_Parent(other) == Named_Parent(mod))) {
			ids.push_back(other.Id);
		}
	}
	return(ids);
}


bool ModChoiceClass::Can_Move(int id, int step) const
{
	ModChoiceType const * const mod = Find(id);
	if (mod == nullptr || step == 0 || !mod->Listed) {
		return(false);
	}
	std::vector<int> const siblings = Siblings(*mod);
	int const place = (int)(std::find(siblings.begin(), siblings.end(), id) - siblings.begin());
	int const target = place + step;
	return(place < (int)siblings.size() && target >= 0 && target < (int)siblings.size());
}


/// <summary>
/// Turns a mod on or off in the list. A mod turned on goes to the end of the list, so it is
/// read after every mod already on; one turned off rejoins the mods that are off. A mod only
/// the command line names cannot be turned off.
/// </summary>
/// <returns>bool; Was the mod turned on or off?</returns>
bool ModChoiceClass::Toggle(int id)
{
	ModToggleType const plan = Plan_Toggle(id);
	if (!plan.Allowed) {
		return(false);
	}

	for (int off : plan.Off) {
		Set_Listed(off, false);
	}
	for (int on : plan.On) {
		Set_Listed(on, true);
	}
	Set_Listed(id, !Find(id)->Listed);

	Changed = true;
	Arrange();
	return(true);
}


// Puts a mod in or out of the list: one turned on goes to the end of the listed mods, one turned off to the mods that are off.
void ModChoiceClass::Set_Listed(int id, bool listed)
{
	int const index = Index_Of(id);
	if (index < 0 || Entries[index].Listed == listed) {
		return;
	}

	ModChoiceType mod = Entries[index];
	Entries.erase(Entries.begin() + index);

	mod.Listed = listed;
	if (listed) {
		Entries.insert(Entries.begin() + Listed_Count(), mod);
	} else {
		Entries.push_back(mod);
	}
}


/// <summary>
/// Moves a listed mod the number of places given among the mods it can be moved among, earlier for a negative step.
/// </summary>
/// <returns>bool; Was the mod moved? A mod the list does not hold, or a step past either end
/// of its group, moves nothing.</returns>
bool ModChoiceClass::Move(int id, int step)
{
	if (!Can_Move(id, step)) {
		return(false);
	}

	std::vector<int> const siblings = Siblings(*Find(id));
	int const place = (int)(std::find(siblings.begin(), siblings.end(), id) - siblings.begin());
	int const target = Index_Of(siblings[place + step]);

	int const index = Index_Of(id);
	ModChoiceType const mod = Entries[index];
	Entries.erase(Entries.begin() + index);
	Entries.insert(Entries.begin() + target, mod);

	Changed = true;
	Arrange();
	return(true);
}


/// <summary>
/// Gives the value for Mods=: the listed mods in order, each as it was named, separated by
/// commas. Mods only the command line names are left out.
/// </summary>
std::string ModChoiceClass::List(void) const
{
	std::string list;
	for (ModChoiceType const & mod : Entries) {
		if (!mod.Listed) {
			continue;
		}
		if (!list.empty()) {
			list += ",";
		}
		list += mod.Entry;
	}
	return(list);
}


// Whether the listed mods or their order differ from the list the choice started with, once
// that list's repeats are dropped.
bool ModChoiceClass::Is_Changed(void) const
{
	std::vector<std::string> now;
	for (ModChoiceType const & mod : Entries) {
		if (mod.Listed) {
			now.push_back(mod.Entry);
		}
	}
	return(now != Original);
}


int ModChoiceClass::Index_Of(int id) const
{
	for (int index = 0; index < (int)Entries.size(); index++) {
		if (Entries[index].Id == id) {
			return(index);
		}
	}
	return(-1);
}


int ModChoiceClass::Listed_Count(void) const
{
	return((int)std::count_if(Entries.begin(), Entries.end(), [](ModChoiceType const & mod) { return(mod.Listed); }));
}


int ModChoiceClass::Command_Line_Place(ModChoiceType const & mod) const
{
	if (!mod.CommandLine) {
		return(INT_MAX);
	}
	auto found = std::find(CommandLineFolders.begin(), CommandLineFolders.end(), Folder_Key(mod.Folder));
	return((int)(found - CommandLineFolders.begin()));
}


// Where a kind of mod goes in the list: the total conversion, its mission packs, its submods, then the ordinary mods.
static int Kind_Rank(ModKindType kind)
{
	switch (kind) {
		case ModKindType::TOTAL:
			return(0);
		case ModKindType::MISSIONS:
			return(1);
		case ModKindType::SUBMOD:
			return(2);
		default:
			return(3);
	}
}


void ModChoiceClass::Arrange(void)
{
	auto rest = std::stable_partition(Entries.begin(), Entries.end(), [](ModChoiceType const & mod) { return(mod.Listed); });

	// Once the player has changed something the list is written in the order the rules give, each group in the order it
	// was in. A list not yet changed is left as it was written.
	if (Changed) {
		std::map<int, int> rank;
		for (ModChoiceType const & mod : Entries) {
			rank[mod.Id] = Kind_Rank(Role(mod));
		}
		std::stable_sort(Entries.begin(), rest, [&rank](ModChoiceType const & left, ModChoiceType const & right) { return(rank[left.Id] < rank[right.Id]); });
	}
	std::stable_sort(rest, Entries.end(), [this](ModChoiceType const & left, ModChoiceType const & right) {
		int const leftplace = Command_Line_Place(left);
		int const rightplace = Command_Line_Place(right);
		if (leftplace != rightplace) {
			return(leftplace < rightplace);
		}
		return(Less_By_Name(left, right));
	});
}
