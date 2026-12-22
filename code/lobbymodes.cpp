/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "lobbymodes.h"

#include "diskfile.h"
#include "strutil.h"
#include "utf8.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <optional>


namespace
{

char const * const MAP_CODE_FOLDER = "INI\\Map Code\\";
char const * const GLOBAL_CODE = "INI\\Map Code\\GlobalCode.ini";

// The client's reading of a boolean: true, yes and 1, in any case. Anything else is false.
bool Text_Is_True(std::string_view text)
{
	return(Equals_No_Case(text, "true") || Equals_No_Case(text, "yes") || text == "1");
}


std::vector<std::string> List_Of(std::string const & text)
{
	return(Split_List(text, ',', TRIM_SPACE_TAB, true));
}


// A forced section's values: a number names a drop-down's item and anything else sets a check box.
std::vector<LobbyForcedType> Forced_From(LobbyIniClass const & ini, std::string_view section, std::vector<LobbyForcedType> forced = {})
{
	LobbyIniClass::SectionType const * found = ini.Find(section);
	if (found == nullptr) {
		return(forced);
	}
	for (LobbyIniClass::EntryType const & entry : found->Entries) {
		std::optional<int> const index = Parse_Decimal_Int(entry.Value);
		forced.push_back(LobbyForcedType{entry.Key, index.has_value() ? *index : (Text_Is_True(entry.Value) ? 1 : 0), index.has_value()});
	}
	return(forced);
}


std::vector<LobbyKeyValueType> Keys_From(LobbyIniClass const & ini, std::string_view section, std::vector<LobbyKeyValueType> keys = {})
{
	LobbyIniClass::SectionType const * found = ini.Find(section);
	if (found != nullptr) {
		for (LobbyIniClass::EntryType const & entry : found->Entries) {
			keys.push_back(LobbyKeyValueType{entry.Key, entry.Value});
		}
	}
	return(keys);
}


// Adds a key, or replaces the value of one already listed in its first place.
void Put_Key(std::vector<LobbyKeyValueType> & keys, LobbyKeyValueType const & key)
{
	for (LobbyKeyValueType & listed : keys) {
		if (Equals_No_Case(listed.Key, key.Key)) {
			listed.Value = key.Value;
			return;
		}
	}
	keys.push_back(key);
}


// The interface font draws Latin, Greek and Cyrillic. A label in another script, such as the Chinese ones Mental Omega's
// own client ships, would show as boxes, so the declaration's own English name stands in for it.
bool Is_Drawable(std::string_view text)
{
	return(std::none_of(text.begin(), text.end(), [](char ch) { return((unsigned char)ch >= 0xD6); }));
}


// A control's or an item's name read as words: chkShortGame gives Short Game, and INI\Game Options\OreStandard.ini
// gives Ore Standard.
std::string Readable_Name(std::string_view name)
{
	std::size_t const folder = name.find_last_of(R"(\/)");
	if (folder != std::string_view::npos) {
		name.remove_prefix(folder + 1);
	}
	if (name.size() > 3 && std::islower((unsigned char)name[0]) && std::isupper((unsigned char)name[3])
		&& (name.starts_with("chk") || name.starts_with("cmb") || name.starts_with("lbl"))) {
		name.remove_prefix(3);
	}
	std::size_t const dot = name.rfind('.');
	if (dot != std::string_view::npos && dot > 0 && name.size() - dot <= 4) {
		name = name.substr(0, dot);
	}
	std::string words;
	for (std::size_t index = 0; index < name.size(); index++) {
		if (index > 0 && std::isupper((unsigned char)name[index]) && std::islower((unsigned char)name[index - 1])) {
			words.push_back(' ');
		}
		words.push_back(name[index] == '_' ? ' ' : name[index]);
	}
	return(words);
}


// A map's name as the lobby shows it: without a leading player count, such as "(2) ", and with its blanks tidied.
std::string Clean_Map_Name(std::string_view text)
{
	text = Trim_Chars(text, TRIM_SPACE_TAB_EOL);
	if (!text.empty() && (text.front() == '(' || text.front() == '[')) {
		std::size_t const close = text.find(text.front() == '(' ? ')' : ']');
		if (close != std::string_view::npos && close > 1
			&& std::all_of(text.begin() + 1, text.begin() + close, [](char ch) { return(std::isdigit((unsigned char)ch) || ch == '-' || ch == ' '); })) {
			text = Trim_Chars(text.substr(close + 1), TRIM_SPACE_TAB_EOL);
		}
	}
	std::string name;
	for (char ch : text) {
		if (ch == ' ' && !name.empty() && name.back() == ' ') {
			continue;
		}
		name.push_back(ch);
	}
	return(name);
}


// What a map editor or a loader leaves in a map's Name when nobody named it.
bool Is_Placeholder_Map_Name(std::string_view name)
{
	for (char const * placeholder : {"No Name", "<none>", "none", "unnamed", "untitled"}) {
		if (Equals_No_Case(name, placeholder)) {
			return(true);
		}
	}
	return(false);
}


// A name written all in one case reads as shouting or as a file name, so its words start with capitals. A name with
// mixed case was written by a person and is left alone, unless force is set, as it is for a name made from a file name.
std::string Title_Case_If_Uniform(std::string name, bool force = false)
{
	bool lower = false;
	bool upper = false;
	for (char ch : name) {
		lower = lower || std::islower((unsigned char)ch);
		upper = upper || std::isupper((unsigned char)ch);
	}
	if ((!force && lower && upper) || (!force && !lower && name.size() <= 4)) {
		return(name);
	}
	bool word_start = true;
	for (char & ch : name) {
		unsigned char const byte = (unsigned char)ch;
		if (std::isalpha(byte)) {
			ch = (char)(word_start ? std::toupper(byte) : (upper && !lower ? std::tolower(byte) : byte));
			word_start = false;
		} else {
			word_start = !std::isdigit(byte) && ch != '\'';
		}
	}
	return(name);
}


std::string Label_Or(std::string const & text, std::string_view name)
{
	return(Is_Drawable(text) ? text : Readable_Name(name));
}


LobbyOptionType Check_Option(LobbyIniClass const & ini, std::string const & name)
{
	LobbyOptionType option;
	option.Kind = LobbyOptionKind::CHECK;
	option.Name = name;
	option.Label = Label_Or(ini.Get(name, "Text", ini.Get(name, "OptionName", name)), name);
	option.Tip = Is_Drawable(ini.Get(name, "ToolTip")) ? ini.Get(name, "ToolTip") : std::string();
	option.Shown = !ini.Has(name, "Visible") || Text_Is_True(ini.Get(name, "Visible"));
	option.Default = Text_Is_True(ini.Get(name, "Checked")) ? 1 : 0;
	option.LaunchKey = ini.Get(name, "SpawnIniOption");
	option.Reversed = Text_Is_True(ini.Get(name, "Reversed"));
	option.EnabledValue = ini.Get(name, "EnabledSpawnIniValue", option.EnabledValue);
	option.DisabledValue = ini.Get(name, "DisabledSpawnIniValue", option.DisabledValue);
	option.Overlay = ini.Get(name, "CustomIniPath");
	return(option);
}


LobbyWriteMode Write_Mode_Of(std::string const & text)
{
	if (text.empty() || Equals_No_Case(text, "Boolean")) {
		return(LobbyWriteMode::BOOLEAN);
	}
	if (Equals_No_Case(text, "Index")) {
		return(LobbyWriteMode::INDEX);
	}
	// The client writes the item's text for any mode it does not know.
	return(Equals_No_Case(text, "MapCode") ? LobbyWriteMode::MAPCODE : LobbyWriteMode::STRING);
}


LobbyOptionType List_Option(LobbyIniClass const & ini, std::string const & name)
{
	LobbyOptionType option;
	option.Kind = LobbyOptionKind::LIST;
	option.Name = name;
	option.Label = Label_Or(ini.Get(name, "OptionName", name), name);
	option.Tip = Is_Drawable(ini.Get(name, "ToolTip")) ? ini.Get(name, "ToolTip") : std::string();
	option.Shown = !ini.Has(name, "Visible") || Text_Is_True(ini.Get(name, "Visible"));
	option.LaunchKey = ini.Get(name, "SpawnIniOption");
	option.WriteMode = Write_Mode_Of(ini.Get(name, "DataWriteMode"));
	option.Items = List_Of(ini.Get(name, "Items"));
	option.Labels = Split_List(ini.Get(name, "ItemLabels"), ',', TRIM_SPACE_TAB, false);
	option.Labels.resize(option.Items.size());
	for (std::size_t index = 0; index < option.Items.size(); index++) {
		if (option.Labels[index].empty()) {
			option.Labels[index] = option.Items[index];
		}
		option.Labels[index] = Label_Or(option.Labels[index], option.Items[index]);
	}
	option.Default = std::clamp(Parse_Decimal_Int(ini.Get(name, "DefaultIndex")).value_or(0), 0, std::max(0, option.Value_Count() - 1));
	return(option);
}


LobbyModeType Mode_Of(LobbyIniClass const & ini, std::string const & name)
{
	bool const maps_has_section = ini.Find(name) != nullptr;
	LobbyModeType mode;
	mode.Name = name;
	mode.UIName = Is_Drawable(ini.Get(name, "UIName", name)) ? ini.Get(name, "UIName", name) : name;
	std::string const code = ini.Get(name, "MapCodeIniName", ini.Get(name, "MapCodeININame", name + ".ini"));
	mode.MapCode = MAP_CODE_FOLDER + code;
	mode.HasSection = maps_has_section;
	std::string const legacy = ini.Get(name, "CustomIniPath");
	if (!legacy.empty()) {
		mode.LegacyMapCode = std::string(Base_Name(legacy));
	}
	std::string const forced = ini.Get(name, "ForcedOptions");
	if (!forced.empty()) {
		mode.Forced = Forced_From(ini, forced);
	}
	mode.ForcedLaunch = Keys_From(ini, ini.Get(name, "ForcedSpawnIniOptions", name + "ForcedSpawnIniOptions"));
	mode.MultiplayerOnly = Text_Is_True(ini.Get(name, "MultiplayerOnly"));
	mode.HumanPlayersOnly = Text_Is_True(ini.Get(name, "HumanPlayersOnly"));
	std::optional<int> const difficulty = Parse_Decimal_Int(ini.Get(name, "CoopDifficultyLevel"));
	mode.CoopDifficulty = difficulty.has_value() ? std::clamp(*difficulty, 0, 2) : -1;
	mode.ForceNoTeams = Text_Is_True(ini.Get(name, "ForceNoTeams"));
	mode.ForceRandomStarts = Text_Is_True(ini.Get(name, "ForceRandomStartLocations"));
	return(mode);
}


std::vector<int> Numbers_Of(std::string const & text)
{
	std::vector<int> numbers;
	for (std::string const & item : List_Of(text)) {
		std::optional<int> const number = Parse_Decimal_Int(item);
		if (number.has_value()) {
			numbers.push_back(*number);
		}
	}
	return(numbers);
}


// The client's co-op map keys. The computer seats are EnemyHouse0, EnemyHouse1 and so on, each "country,colour,start",
// and the list ends at the first number a map does not have.
LobbyCoopMapType Coop_Of(LobbyIniClass const & ini, std::string const & path)
{
	LobbyCoopMapType coop;
	coop.Is = Text_Is_True(ini.Get(path, "IsCoopMission"));
	if (!coop.Is) {
		return(coop);
	}
	coop.MinPlayers = std::max(1, Parse_Decimal_Int(ini.Get(path, "MinPlayers")).value_or(1));
	coop.DisallowedSides = Numbers_Of(ini.Get(path, "DisallowedPlayerSides"));
	coop.DisallowedColors = Numbers_Of(ini.Get(path, "DisallowedPlayerColors"));
	auto const read_seats = [&](std::string const & key, std::vector<LobbyEnemyType> & seats) {
		for (int index = 0; ini.Has(path, key + std::to_string(index)); index++) {
			std::vector<int> const seat = Numbers_Of(ini.Get(path, key + std::to_string(index)));
			if (seat.size() >= 3) {
				seats.push_back(LobbyEnemyType{seat[0], seat[1], seat[2]});
			}
		}
	};
	read_seats("EnemyHouse", coop.Enemies);
	read_seats("AllyHouse", coop.Allies);
	return(coop);
}


LobbyMapType Map_Of(LobbyIniClass const & ini, std::string const & path)
{
	LobbyMapType map;
	map.Path = path;
	map.File = Lobby_Map_File(path);
	map.Description = ini.Get(path, "Description");
	map.Modes = List_Of(ini.Get(path, "GameModes"));
	for (std::string const & section : List_Of(ini.Get(path, "ForcedOptions"))) {
		map.Forced = Forced_From(ini, section, std::move(map.Forced));
	}
	for (std::string const & section : List_Of(ini.Get(path, "ForcedSpawnIniOptions"))) {
		map.ForcedLaunch = Keys_From(ini, section, std::move(map.ForcedLaunch));
	}
	// The client writes a map's own credits, unit count and bases after its forced keys, when the map sets them.
	for (char const * key : {"Credits", "UnitCount"}) {
		std::optional<int> const value = Parse_Decimal_Int(ini.Get(path, key));
		if (value.has_value() && *value >= 0) {
			map.ForcedLaunch.push_back(LobbyKeyValueType{key, std::to_string(*value)});
		}
	}
	std::string const bases = ini.Get(path, "Bases");
	if (!bases.empty()) {
		map.ForcedLaunch.push_back(LobbyKeyValueType{"Bases", bases});
	}
	map.Coop = Coop_Of(ini, path);
	return(map);
}


void Apply_Forced(std::vector<LobbyResolvedType> & resolved, std::vector<LobbyOptionType> const & options,
	std::vector<LobbyForcedType> const & forced, std::string const & by)
{
	for (LobbyForcedType const & entry : forced) {
		for (std::size_t index = 0; index < options.size(); index++) {
			LobbyOptionType const & option = options[index];
			// A number forces only a drop-down and true or false only a check box, as the client keeps them apart.
			if (!Equals_No_Case(option.Name, entry.Option) || entry.Index != (option.Kind == LobbyOptionKind::LIST)) {
				continue;
			}
			resolved[index].Value = std::clamp(entry.Value, 0, option.Value_Count() - 1);
			resolved[index].Forced = true;
			resolved[index].ForcedBy = by;
		}
	}
}


}


