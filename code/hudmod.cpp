/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "hudmod.h"

#include "dbgprint.h"
#include "gamedirs.h"
#include "hudsettings.h"
#include "ini.h"
#include "mods.h"
#include "nametable.h"
#include "rawfile.h"
#include "strutil.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <vector>


namespace
{

constexpr char const * BASE_FILE = "hud.ini";
constexpr int MAX_SECTIONS = 160;
constexpr int MAX_KEYS = 64;
constexpr int MAX_FILE_BYTES = 64 * 1024;
constexpr int MAX_LOGGED = 100;
constexpr int OFFSET_LIMIT = 4096;
constexpr int LAYER_LIMIT = 200;
constexpr int MAX_REPAIRS = 64;

constexpr NameEntry Edge_Names[] = {
	{ "start", int(HudEdge::START) },
	{ "center", int(HudEdge::CENTER) },
	{ "end", int(HudEdge::END) },
};

constexpr NameEntry Length_Names[] = {
	{ "fixed", int(HudLength::FIXED) },
	{ "match", int(HudLength::MATCH) },
	{ "to", int(HudLength::TO) },
	{ "map", int(HudLength::MAP) },
};

constexpr NameEntry Tip_Names[] = {
	{ "none", int(HudTip::NONE) },
	{ "left-of-panel", int(HudTip::LEFT_OF_PANEL) },
	{ "above-element", int(HudTip::ABOVE_ELEMENT) },
	{ "above-hover-text", int(HudTip::ABOVE_HOVER_TEXT) },
	{ "under-pointer", int(HudTip::UNDER_POINTER) },
};

constexpr char const * Color_Keys[HUD_COLOR_COUNT] = {
	"Fill", "Well", "WellLine", "Flash",
	"Side0Border", "Side0Shade", "Side1Border", "Side1Shade", "Side2Border", "Side2Shade",
};


template<class Element>
auto & Style_Rule(Element & element, bool modern)
{
	return(modern ? element.Modern : element.Classic);
}


template<class Rule>
auto & Axis_Rule(Rule & rule, bool vertical)
{
	return(vertical ? rule.Y : rule.X);
}


std::optional<HudElementId> Find_Element(std::string_view name)
{
	for (HudElementType const & element : Hud_Builtin_Elements()) {
		if (Equals_No_Case(element.Name, name)) {
			return(element.Id);
		}
	}
	return(std::nullopt);
}


// The built-in table says the layout places the element in the style, so that its rules are the ones a file may change
// and an element may be anchored to.
bool Layout_Places(HudElementId id, bool modern)
{
	HudElementType const & element = Hud_Builtin_Elements()[id];
	return((modern ? element.Modern : element.Classic).Place == HudPlace::LAYOUT);
}


// What the files read so far have made of the table.
struct HudModData
{
	std::vector<HudElementType> Elements;
	HudElementSettings Defaults[HUD_ELEMENT_COUNT];
	bool HasDefaults[HUD_ELEMENT_COUNT] = {};
	bool Changed[HUD_ELEMENT_COUNT][2][2] = {};	// By style (Modern, Classic) and axis (X, Y): a file changed the rule.
	std::optional<RGBClass> Colors[HUD_COLOR_COUNT];
	bool Used = false;
};

HudModData Data;


// Reads one file's INI text into the data, logging each thing it cannot use as an INI check finding.
class HudModFileClass
{
	public:
		HudModFileClass(HudModData & data, INIClass const & ini, char const * source) :
			Data(data),
			Ini(ini),
			Source(source)
		{
		}

		int Apply(void);

	private:
		void Finding(std::string_view section, std::string_view key, std::string_view value, char const * text);
		void Apply_Colors(char const * section);
		void Apply_Element(HudElementId id, char const * section);
		void Apply_Style(HudElementId id, bool modern, char const * section);
		void Apply_Axis_Key(HudElementId id, bool modern, bool vertical, std::string_view sub, std::string_view value, char const * section, char const * key);
		bool Read_Int(char const * section, char const * key, std::string_view value, int low, int high, int & result);
		void Check_Axes(void);
		bool Find_Cycle(bool modern, bool vertical, std::vector<HudElementId> & cycle) const;
		void Restore_Axis(HudElementId id, bool modern, bool vertical);
		void Break_Cycles(void);

