/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "keybindings.h"
#include "strutil.h"

#include <cctype>
#include <cstring>
#include <optional>
#include <set>
#include <utility>


namespace
{

// A category for the commands whose names start with Text. An Exact rule matches only the command named Text.
struct CategoryRule
{
	char const * Text;
	HotkeyCategory Category;
	bool Exact = false;
};


// The first rule that matches a command gives its category, so where two rules match one command, the
// one listed first wins. Control groups come first, since their names share words with the camera and selection commands.
CategoryRule const Category_Rules[] = {
	{ "TeamCreate_", HOTKEY_CATEGORY_CONTROL_GROUPS },
	{ "TeamSelect_", HOTKEY_CATEGORY_CONTROL_GROUPS },
	{ "TeamAddSelect_", HOTKEY_CATEGORY_CONTROL_GROUPS },
	{ "TeamCenter_", HOTKEY_CATEGORY_CONTROL_GROUPS },
	{ "TeamAddTo_", HOTKEY_CATEGORY_CONTROL_GROUPS },

	// The cheat commands, which need debug mode, and the multiplayer debug display, which gamemd lists with them.
	{ "Debug", HOTKEY_CATEGORY_DEBUG },
	{ "MultiplayerDebug", HOTKEY_CATEGORY_DEBUG, true },

	{ "Chat", HOTKEY_CATEGORY_CHAT },
	{ "Taunt_", HOTKEY_CATEGORY_CHAT },

	{ "Scroll", HOTKEY_CATEGORY_CAMERA },
	{ "JumpCamera", HOTKEY_CATEGORY_CAMERA },
	{ "View", HOTKEY_CATEGORY_CAMERA },
	{ "SetView", HOTKEY_CATEGORY_CAMERA },
	{ "CenterView", HOTKEY_CATEGORY_CAMERA },
	{ "CenterBase", HOTKEY_CATEGORY_CAMERA },
	{ "CenterOnRadarEvent", HOTKEY_CATEGORY_CAMERA },

	{ "Sidebar", HOTKEY_CATEGORY_PRODUCTION },
	{ "LeftSidebar", HOTKEY_CATEGORY_PRODUCTION },
	{ "RightSidebar", HOTKEY_CATEGORY_PRODUCTION },
	{ "RepeatLast", HOTKEY_CATEGORY_PRODUCTION },
	{ "StructureTab", HOTKEY_CATEGORY_PRODUCTION },
	{ "DefenseTab", HOTKEY_CATEGORY_PRODUCTION },
	{ "InfantryTab", HOTKEY_CATEGORY_PRODUCTION },
	{ "UnitTab", HOTKEY_CATEGORY_PRODUCTION },
	{ "NextSidebarTab", HOTKEY_CATEGORY_PRODUCTION },
	{ "SupportPowersTab", HOTKEY_CATEGORY_PRODUCTION },
	{ "TogglePower", HOTKEY_CATEGORY_PRODUCTION },
	{ "ToggleRadar", HOTKEY_CATEGORY_PRODUCTION },
	{ "GridBuild", HOTKEY_CATEGORY_PRODUCTION },

	{ "CycleSelection", HOTKEY_CATEGORY_SELECTION },
	{ "CycleTypeSelection", HOTKEY_CATEGORY_SELECTION },
	{ "Deselect", HOTKEY_CATEGORY_SELECTION },
	{ "NextIdleHarvester", HOTKEY_CATEGORY_SELECTION },

	{ "AllToCheer", HOTKEY_CATEGORY_COMMANDS },
	{ "DeployObject", HOTKEY_CATEGORY_COMMANDS },
	{ "GuardObject", HOTKEY_CATEGORY_COMMANDS },
	{ "StopObject", HOTKEY_CATEGORY_COMMANDS },
	{ "ScatterObject", HOTKEY_CATEGORY_COMMANDS },
	{ "AttackMove", HOTKEY_CATEGORY_COMMANDS },
	{ "WaypointMode", HOTKEY_CATEGORY_COMMANDS },
	{ "PlanningMode", HOTKEY_CATEGORY_COMMANDS },
	{ "Follow", HOTKEY_CATEGORY_COMMANDS },
	{ "ToggleAlliance", HOTKEY_CATEGORY_COMMANDS },
	{ "ToggleRepair", HOTKEY_CATEGORY_COMMANDS },
	{ "ToggleSell", HOTKEY_CATEGORY_COMMANDS },
	{ "ManualPlace", HOTKEY_CATEGORY_COMMANDS },
	{ "PlaceBeacon", HOTKEY_CATEGORY_COMMANDS },
	{ "Delete", HOTKEY_CATEGORY_COMMANDS },
	{ "ForceFire", HOTKEY_CATEGORY_COMMANDS },
	{ "ForceMove", HOTKEY_CATEGORY_COMMANDS },
	{ "SelectModifier", HOTKEY_CATEGORY_COMMANDS },
	{ "QueueMove", HOTKEY_CATEGORY_COMMANDS },

	{ "Select", HOTKEY_CATEGORY_SELECTION },
	{ "TypeSelect", HOTKEY_CATEGORY_SELECTION },
	{ "CombatantSelect", HOTKEY_CATEGORY_SELECTION },
	{ "HealthNav", HOTKEY_CATEGORY_SELECTION },
	{ "VeterancyNav", HOTKEY_CATEGORY_SELECTION },
	{ "NextObject", HOTKEY_CATEGORY_SELECTION },
	{ "PreviousObject", HOTKEY_CATEGORY_SELECTION },
	{ "HealthFilter", HOTKEY_CATEGORY_SELECTION },
	{ "VeterancyFilter", HOTKEY_CATEGORY_SELECTION },
};


}