void LobbyIniClass::Parse(std::string_view text)
{
	Sections.clear();
	SectionType * current = nullptr;

	if (text.starts_with("\xEF\xBB\xBF")) {
		text.remove_prefix(3);
	}

	for (std::string_view line : Split_Views(text, '\n')) {
		// A client file written in the Windows code page (a Mental Omega description keeps its curly apostrophe as the
		// byte 0x92) is turned into UTF-8 line by line, so every byte from 0x80 to 0x9F shows as its character.
		std::string converted;
		if (!UTF8::Is_Valid(line)) {
			converted = UTF8::From_Windows_1252(line);
			line = converted;
		}
		std::size_t const comment = line.find(';');
		if (comment != std::string_view::npos) {
			line = line.substr(0, comment);
		}
		line = Trim_Chars(line, TRIM_SPACE_TAB_EOL);
		if (line.empty()) {
			continue;
		}

		if (line.front() == '[') {
			std::size_t const close = line.find(']');
			std::string const name = Trimmed(line.substr(1, close == std::string_view::npos ? std::string_view::npos : close - 1), TRIM_SPACE_TAB);
			auto const listed = std::find_if(Sections.begin(), Sections.end(),
				[&name](SectionType const & section) { return(Equals_No_Case(section.Name, name)); });
			if (listed != Sections.end()) {
				current = &*listed;
			} else {
				Sections.push_back(SectionType{name, {}});
				current = &Sections.back();
			}
			continue;
		}

		std::size_t const equals = line.find('=');
		if (current == nullptr || equals == std::string_view::npos) {
			continue;
		}
		std::string const key = Trimmed(line.substr(0, equals), TRIM_SPACE_TAB);
		if (key.empty()) {
			continue;
		}
		std::string const value = Trimmed(line.substr(equals + 1), TRIM_SPACE_TAB);

		auto const listed = std::find_if(current->Entries.begin(), current->Entries.end(),
			[&key](EntryType const & entry) { return(Equals_No_Case(entry.Key, key)); });
		if (listed != current->Entries.end()) {
			listed->Value = value;
		} else {
			current->Entries.push_back(EntryType{key, value});
		}
	}
}