		HudModData & Data;
		INIClass const & Ini;
		char const * Source;
		int Findings = 0;
};


void HudModFileClass::Finding(std::string_view section, std::string_view key, std::string_view value, char const * text)
{
	if (Findings++ >= MAX_LOGGED) {
		return;
	}
	if (key.empty()) {
		DebugString("INI check: %s: [%.*s]: %s\n", Source, int(section.size()), section.data(), text);
	} else {
		DebugString("INI check: %s: [%.*s] %.*s=%.*s: %s\n", Source, int(section.size()), section.data(), int(key.size()), key.data(),
			int(value.size()), value.data(), text);
	}
}


bool HudModFileClass::Read_Int(char const * section, char const * key, std::string_view value, int low, int high, int & result)
{
	std::optional<int> const number = Parse_Decimal_Int(value);
	if (!number) {
		Finding(section, key, value, "expected a whole number");
		return(false);
	}
	if (*number < low || *number > high) {
		std::string const text = "expected a number from " + std::to_string(low) + " to " + std::to_string(high);
		Finding(section, key, value, text.c_str());
		return(false);
	}
	result = *number;
	return(true);
}


void HudModFileClass::Apply_Colors(char const * section)
{
	int const count = std::min(Ini.Entry_Count(section), MAX_KEYS);
	for (int index = 0; index < count; index++) {
		std::string const key = Ini.Get_Entry(section, index);
		std::string const value = Trimmed(Ini.Get_String(section, key.c_str()), TRIM_SPACE_TAB);
		int found = -1;
		for (int color = 0; color < HUD_COLOR_COUNT; color++) {
			if (Equals_No_Case(key, Color_Keys[color])) {
				found = color;
			}
		}
		if (found < 0) {
			Finding(section, key, value, "the engine does not read this key in this section");
			continue;
		}
		std::vector<std::string> const parts = Split_Parts(value, ',');
		int channel[3] = {};
		bool good = parts.size() == 3;
		for (size_t part = 0; good && part < 3; part++) {
			good = Read_Int(section, key.c_str(), Trimmed(parts[part], TRIM_SPACE_TAB), 0, 255, channel[part]);
		}
		if (!good) {
			if (parts.size() != 3) {
				Finding(section, key, value, "expected three numbers from 0 to 255, red, green and blue");
			}
			continue;
		}
		Data.Colors[found] = RGBClass((unsigned char)channel[0], (unsigned char)channel[1], (unsigned char)channel[2]);
		Data.Used = true;
	}
}


void HudModFileClass::Apply_Element(HudElementId id, char const * section)
{
	std::span<Setting<HudElementSettings> const> const rows = Hud_Setting_Rows(id);
	int const count = std::min(Ini.Entry_Count(section), MAX_KEYS);
	for (int index = 0; index < count; index++) {
		std::string const key = Ini.Get_Entry(section, index);
		std::string const value = Trimmed(Ini.Get_String(section, key.c_str()), TRIM_SPACE_TAB);
		if (Equals_No_Case(key, "Layer")) {
			int layer = 0;
			if (Read_Int(section, key.c_str(), value, 0, LAYER_LIMIT, layer)) {
				Data.Elements[id].Layer = layer;
			}
			continue;
		}

		Setting<HudElementSettings> const * row = nullptr;
		if (Starts_With_No_Case(key, "Default")) {
			for (Setting<HudElementSettings> const & candidate : rows) {
				if (Equals_No_Case(std::string_view(key).substr(7), candidate.Key)) {
					row = &candidate;
				}
			}
		}
		if (row == nullptr) {
			Finding(section, key, value, "the engine does not read this key in this section, or the element does not take this setting");
			continue;
		}
		int number = 0;
		if (row->Flag != nullptr) {
			char const letter = value.empty() ? '?' : char(std::tolower((unsigned char)value[0]));
			if (letter != 'y' && letter != 'n' && letter != 't' && letter != 'f' && letter != '1' && letter != '0') {
				Finding(section, key, value, "expected yes or no");
				continue;
			}
			number = (letter == 'y' || letter == 't' || letter == '1') ? 1 : 0;
		} else if (!Read_Int(section, key.c_str(), value, row->Min, row->Max, number)) {
			continue;
		}
		Setting_Set(*row, Data.Defaults[id], number);
		Data.HasDefaults[id] = true;
		Data.Used = true;
	}
}


void HudModFileClass::Apply_Axis_Key(HudElementId id, bool modern, bool vertical, std::string_view sub, std::string_view value, char const * section, char const * key)
{
	if (!Layout_Places(id, modern)) {
		Finding(section, key, value, "the layout does not place this element in this style");
		return;
	}
	HudAxisRule & axis = Axis_Rule(Style_Rule(Data.Elements[id], modern), vertical);
	bool changed = true;
	int number = 0;
	if (Equals_No_Case(sub, "Target") || Equals_No_Case(sub, "SizeTarget")) {
		std::optional<HudElementId> target = Equals_No_Case(value, "screen") ? std::optional<HudElementId>(HUD_SCREEN) : Find_Element(value);
		if (!target) {
			Finding(section, key, value, "expected screen or an element name");
		} else if (*target != HUD_SCREEN && !Layout_Places(*target, modern)) {
			Finding(section, key, value, "the layout does not place that element in this style, so nothing can be anchored to it");
		} else {
			(Equals_No_Case(sub, "Target") ? axis.Target : axis.SizeTarget) = *target;
		}
	} else if (Equals_No_Case(sub, "TargetEdge") || Equals_No_Case(sub, "Edge") || Equals_No_Case(sub, "SizeEdge")) {
		std::string const text(value);
		int const edge = Enum_From_Name(Edge_Names, text.c_str(), -1);
		if (edge < 0) {
			Finding(section, key, value, "expected start, center or end");
		} else if (Equals_No_Case(sub, "TargetEdge")) {
			axis.TargetEdge = HudEdge(edge);
		} else if (Equals_No_Case(sub, "Edge")) {
			axis.Edge = HudEdge(edge);
		} else {
			axis.SizeEdge = HudEdge(edge);
		}
	} else if (Equals_No_Case(sub, "Offset")) {
		if (Read_Int(section, key, value, -OFFSET_LIMIT, OFFSET_LIMIT, number)) {
			axis.Offset = number;
		}
	} else if (Equals_No_Case(sub, "Length")) {
		std::string const text(value);
		int const length = Enum_From_Name(Length_Names, text.c_str(), -1);
		if (length < 0) {
			Finding(section, key, value, "expected fixed, match, to or map");
		} else {
			axis.Length = HudLength(length);
			axis.Measure = HudMeasure::NONE;
		}
	} else if (Equals_No_Case(sub, "Min") || Equals_No_Case(sub, "Max")) {
		if (Read_Int(section, key, value, 0, OFFSET_LIMIT, number)) {
			(Equals_No_Case(sub, "Min") ? axis.Min : axis.Max) = number;
		}
	} else if (Equals_No_Case(sub, "Size")) {
		if (axis.Length == HudLength::MEASURED) {
			Finding(section, key, value, "this length is measured from what the element shows; give Length first");
		} else if (Read_Int(section, key, value, -OFFSET_LIMIT, OFFSET_LIMIT, number)) {
			axis.Size = number;
		}
	} else {
		Finding(section, key, value, "the engine does not read this key in this section");
		changed = false;
	}
	if (changed) {
		Data.Changed[id][modern ? 0 : 1][vertical ? 1 : 0] = true;
		Data.Used = true;
	}
}


void HudModFileClass::Apply_Style(HudElementId id, bool modern, char const * section)
{
	HudElementType & element = Data.Elements[id];
	HudPlacementRule & rule = Style_Rule(element, modern);
	HudPlacementRule const & builtin = Style_Rule(Hud_Builtin_Elements()[id], modern);
	// The Length key goes first, since a measured length takes no Size until it is changed.
	for (int pass = 0; pass < 2; pass++) {
		int const count = std::min(Ini.Entry_Count(section), MAX_KEYS);
		for (int index = 0; index < count; index++) {
			std::string const key = Ini.Get_Entry(section, index);
			std::string const value = Trimmed(Ini.Get_String(section, key.c_str()), TRIM_SPACE_TAB);
			bool const length_key = key.size() > 2 && key[1] == '.' && Equals_No_Case(std::string_view(key).substr(2), "Length");
			if (length_key != (pass == 0)) {
				continue;
			}
			bool const axis_key = key.size() > 2 && key[1] == '.' && (key[0] == 'X' || key[0] == 'x' || key[0] == 'Y' || key[0] == 'y');
			if (axis_key) {
				Apply_Axis_Key(id, modern, key[0] == 'Y' || key[0] == 'y', std::string_view(key).substr(2), value, section, key.c_str());
			} else if (Equals_No_Case(key, "Absent")) {
				char const letter = value.empty() ? '?' : char(std::tolower((unsigned char)value[0]));
				if (letter != 'y' && letter != 'n' && letter != 't' && letter != 'f' && letter != '1' && letter != '0') {
					Finding(section, key, value, "expected yes or no");
				} else if (letter == 'n' || letter == 'f' || letter == '0') {
					rule.Place = builtin.Place;
					Data.Used = true;
				} else if ((id == HUD_COMMAND_BAR || id == HUD_CREDITS) && !modern) {
					// The game draws the classic strip and credits itself when their documents are not up, so they would stay.
					Finding(section, key, value, id == HUD_CREDITS ? "the classic credits cannot be removed" : "the classic command strip cannot be removed");
				} else if (Hud_Kind(id, modern) != HudKind::DOCUMENT || builtin.Place != HudPlace::LAYOUT) {
					Finding(section, key, value, "only an element drawn as a document and placed by the layout can be removed");
				} else {
					rule.Place = HudPlace::ABSENT;
					Data.Used = true;
				}
			} else if (Equals_No_Case(key, "Tip")) {
				int const tip = Enum_From_Name(Tip_Names, value.c_str(), -1);
				if (tip < 0) {
					Finding(section, key, value, "expected none, left-of-panel, above-element, above-hover-text or under-pointer");
				} else {
					rule.Tip = HudTip(tip);
					Data.Used = true;
				}
			} else {
				Finding(section, key, value, "the engine does not read this key in this section");
			}
		}
	}
}


int HudModFileClass::Apply(void)
{
	int const count = Ini.Section_Count();
	for (int index = 0; index < count; index++) {
		if (index == MAX_SECTIONS) {
			Finding("", "", "", "too many sections; the rest are ignored");
			break;
		}
		char const * section = Ini.Section_Name(index);
		std::string_view const name(section);
		if (Equals_No_Case(name, "Colors")) {
			Apply_Colors(section);
			continue;
		}

		size_t const dot = name.find('.');
		std::optional<HudElementId> const id = Find_Element(name.substr(0, dot));
		std::string_view const style = (dot == std::string_view::npos) ? std::string_view() : name.substr(dot + 1);
		if (!id || (dot != std::string_view::npos && !Equals_No_Case(style, "Modern") && !Equals_No_Case(style, "Classic"))) {
			Finding(name, "", "", "the engine does not read this section");
		} else if (dot == std::string_view::npos) {
			Apply_Element(*id, section);
		} else {
			Apply_Style(*id, Equals_No_Case(style, "Modern"), section);
		}
	}
	Check_Axes();
	Break_Cycles();
	if (Findings != 0 || Data.Used) {
		DebugString("INI check: %s: %d findings, 0 sections not checked.\n", Source, Findings);
	}
	return(Findings);
}


void HudModFileClass::Restore_Axis(HudElementId id, bool modern, bool vertical)
{
	HudElementType const & builtin = Hud_Builtin_Elements()[id];
	HudPlacementRule const & from = modern ? builtin.Modern : builtin.Classic;
	Axis_Rule(Style_Rule(Data.Elements[id], modern), vertical) = vertical ? from.Y : from.X;
	Data.Changed[id][modern ? 0 : 1][vertical ? 1 : 0] = false;
}


// A match to the screen has no length to match, so the changed rule goes back to the built-in one.
void HudModFileClass::Check_Axes(void)
{
	for (HudElementType & element : Data.Elements) {
		for (int style = 0; style < 2; style++) {
			bool const modern = (style == 0);
			for (int axis = 0; axis < 2; axis++) {
				HudAxisRule const & rule = Axis_Rule(Style_Rule(element, modern), axis != 0);
				if (Data.Changed[element.Id][style][axis] && rule.Length == HudLength::MATCH && rule.SizeTarget == HUD_SCREEN) {
					Finding(std::string(element.Name) + (modern ? ".Modern" : ".Classic"), axis ? "Y.Length" : "X.Length", "match",
						"a length cannot match the screen; the built-in rule stays");
					Restore_Axis(element.Id, modern, axis != 0);
				}
			}
		}
	}
}


// Looks for a loop in what each element's start and length are worked out from along one axis. Gives the elements of
// the first loop found.
bool HudModFileClass::Find_Cycle(bool modern, bool vertical, std::vector<HudElementId> & cycle) const
{
	enum { UNSEEN, OPEN, DONE };
	std::vector<int> state(HUD_ELEMENT_COUNT, UNSEEN);
	std::vector<HudElementId> path;

	auto visit = [&](auto & self, HudElementId id) -> bool {
		state[id] = OPEN;
		path.push_back(id);
		HudElementType const & element = Data.Elements[id];
		HudAxisRule const & rule = Axis_Rule(Style_Rule(element, modern), vertical);
		HudElementId const needs[2] = { rule.Target, (rule.Length == HudLength::MATCH || rule.Length == HudLength::TO || rule.Length == HudLength::MAP) ? rule.SizeTarget : HUD_SCREEN };
		for (HudElementId next : needs) {
			if (next == HUD_SCREEN) {
				continue;
			}
			if (state[next] == OPEN) {
				cycle.assign(std::find(path.begin(), path.end(), next), path.end());
				return(true);
			}
			if (state[next] == UNSEEN && self(self, next)) {
				return(true);
			}
		}
		path.pop_back();
		state[id] = DONE;
		return(false);
	};

	for (int id = 0; id < HUD_ELEMENT_COUNT; id++) {
		if (state[id] == UNSEEN && visit(visit, HudElementId(id))) {
			return(true);
		}
	}
	return(false);
}


// Puts back the built-in anchors of the elements in each loop, until none is left.
void HudModFileClass::Break_Cycles(void)
{
	for (int style = 0; style < 2; style++) {
		for (int axis = 0; axis < 2; axis++) {
			std::vector<HudElementId> cycle;
			for (int repair = 0; repair < MAX_REPAIRS && Find_Cycle(style == 0, axis != 0, cycle); repair++) {
				bool restored = false;
				for (HudElementId id : cycle) {
					if (Data.Changed[id][style][axis]) {
						Finding(std::string(Data.Elements[id].Name) + (style == 0 ? ".Modern" : ".Classic"), axis ? "Y.Target" : "X.Target", "",
							"the anchors form a loop; the built-in rule stays");
						Restore_Axis(id, style == 0, axis != 0);
						restored = true;
					}
				}
				if (!restored) {
					break;
				}
			}
		}
	}
}


void Reset_Data(void)
{
	std::span<HudElementType const> const builtin = Hud_Builtin_Elements();
	Data = HudModData();
	Data.Elements.assign(builtin.begin(), builtin.end());
	for (HudElementSettings & defaults : Data.Defaults) {
		defaults = HudElementSettings{0, 0, 100, 100, true};
	}
}

}