HotkeyCategory Hotkey_Category_Of(std::string const & command)
{
	for (CategoryRule const & rule : Category_Rules) {
		bool const matches = rule.Exact ? command == rule.Text : Starts_With_No_Case(command, rule.Text);
		if (matches) {
			return(rule.Category);
		}
	}
	return(HOTKEY_CATEGORY_INTERFACE);
}


char const * Hotkey_Category_Name(HotkeyCategory category)
{
	switch (category) {
		case HOTKEY_CATEGORY_CAMERA:			return("Camera");
		case HOTKEY_CATEGORY_SELECTION:			return("Selection");
		case HOTKEY_CATEGORY_COMMANDS:			return("Commands");
		case HOTKEY_CATEGORY_PRODUCTION:		return("Production / sidebar");
		case HOTKEY_CATEGORY_CONTROL_GROUPS:	return("Control groups");
		case HOTKEY_CATEGORY_CHAT:				return("Chat");
		case HOTKEY_CATEGORY_DEBUG:				return("Debug");
		default:								return("Interface");
	}
}


int Hotkey_Find(std::vector<HotkeyEntry> const & entries, std::string const & command, int slot)
{
	for (size_t index = 0; index < entries.size(); index++) {
		if (entries[index].Command == command && entries[index].Slot == slot) {
			return((int)index);
		}
	}
	return(-1);
}


int Hotkey_Conflict(std::vector<HotkeyEntry> const & entries, std::string const & command, int slot, int key, HotkeyTrigger trigger)
{
	if (key == 0) {
		return(-1);
	}
	for (size_t index = 0; index < entries.size(); index++) {
		HotkeyEntry const & entry = entries[index];
		if (entry.Key == key && entry.Trigger == trigger && !(entry.Command == command && entry.Slot == slot)) {
			return((int)index);
		}
	}
	return(-1);
}


HotkeyAssignResult Hotkey_Assign(std::vector<HotkeyEntry> & entries, std::string const & command, int slot, int key, HotkeyTrigger trigger, bool swap)
{
	HotkeyAssignResult result;
	int const conflict = Hotkey_Conflict(entries, command, slot, key, trigger);
	if (conflict >= 0 && !swap) {
		return(result);
	}

	int const own = Hotkey_Find(entries, command, slot);
	int const old_key = (own >= 0) ? entries[own].Key : 0;
	HotkeyTrigger const old_trigger = (own >= 0) ? entries[own].Trigger : HOTKEY_PRESS;

	if (conflict >= 0) {
		result.Displaced = entries[conflict].Command;

		// The other binding takes over the slot's old key. When the slot had none, the other binding loses its key.
		if (old_key != 0) {
			entries[conflict].Key = old_key;
			entries[conflict].Trigger = old_trigger;
		} else {
			entries.erase(entries.begin() + conflict);
		}
	}

	// The slot is looked up again, because removing the other binding can move it.
	int const slot_index = Hotkey_Find(entries, command, slot);
	if (key == 0) {
		if (slot_index >= 0) {
			entries.erase(entries.begin() + slot_index);
		}
	} else if (slot_index >= 0) {
		entries[slot_index].Key = key;
		entries[slot_index].Trigger = trigger;
	} else {
		entries.push_back(HotkeyEntry{ command, key, slot, trigger });
	}

	result.Assigned = true;
	return(result);
}