bool LobbyIniClass::Load(std::string const & path)
{
	std::string text;
	std::string portable = path;
	std::replace(portable.begin(), portable.end(), '\\', '/');
	if (!Read_Disk_File(std::filesystem::path(portable), text)) {
		Sections.clear();
		return(false);
	}
	Parse(text);
	return(true);
}


LobbyIniClass::SectionType const * LobbyIniClass::Find(std::string_view section) const
{
	for (SectionType const & found : Sections) {
		if (Equals_No_Case(found.Name, section)) {
			return(&found);
		}
	}
	return(nullptr);
}


std::string LobbyIniClass::Get(std::string_view section, std::string_view key, std::string_view fallback) const
{
	SectionType const * found = Find(section);
	if (found != nullptr) {
		for (EntryType const & entry : found->Entries) {
			if (Equals_No_Case(entry.Key, key)) {
				return(entry.Value);
			}
		}
	}
	return(std::string(fallback));
}


bool LobbyIniClass::Has(std::string_view section, std::string_view key) const
{
	SectionType const * found = Find(section);
	return(found != nullptr && std::any_of(found->Entries.begin(), found->Entries.end(),
		[key](EntryType const & entry) { return(Equals_No_Case(entry.Key, key)); }));
}


int LobbyOptionType::Value_Count(void) const
{
	return(Kind == LobbyOptionKind::CHECK ? 2 : std::max(1, (int)Items.size()));
}