static void Read_File(std::string const & path, bool required)
{
	RawFileClass file(path.c_str());
	if (!file.Is_Available()) {
		if (required) {
			DebugString("[Mods] HUD layout %s not found.\n", path.c_str());
		}
		return;
	}
	if (file.Size() > MAX_FILE_BYTES) {
		DebugString("INI check: %s: larger than %d bytes, not read.\n", path.c_str(), MAX_FILE_BYTES);
		return;
	}
	INIClass ini;
	ini.Load(file, false);
	DebugString("[Mods] HUD layout: read %s.\n", path.c_str());
	HudModFileClass(Data, ini, path.c_str()).Apply();
}


void Hud_Mod_Load(void)
{
	Reset_Data();
	Read_File(Data_Directory() + BASE_FILE, false);
	for (ModClass const & mod : Active_Mods()) {
		if (!mod.HudFile.empty()) {
			Read_File(mod.HudFile, true);
		}
	}
}


std::span<HudElementType const> Hud_Mod_Elements(void)
{
	return(Data.Used ? std::span<HudElementType const>(Data.Elements) : std::span<HudElementType const>());
}


std::optional<HudElementSettings> Hud_Mod_Defaults(HudElementId id)
{
	if (Data.HasDefaults[id]) {
		return(Data.Defaults[id]);
	}
	return(std::nullopt);
}


std::optional<RGBClass> Hud_Mod_Color(HudColorKey key)
{
	if (Data.Used && Hud_Framework_On()) {
		return(Data.Colors[key]);
	}
	return(std::nullopt);
}