void Hotkey_Clear(std::vector<HotkeyEntry> & entries, std::string const & command, int slot)
{
	int const index = Hotkey_Find(entries, command, slot);
	if (index >= 0) {
		entries.erase(entries.begin() + index);
	}
}


std::vector<std::string> Hotkey_Reset_Category(std::vector<HotkeyEntry> & entries, std::vector<HotkeyEntry> const & defaults, HotkeyCategory category)
{
	std::vector<std::string> removed;

	// Every command of the category loses its bindings; then the defaults that the category gives come back.
	std::set<std::string> members;
	for (HotkeyEntry const & entry : defaults) {
		if (Hotkey_Category_Of(entry.Command) == category) {
			members.insert(entry.Command);
		}
	}
	for (HotkeyEntry const & entry : entries) {
		if (Hotkey_Category_Of(entry.Command) == category) {
			members.insert(entry.Command);
		}
	}

	std::vector<HotkeyEntry> kept;
	for (HotkeyEntry const & entry : entries) {
		if (members.count(entry.Command) == 0) {
			kept.push_back(entry);
		}
	}

	for (HotkeyEntry const & entry : defaults) {
		if (Hotkey_Category_Of(entry.Command) != category) {
			continue;
		}

		// A binding outside the category that holds a restored key gives it up.
		for (size_t index = 0; index < kept.size();) {
			if (kept[index].Key == entry.Key && kept[index].Trigger == entry.Trigger) {
				removed.push_back(kept[index].Command);
				kept.erase(kept.begin() + index);
			} else {
				index++;
			}
		}
		kept.push_back(entry);
	}

	entries = kept;
	return(removed);
}


void Hotkey_Reset_All(std::vector<HotkeyEntry> & entries, std::vector<HotkeyEntry> const & defaults)
{
	entries = defaults;
}


bool Hotkey_Matches(std::string const & search, std::string const & command, std::string const & display_name)
{
	if (search.empty()) {
		return(true);
	}
	std::string const needle = Lower(search);
	return(Lower(command).find(needle) != std::string::npos || Lower(display_name).find(needle) != std::string::npos);
}


bool Hotkey_Bindings_Valid(std::vector<HotkeyEntry> const & entries)
{
	std::set<std::pair<int, int>> seen;
	for (HotkeyEntry const & entry : entries) {
		if (entry.Key == 0 || !seen.insert({ entry.Key, (int)entry.Trigger }).second) {
			return(false);
		}
	}
	return(true);
}


char const * Hotkey_Trigger_Prefix(HotkeyTrigger trigger)
{
	switch (trigger) {
		case HOTKEY_DOUBLE:	return("2x ");
		case HOTKEY_HOLD:	return("Hold ");
		case HOTKEY_HELD:	return("Held ");
		default:			return("");
	}
}


bool Hotkey_Is_Modifier_Only(int key)
{
	return((key & 0xFF) == 0 && (key & HOTKEY_MODIFIER_BITS) != 0);
}


bool Hotkey_Accepts_Modifier_Only(std::string const & command)
{
	static char const * const held_commands[] = { "AttackMove", "ForceFire", "ForceMove", "SelectModifier", "QueueMove", "GridBuildModifier" };
	for (char const * held : held_commands) {
		if (command == held) {
			return(true);
		}
	}
	return(false);
}


int Hotkey_Held_Key(std::vector<HotkeyEntry> const & entries, std::string const & command, int slot)
{
	for (HotkeyEntry const & entry : entries) {
		if (entry.Command == command && entry.Slot == slot && (entry.Trigger == HOTKEY_HELD || Hotkey_Is_Modifier_Only(entry.Key))) {
			return(entry.Key);
		}
	}
	return(0);
}