int LobbyChoiceType::Value_Of(std::string_view option, int fallback) const
{
	for (auto const & value : Values) {
		if (Equals_No_Case(value.first, option)) {
			return(value.second);
		}
	}
	return(fallback);
}


void LobbyChoiceType::Set(std::string const & option, int value)
{
	for (auto & listed : Values) {
		if (Equals_No_Case(listed.first, option)) {
			listed.second = value;
			return;
		}
	}
	Values.emplace_back(option, value);
}


std::string LobbyChoiceType::To_Text(void) const
{
	std::string text = Mode;
	for (auto const & value : Values) {
		text += "|" + value.first + "=" + std::to_string(value.second);
	}
	return(text);
}


LobbyChoiceType LobbyChoiceType::From_Text(std::string_view text)
{
	LobbyChoiceType choice;
	std::vector<std::string> const parts = Split_Parts(text, '|');
	if (parts.empty()) {
		return(choice);
	}
	choice.Mode = Trimmed(parts[0], TRIM_SPACE_TAB);
	for (std::size_t index = 1; index < parts.size(); index++) {
		std::size_t const equals = parts[index].find('=');
		if (equals == std::string::npos) {
			continue;
		}
		std::optional<int> const value = Parse_Decimal_Int(Trimmed(std::string_view(parts[index]).substr(equals + 1), TRIM_SPACE_TAB));
		std::string const name = Trimmed(std::string_view(parts[index]).substr(0, equals), TRIM_SPACE_TAB);
		if (value.has_value() && !name.empty()) {
			choice.Set(name, *value);
		}
	}
	return(choice);
}


bool LobbyDeclarationsClass::Read(LobbyIniClass const & maps, LobbyIniClass const & options, std::string_view lobby)
{
	Modes.clear();
	Options.clear();
	Maps.clear();

	LobbyIniClass::SectionType const * modes = maps.Find("GameModes");
	if (modes != nullptr) {
		for (LobbyIniClass::EntryType const & entry : modes->Entries) {
			if (!entry.Value.empty() && Find_Mode(entry.Value) < 0) {
				Modes.push_back(Mode_Of(maps, entry.Value));
			}
		}
	}

	for (std::string const & name : List_Of(options.Get(lobby, "CheckBoxes"))) {
		Options.push_back(Check_Option(options, name));
	}
	for (std::string const & name : List_Of(options.Get(lobby, "DropDowns"))) {
		Options.push_back(List_Option(options, name));
	}
	ForcedLaunch = Keys_From(options, "ForcedSpawnIniOptions");

	Selectors.clear();
	LobbyIniClass::SectionType const * selectors = options.Find("RandomSelectors");
	if (selectors != nullptr) {
		for (LobbyIniClass::EntryType const & entry : selectors->Entries) {
			LobbySelectorType selector{entry.Key, Numbers_Of(entry.Value)};
			if (!selector.Name.empty() && !selector.Sides.empty()) {
				Selectors.push_back(selector);
			}
		}
	}

	Colors.clear();
	LobbyIniClass::SectionType const * colors = options.Find("MPColors");
	if (colors != nullptr) {
		for (LobbyIniClass::EntryType const & entry : colors->Entries) {
			std::vector<int> const values = Numbers_Of(entry.Value);
			if (!entry.Key.empty() && Is_Drawable(entry.Key) && values.size() >= 3) {
				auto const byte = [](int value) { return static_cast<unsigned char>(std::clamp(value, 0, 255)); };
				Colors.push_back({entry.Key, byte(values[0]), byte(values[1]), byte(values[2]), values.size() > 3 ? values[3] : (int)Colors.size()});
			}
		}
	}

	LobbyIniClass::SectionType const * list = maps.Find("MultiMaps");
	if (list != nullptr) {
		for (LobbyIniClass::EntryType const & entry : list->Entries) {
			if (!entry.Value.empty() && maps.Find(entry.Value) != nullptr) {
				Maps.push_back(Map_Of(maps, entry.Value));
			}
		}
	}

	// A mode only a map names comes after the listed ones, in the order the maps first name it.
	for (LobbyMapType const & map : Maps) {
		for (std::string const & name : map.Modes) {
			if (Find_Mode(name) < 0) {
				Modes.push_back(Mode_Of(maps, name));
			}
		}
	}

	return(!Modes.empty());
}


void LobbyDeclarationsClass::Check_Map_Codes(std::function<bool(std::string const & path)> const & exists, bool legacy_paths)
{
	for (LobbyModeType & mode : Modes) {
		mode.Problem.clear();
		if (mode.MapCode.empty() || exists(mode.MapCode)) {
			continue;
		}
		std::string const legacy = MAP_CODE_FOLDER + mode.LegacyMapCode;
		if (legacy_paths && !mode.LegacyMapCode.empty() && exists(legacy)) {
			mode.MapCode = legacy;
			mode.FellBack = true;
			continue;
		}
		mode.Problem = "Its map code file " + mode.MapCode + " is not in the mod.";
	}
}


void LobbyDeclarationsClass::Check_Map_Files(std::function<bool(std::string const & file)> const & exists)
{
	for (LobbyMapType & map : Maps) {
		map.Missing = !exists(map.File);
	}
	for (LobbyModeType & mode : Modes) {
		bool const custom = std::any_of(CustomMapModes.begin(), CustomMapModes.end(), [&mode](std::string const & listed) { return(Equals_No_Case(listed, mode.Name)); });
		auto const names_mode = [&mode](LobbyMapType const & map) {
			return(std::any_of(map.Modes.begin(), map.Modes.end(), [&mode](std::string const & listed) { return(Equals_No_Case(listed, mode.Name)); }));
		};
		bool const named = std::any_of(Maps.begin(), Maps.end(), names_mode);
		bool const offered = std::any_of(Maps.begin(), Maps.end(), [&](LobbyMapType const & map) { return(!map.Missing && names_mode(map)); });
		if (mode.Problem.empty() && !custom && named && !offered) {
			mode.Problem = "None of its maps are in the mod.";
		}
	}
}


std::vector<std::string> LobbyDeclarationsClass::Availability_Lines(bool hidden) const
{
	std::vector<std::string> lines;
	for (LobbyModeType const & mode : Modes) {
		if (!mode.Problem.empty()) {
			lines.push_back("The game mode " + mode.Name + " is " + (hidden ? "hidden" : "disabled") + ": " + mode.Problem);
		}
	}
	for (LobbyMapType const & map : Maps) {
		if (map.Missing) {
			lines.push_back("The map " + map.File + " is hidden: the mod has no such file.");
		}
	}
	return(lines);
}


void LobbyDeclarationsClass::Drop_Unplayable_Modes(void)
{
	Modes.erase(std::remove_if(Modes.begin(), Modes.end(), [](LobbyModeType const & mode) { return(!mode.Problem.empty()); }), Modes.end());
}


void LobbyDeclarationsClass::Drop_Duplicate_Modes(void)
{
	auto const named_by_a_map = [this](LobbyModeType const & mode) {
		return(std::any_of(Maps.begin(), Maps.end(), [&mode](LobbyMapType const & map) {
			return(std::any_of(map.Modes.begin(), map.Modes.end(), [&mode](std::string const & listed) { return(Equals_No_Case(listed, mode.Name)); }));
		}) || std::any_of(CustomMapModes.begin(), CustomMapModes.end(), [&mode](std::string const & listed) { return(Equals_No_Case(listed, mode.Name)); }));
	};
	std::vector<LobbyModeType> kept;
	for (LobbyModeType const & mode : Modes) {
		bool const orphan = !mode.HasSection && !named_by_a_map(mode);
		bool const twin = std::any_of(Modes.begin(), Modes.end(), [&](LobbyModeType const & other) {
			return(&other != &mode && Equals_No_Case(other.UIName, mode.UIName) && named_by_a_map(other));
		});
		if (!(orphan && twin)) {
			kept.push_back(mode);
		}
	}
	Modes = std::move(kept);
}


bool LobbyDeclarationsClass::Mode_Is_Playable(int mode) const
{
	return(mode >= 0 && mode < (int)Modes.size() && Modes[mode].Problem.empty());
}


int LobbyDeclarationsClass::Playable_Mode(int wanted) const
{
	if (Mode_Is_Playable(wanted)) {
		return(wanted);
	}
	for (int index = 0; index < (int)Modes.size(); index++) {
		if (Mode_Is_Playable(index)) {
			return(index);
		}
	}
	return(-1);
}


int LobbyDeclarationsClass::Find_Mode(std::string_view name) const
{
	for (std::size_t index = 0; index < Modes.size(); index++) {
		if (Equals_No_Case(Modes[index].Name, name)) {
			return((int)index);
		}
	}
	return(-1);
}


bool LobbyLayoutType::Side_Allowed(int side) const
{
	if (side < 0) {
		return(DisallowedSides.empty());
	}
	return(std::find(DisallowedSides.begin(), DisallowedSides.end(), side) == DisallowedSides.end());
}


bool LobbyLayoutType::Color_Allowed(int color) const
{
	return(std::find(DisallowedColors.begin(), DisallowedColors.end(), color) == DisallowedColors.end());
}