namespace
{

// The line with the name in the section, or nullptr when the section has none.
HotkeyFileSection const * Find_Section(std::vector<HotkeyFileSection> const & sections, char const * name)
{
	for (HotkeyFileSection const & section : sections) {
		if (section.Name == name) {
			return(&section);
		}
	}
	return(nullptr);
}


// The value of the named line, or nullptr when the section has none. The first line with the name wins.
std::string const * Find_Value(HotkeyFileSection const * section, std::string const & name)
{
	if (section == nullptr) {
		return(nullptr);
	}
	for (HotkeyFileLine const & line : section->Lines) {
		if (line.Name == name) {
			return(&line.Value);
		}
	}
	return(nullptr);
}


// Reads a whole non-negative decimal number, ignoring blanks around it, or returns false for anything else.
bool Parse_Int(std::string const & text, int & value)
{
	std::string_view const digits = Trim_Chars(text, TRIM_ISSPACE);
	if (digits.empty() || digits.front() == '-') {
		return(false);
	}
	std::optional<int> const number = Parse_Decimal_Int(digits);
	if (!number) {
		return(false);
	}
	value = *number;
	return(true);
}


// Reads a window in milliseconds from the file. A value outside the range, or no usable number, gives the default.
unsigned int Read_Timing(std::string const * text, unsigned int fallback, int minimum, int maximum)
{
	int value = 0;
	if (text == nullptr || !Parse_Int(*text, value) || value < minimum || value > maximum) {
		return(fallback);
	}
	return((unsigned int)value);
}


// Reads the bindings of one slot: the keys in the key section, with the triggers in the trigger section.
// A command named twice in the slot keeps its first line.
void Read_Slot(HotkeyFile & file, std::vector<HotkeyFileSection> const & sections, char const * key_section, char const * trigger_section, int slot)
{
	HotkeyFileSection const * keys = Find_Section(sections, key_section);
	HotkeyFileSection const * triggers = Find_Section(sections, trigger_section);
	if (keys == nullptr) {
		return;
	}

	for (HotkeyFileLine const & line : keys->Lines) {
		int key = 0;
		if (line.Name.empty() || !Parse_Int(line.Value, key) || key == 0) {
			continue;
		}

		HotkeyTrigger trigger = HOTKEY_PRESS;
		std::string const * name = Find_Value(triggers, line.Name);
		if (name != nullptr) {
			Hotkey_Trigger_From_Name(*name, trigger);
		}

		bool clashes = false;
		for (HotkeyEntry const & entry : file.Entries) {
			clashes = clashes || (entry.Key == key && entry.Trigger == trigger) || (entry.Command == line.Name && entry.Slot == slot);
		}
		if (clashes) {
			continue;
		}

		HotkeyEntry entry;
		entry.Command = line.Name;
		entry.Key = key;
		entry.Slot = slot;
		entry.Trigger = trigger;
		file.Entries.push_back(entry);
	}
}

}


HotkeyFile Hotkey_File_Read(std::vector<HotkeyFileSection> const & sections)
{
	HotkeyFile file;
	HotkeyFileSection const * defaults = Find_Section(sections, "Defaults");
	if (defaults != nullptr) {
		std::string const * version = Find_Value(defaults, "Version");
		int value = 0;
		if (version != nullptr && Parse_Int(*version, value)) {
			file.Version = value;
		}

		std::string const * scheme = Find_Value(defaults, "Scheme");
		if (scheme != nullptr) {
			Keyboard_Scheme_From_Name(*scheme, file.Scheme);
		}
		file.DoublePressMs = Read_Timing(Find_Value(defaults, "DoublePressMs"), HOTKEY_DOUBLE_PRESS_MS, HOTKEY_DOUBLE_PRESS_MIN_MS, HOTKEY_DOUBLE_PRESS_MAX_MS);
		file.HoldMs = Read_Timing(Find_Value(defaults, "HoldMs"), HOTKEY_HOLD_MS, HOTKEY_HOLD_MIN_MS, HOTKEY_HOLD_MAX_MS);
	}

	Read_Slot(file, sections, "Hotkey", "HotkeyTrigger", 0);
	Read_Slot(file, sections, "Hotkey2", "HotkeyTrigger2", 1);
	return(file);
}