std::vector<LobbyEnemyType> LobbyLayoutType::Computers(void) const
{
	std::vector<LobbyEnemyType> seats = Allies;
	seats.insert(seats.end(), Enemies.begin(), Enemies.end());
	return(seats);
}


bool LobbyLayoutType::Start_Reserved(int start) const
{
	std::vector<LobbyEnemyType> const seats = Computers();
	return(std::any_of(seats.begin(), seats.end(), [start](LobbyEnemyType const & seat) { return(seat.Start == start); }));
}


std::string LobbyLayoutType::People_Problem(int people) const
{
	if (people >= MinPeople) {
		return(std::string());
	}
	return("This map needs " + std::to_string(MinPeople) + " people. Computer players cannot take their place.");
}


std::string LobbyLayoutType::Describe(void) const
{
	std::string text = Coop ? "co-op" : "open";
	text += " difficulty " + std::to_string(Difficulty) + " allied " + (EnemiesAllied ? "1" : "0");
	text += MinPeople > 1 ? " people " + std::to_string(MinPeople) : "";
	text += NoTeams ? " noteams" : "";
	text += RandomStarts ? " randomstarts" : "";
	text += HumansOnly ? " humansonly" : "";
	for (LobbyEnemyType const & ally : Allies) {
		text += " ally " + std::to_string(ally.Side) + "/" + std::to_string(ally.Color) + "/" + std::to_string(ally.Start);
	}
	for (LobbyEnemyType const & enemy : Enemies) {
		text += " enemy " + std::to_string(enemy.Side) + "/" + std::to_string(enemy.Color) + "/" + std::to_string(enemy.Start);
	}
	text += " barred sides " + std::to_string(DisallowedSides.size()) + " colors " + std::to_string(DisallowedColors.size());
	return(text);
}


LobbyLayoutType LobbyDeclarationsClass::Layout(int mode, std::string_view file) const
{
	LobbyLayoutType layout;
	if (mode < 0 || mode >= (int)Modes.size()) {
		return(layout);
	}
	LobbyModeType const & chosen = Modes[mode];
	layout.NoTeams = chosen.ForceNoTeams;
	layout.RandomStarts = chosen.ForceRandomStarts;
	layout.HumansOnly = chosen.HumanPlayersOnly;
	layout.EnemiesAllied = CoopEnemiesAllied;

	int const map = Find_Map(file);
	if (map < 0 || !Maps[map].Coop.Is || !Map_In_Mode(file, mode)) {
		return(layout);
	}
	LobbyCoopMapType const & coop = Maps[map].Coop;
	layout.Coop = true;
	layout.MinPeople = CoopMinPlayers ? coop.MinPlayers : 1;
	layout.Enemies = coop.Enemies;
	layout.Allies = coop.Allies;
	layout.DisallowedSides = coop.DisallowedSides;
	layout.DisallowedColors = coop.DisallowedColors;
	layout.Difficulty = chosen.CoopDifficulty;
	return(layout);
}


int LobbyDeclarationsClass::Find_Option(std::string_view name) const
{
	for (std::size_t index = 0; index < Options.size(); index++) {
		if (Equals_No_Case(Options[index].Name, name)) {
			return((int)index);
		}
	}
	return(-1);
}


int LobbyDeclarationsClass::Find_Map(std::string_view file) const
{
	std::string const wanted = Lower(Base_Name(file));
	for (std::size_t index = 0; index < Maps.size(); index++) {
		if (Maps[index].File == wanted) {
			return((int)index);
		}
	}
	return(-1);
}


bool LobbyDeclarationsClass::Map_In_Mode(std::string_view file, int mode) const
{
	if (mode < 0 || mode >= (int)Modes.size()) {
		return(false);
	}
	std::string const & name = Modes[mode].Name;
	auto const named = [&name](std::string const & listed) { return(Equals_No_Case(listed, name)); };

	int const map = Find_Map(file);
	if (map < 0) {
		return(std::any_of(CustomMapModes.begin(), CustomMapModes.end(), named));
	}
	return(std::any_of(Maps[map].Modes.begin(), Maps[map].Modes.end(), named));
}


unsigned int LobbyDeclarationsClass::Signature(void) const
{
	// 32-bit FNV-1a over the declared names.
	unsigned int hash = 2166136261u;
	auto const add = [&hash](std::string_view text) {
		for (char ch : text) {
			hash = (hash ^ (unsigned char)std::tolower((unsigned char)ch)) * 16777619u;
		}
		hash = (hash ^ '|') * 16777619u;
	};
	for (LobbyModeType const & mode : Modes) {
		add(mode.Name);
	}
	for (LobbyOptionType const & option : Options) {
		add(option.Name);
		add(std::to_string(option.Value_Count()));
	}
	return(hash);
}


std::string LobbyDeclarationsClass::Choice_Digits(LobbyChoiceType const & choice) const
{
	static char const DIGITS[] = "0123456789abcdefghijklmnopqrstuvwxyz";
	std::string digits;
	for (LobbyOptionType const & option : Options) {
		int const value = choice.Value_Of(option.Name, -1);
		digits.push_back(value >= 0 && value < 36 ? DIGITS[value] : '.');
	}
	return(digits);
}


bool LobbyDeclarationsClass::Choice_From_Digits(std::string_view mode, std::string_view digits, LobbyChoiceType & choice) const
{
	int const found = Find_Mode(mode);
	if (found < 0 || digits.size() != Options.size()) {
		return(false);
	}
	choice = LobbyChoiceType();
	choice.Mode = Modes[found].Name;
	for (std::size_t index = 0; index < Options.size(); index++) {
		char const ch = (char)std::tolower((unsigned char)digits[index]);
		int const value = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'z' ? ch - 'a' + 10 : -1;
		if (value >= 0) {
			choice.Set(Options[index].Name, value);
		}
	}
	return(true);
}


namespace
{

std::string Signature_Text(unsigned int signature)
{
	char text[16];
	std::snprintf(text, sizeof(text), "%08x", signature);
	return(text);
}


char const BASE36[] = "0123456789abcdefghijklmnopqrstuvwxyz";
constexpr std::size_t TOKEN_LENGTH = 5;


// Four base 36 characters from the option's name, so a room can send the option by name in few bytes.
std::string Option_Code(std::string_view name)
{
	unsigned int hash = 2166136261u;
	for (char ch : name) {
		hash = (hash ^ (unsigned char)std::tolower((unsigned char)ch)) * 16777619u;
	}
	hash %= 36u * 36u * 36u * 36u;
	std::string code(4, '0');
	for (int index = 3; index >= 0; index--) {
		code[index] = BASE36[hash % 36u];
		hash /= 36u;
	}
	return(code);
}

}


std::string LobbyDeclarationsClass::Declared_Text(void) const
{
	return(Signature_Text(Signature()) + "." + std::to_string(Modes.size()) + "." + std::to_string(Options.size()));
}


std::string LobbyDeclarationsClass::Choice_Tokens(LobbyChoiceType const & choice) const
{
	std::string tokens;
	for (LobbyOptionType const & option : Options) {
		int const value = choice.Value_Of(option.Name, option.Default);
		if (value >= 0 && value < 36) {
			tokens += Option_Code(option.Name);
			tokens.push_back(BASE36[value]);
		}
	}
	return(tokens);
}


std::string LobbyDeclarationsClass::Choice_From_Tokens(std::string_view mode, std::string_view tokens, LobbyChoiceType & choice) const
{
	choice = LobbyChoiceType();
	int const found = Find_Mode(mode);
	if (found < 0) {
		return("The host's game mode '" + std::string(mode) + "' is missing from your mod files.");
	}
	if (tokens.size() % TOKEN_LENGTH != 0) {
		return("The host's game options could not be read.");
	}
	choice.Mode = Modes[found].Name;
	for (std::size_t at = 0; at < tokens.size(); at += TOKEN_LENGTH) {
		std::string_view const code = tokens.substr(at, 4);
		char const ch = (char)std::tolower((unsigned char)tokens[at + 4]);
		int const value = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'z' ? ch - 'a' + 10 : -1;
		auto const option = std::find_if(Options.begin(), Options.end(), [code](LobbyOptionType const & each) { return(Option_Code(each.Name) == code); });
		if (option == Options.end()) {
			return("The host's option with code '" + std::string(code) + "' is missing from your mod files.");
		}
		if (value < 0 || value >= option->Value_Count()) {
			return("The host's option '" + option->Name + "' has a value your mod files do not allow.");
		}
		choice.Set(option->Name, value);
	}
	// An option this machine declares that the host does not changes the game when it writes a key or applies a file.
	for (LobbyOptionType const & option : Options) {
		std::string const code = Option_Code(option.Name);
		bool sent = false;
		for (std::size_t at = 0; at < tokens.size(); at += TOKEN_LENGTH) {
			sent = sent || tokens.substr(at, 4) == code;
		}
		if (!sent && (!option.LaunchKey.empty() || !option.Overlay.empty())) {
			return("Your mod files have the option '" + option.Name + "', which the host's do not.");
		}
	}
	return(std::string());
}


std::string LobbyDeclarationsClass::Network_Text(LobbyChoiceType const & choice) const
{
	return("LN" + Declared_Text() + "|" + Choice_Tokens(choice) + "|" + choice.Mode);
}


LobbyDeclarationsClass::NetworkReadType LobbyDeclarationsClass::Network_Read(std::string_view text, LobbyChoiceType & choice, std::string * problem) const
{
	choice = LobbyChoiceType();
	std::size_t const first = text.find('|');
	std::size_t const second = first == std::string_view::npos ? first : text.find('|', first + 1);
	if (text.empty() || text.front() != 'L' || second == std::string_view::npos) {
		return(NetworkReadType::MALFORMED);
	}
	std::string_view const mode = text.substr(second + 1);
	std::string_view const body = text.substr(first + 1, second - first - 1);

	if (text.size() > 1 && text[1] == 'N') {
		// By name: the mode and each option the host set, read against these declarations.
		std::string const why = Choice_From_Tokens(mode, body, choice);
		if (!why.empty()) {
			if (problem != nullptr) {
				*problem = why;
			}
			return(Find_Mode(mode) < 0 ? NetworkReadType::UNKNOWN_MODE : NetworkReadType::DIFFERENT);
		}
	} else {
		// The earlier form: the signature must match, and the options are read by position.
		if (first != 9) {
			return(NetworkReadType::MALFORMED);
		}
		if (text.substr(1, 8) != Signature_Text(Signature())) {
			return(NetworkReadType::SIGNATURE);
		}
		if (Find_Mode(mode) < 0) {
			return(NetworkReadType::UNKNOWN_MODE);
		}
		if (!Choice_From_Digits(mode, body, choice)) {
			return(NetworkReadType::MALFORMED);
		}
	}
	return(Mode_Is_Playable(Find_Mode(mode)) ? NetworkReadType::OK : NetworkReadType::UNPLAYABLE);
}