std::string Hotkey_File_Problem(std::vector<HotkeyFileSection> const & sections, std::vector<std::string> const & commands)
{
	HotkeyFileSection const * const defaults = Find_Section(sections, "Defaults");
	if (std::string const * const version = Find_Value(defaults, "Version")) {
		int value = 0;
		if (!Parse_Int(*version, value) || value < 1) {
			return("Its version is not a number.");
		}
		if (value > KEYBOARD_DEFAULTS_VERSION) {
			return("A newer version of the game wrote it.");
		}
	}
	if (std::string const * const name = Find_Value(defaults, "Scheme")) {
		KeyboardScheme scheme;
		if (!Keyboard_Scheme_From_Name(*name, scheme)) {
			return("It names an unknown control scheme.");
		}
	}

	struct SlotSections {
		char const * Keys;
		char const * Triggers;
	};
	int lines = 0;
	bool known = false;
	for (SlotSections const & slot : { SlotSections{ "Hotkey", "HotkeyTrigger" }, SlotSections{ "Hotkey2", "HotkeyTrigger2" } }) {
		if (HotkeyFileSection const * const triggers = Find_Section(sections, slot.Triggers)) {
			for (HotkeyFileLine const & line : triggers->Lines) {
				HotkeyTrigger trigger;
				if (!Hotkey_Trigger_From_Name(line.Value, trigger)) {
					return("The trigger of " + line.Name + " is unknown.");
				}
			}
		}
		HotkeyFileSection const * const keys = Find_Section(sections, slot.Keys);
		if (keys == nullptr) {
			continue;
		}
		for (HotkeyFileLine const & line : keys->Lines) {
			int key = 0;
			if (line.Name.empty() || !Parse_Int(line.Value, key) || (key & ~HOTKEY_KEY_BITS) != 0) {
				return("The key of " + line.Name + " is not a key.");
			}
			known = known || std::find(commands.begin(), commands.end(), line.Name) != commands.end();
			// Yuri's Revenge writes 0 for a command without a key.
			lines += (key != 0) ? 1 : 0;
		}
	}
	if (lines == 0 || !known) {
		return("It holds no key bindings.");
	}
	if ((int)Hotkey_File_Read(sections).Entries.size() != lines) {
		return("Two commands in it share a key.");
	}
	return(std::string());
}


std::vector<HotkeyFileSection> Hotkey_File_Sections(std::vector<HotkeyEntry> const & entries, KeyboardScheme scheme, unsigned int double_press_ms, unsigned int hold_ms)
{
	HotkeyFileSection defaults;
	defaults.Name = "Defaults";
	defaults.Lines.push_back({ "Version", std::to_string(KEYBOARD_DEFAULTS_VERSION) });
	defaults.Lines.push_back({ "Scheme", Keyboard_Scheme_Name(scheme) });
	defaults.Lines.push_back({ "DoublePressMs", std::to_string(double_press_ms) });
	defaults.Lines.push_back({ "HoldMs", std::to_string(hold_ms) });

	HotkeyFileSection primary;
	primary.Name = "Hotkey";
	HotkeyFileSection primary_triggers;
	primary_triggers.Name = "HotkeyTrigger";
	HotkeyFileSection secondary;
	secondary.Name = "Hotkey2";
	HotkeyFileSection secondary_triggers;
	secondary_triggers.Name = "HotkeyTrigger2";

	for (HotkeyEntry const & entry : entries) {
		HotkeyFileSection & keys = (entry.Slot == 0) ? primary : secondary;
		HotkeyFileSection & triggers = (entry.Slot == 0) ? primary_triggers : secondary_triggers;
		keys.Lines.push_back({ entry.Command, std::to_string(entry.Key) });
		if (entry.Trigger != HOTKEY_PRESS) {
			triggers.Lines.push_back({ entry.Command, Hotkey_Trigger_Name(entry.Trigger) });
		}
	}

	return { defaults, primary, primary_triggers, secondary, secondary_triggers };
}