std::string Lobby_Map_Name(std::string_view declared, std::string_view own, std::string_view file, bool tidy)
{
	for (std::string_view text : {declared, own}) {
		std::string name = Clean_Map_Name(text);
		if (!name.empty() && Is_Drawable(name) && !(tidy && Is_Placeholder_Map_Name(name))) {
			return(tidy ? Title_Case_If_Uniform(name) : name);
		}
	}
	std::string const words = Readable_Name(Base_Name(file));
	return(tidy ? Title_Case_If_Uniform(Clean_Map_Name(words), true) : words);
}


std::vector<LobbyResolvedType> LobbyDeclarationsClass::Resolve(LobbyChoiceType const & choice, std::string_view file) const
{
	std::vector<LobbyResolvedType> resolved(Options.size());
	for (std::size_t index = 0; index < Options.size(); index++) {
		LobbyOptionType const & option = Options[index];
		resolved[index].Value = std::clamp(choice.Value_Of(option.Name, option.Default), 0, option.Value_Count() - 1);
	}

	int const mode = Find_Mode(choice.Mode);
	if (mode >= 0) {
		Apply_Forced(resolved, Options, Modes[mode].Forced, Modes[mode].UIName);
	}
	int const map = Find_Map(file);
	if (map >= 0) {
		Apply_Forced(resolved, Options, Maps[map].Forced, std::string());
	}
	return(resolved);
}


std::vector<LobbyKeyValueType> LobbyDeclarationsClass::Launch_Keys(LobbyChoiceType const & choice, std::string_view file) const
{
	std::vector<LobbyResolvedType> const resolved = Resolve(choice, file);
	std::vector<LobbyKeyValueType> keys;

	for (std::size_t index = 0; index < Options.size(); index++) {
		LobbyOptionType const & option = Options[index];
		int const value = resolved[index].Value;
		if (option.LaunchKey.empty()) {
			continue;
		}
		if (option.Kind == LobbyOptionKind::CHECK) {
			Put_Key(keys, LobbyKeyValueType{option.LaunchKey, ((value != 0) != option.Reversed) ? option.EnabledValue : option.DisabledValue});
			continue;
		}
		switch (option.WriteMode) {
			case LobbyWriteMode::BOOLEAN:
				Put_Key(keys, LobbyKeyValueType{option.LaunchKey, value > 0 ? "True" : "False"});
				break;
			case LobbyWriteMode::INDEX:
				Put_Key(keys, LobbyKeyValueType{option.LaunchKey, std::to_string(value)});
				break;
			case LobbyWriteMode::STRING:
				if (value < (int)option.Items.size()) {
					Put_Key(keys, LobbyKeyValueType{option.LaunchKey, option.Items[value]});
				}
				break;
			case LobbyWriteMode::MAPCODE:
				break;
		}
	}

	for (LobbyKeyValueType const & key : ForcedLaunch) {
		Put_Key(keys, key);
	}
	int const mode = Find_Mode(choice.Mode);
	if (mode >= 0) {
		for (LobbyKeyValueType const & key : Modes[mode].ForcedLaunch) {
			Put_Key(keys, key);
		}
	}
	int const map = Find_Map(file);
	if (map >= 0) {
		for (LobbyKeyValueType const & key : Maps[map].ForcedLaunch) {
			Put_Key(keys, key);
		}
	}
	return(keys);
}


std::vector<std::string> LobbyDeclarationsClass::Overlays(LobbyChoiceType const & choice, std::string_view file, bool with_global) const
{
	std::vector<std::string> overlays;
	int const mode = Find_Mode(choice.Mode);
	if (mode >= 0) {
		overlays.push_back(Modes[mode].MapCode);
	}
	if (with_global) {
		overlays.push_back(GLOBAL_CODE);
	}

	std::vector<LobbyResolvedType> const resolved = Resolve(choice, file);
	for (std::size_t index = 0; index < Options.size(); index++) {
		LobbyOptionType const & option = Options[index];
		int const value = resolved[index].Value;
		if (option.Kind == LobbyOptionKind::CHECK && !option.Overlay.empty() && (value != 0) != option.Reversed) {
			overlays.push_back(option.Overlay);
		} else if (option.Kind == LobbyOptionKind::LIST && option.WriteMode == LobbyWriteMode::MAPCODE && value < (int)option.Items.size()) {
			overlays.push_back(option.Items[value]);
		}
	}
	return(overlays);
}


std::string Lobby_Map_File(std::string_view path)
{
	return(Lower(Base_Name(path)) + ".map");
}


std::vector<std::string> Lobby_Map_Folders(LobbyIniClass const & maps)
{
	std::vector<std::string> folders;
	LobbyIniClass::SectionType const * const list = maps.Find("MultiMaps");
	if (list == nullptr) {
		return(folders);
	}
	for (LobbyIniClass::EntryType const & entry : list->Entries) {
		std::string folder = entry.Value;
		std::replace(folder.begin(), folder.end(), '\\', '/');
		std::size_t const slash = folder.rfind('/');
		if (slash == std::string::npos) {
			continue;
		}
		folder.resize(slash + 1);
		if (folder.front() == '/' || folder.find(':') != std::string::npos || folder.find("..") != std::string::npos) {
			continue;
		}
		if (std::none_of(folders.begin(), folders.end(), [&folder](std::string const & known) { return(Equals_No_Case(known, folder)); })) {
			folders.push_back(folder);
		}
	}
	return(folders);
}
