/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "inicheck.h"
#include "strutil.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <set>
#include <sstream>
#include <utility>


namespace IniCheck
{

namespace {

// The rules lists that name object sections, and the type kind the catalog uses for each.
struct RegistryType {
	char const * List;
	char const * Kind;
};

RegistryType const RULES_REGISTRIES[] = {
	{"InfantryTypes", "InfantryType"},
	{"VehicleTypes", "UnitType"},
	{"AircraftTypes", "AircraftType"},
	{"BuildingTypes", "BuildingType"},
	{"Countries", "HouseType"},
	{"Sides", "Side"},
	{"SuperWeaponTypes", "SuperWeaponType"},
	{"TerrainTypes", "TerrainType"},
	{"SmudgeTypes", "SmudgeType"},
	{"OverlayTypes", "OverlayType"},
	{"Animations", "AnimType"},
	{"VoxelAnims", "VoxelAnimType"},
	{"Warheads", "WarheadType"},
	{"Particles", "ParticleType"},
	{"ParticleSystems", "ParticleSystemType"},
	{"Tiberiums", "Tiberium"},
};


// Keys whose value names another object section: the type kinds whose sections the engine reads
// the key from, and the kind it reads the named section as.
struct Reference {
	char const * Key;
	char const * From;
	char const * Kind;
};

char const TECHNO_KINDS[] = "AircraftType,BuildingType,InfantryType,UnitType";

Reference const RULES_REFERENCES[] = {
	{"Primary", TECHNO_KINDS, "WeaponType"},
	{"Secondary", TECHNO_KINDS, "WeaponType"},
	{"ElitePrimary", TECHNO_KINDS, "WeaponType"},
	{"EliteSecondary", TECHNO_KINDS, "WeaponType"},
	{"Weapon{1-18}", TECHNO_KINDS, "WeaponType"},
	{"EliteWeapon{1-18}", TECHNO_KINDS, "WeaponType"},
	{"Projectile", "WeaponType", "BulletType"},
	{"Warhead", "WeaponType", "WarheadType"},
};


// Does a key name or pattern such as "Weapon{1-18}" name this key?
bool Names_Key(char const * name, std::string_view key)
{
	KeyPattern pattern;
	if (KeyPattern::Parse(name, pattern)) {
		return(pattern.Matches(key));
	}
	return(key == name);
}


bool Is_Blank(char letter)
{
	return((unsigned char)letter <= 32);
}


// The bytes Is_Blank accepts: NUL, the control characters and space.
constexpr char BLANK_BYTES[] = "\0\1\2\3\4\5\6\7\10\11\12\13\14\15\16\17\20\21\22\23\24\25\26\27\30\31\32\33\34\35\36\37 ";
constexpr std::string_view BLANKS(BLANK_BYTES, sizeof(BLANK_BYTES) - 1);


// The engine reads a whole number with atoi unless the value starts with '$' or ends with 'h',
// which both read as hexadecimal. The result is empty when the value holds no number.
std::optional<int> Parse_Whole_Number(std::string const & value)
{
	if (value.empty()) {
		return(std::nullopt);
	}
	int number = 0;
	if (value[0] == '$') {
		if (std::sscanf(value.c_str(), "$%x", &number) != 1) {
			return(std::nullopt);
		}
		return(number);
	}
	if (std::tolower((unsigned char)value.back()) == 'h') {
		if (std::sscanf(value.c_str(), "%xh", &number) != 1) {
			return(std::nullopt);
		}
		return(number);
	}
	std::size_t index = 0;
	while (index < value.size() && std::isspace((unsigned char)value[index])) {
		index++;
	}
	if (index < value.size() && (value[index] == '+' || value[index] == '-')) {
		index++;
	}
	if (index >= value.size() || !std::isdigit((unsigned char)value[index])) {
		return(std::nullopt);
	}
	return(std::atoi(value.c_str()));
}


bool Integer_Fits(std::string const & value)
{
	return(Parse_Whole_Number(value).has_value());
}


// Matches INIClass::Read_Numbers: count comma separated numbers, anything after the last
// ignored.
template<typename Convert>
bool Numbers_Fit(std::string const & value, int count, Convert convert)
{
	char const * cursor = value.c_str();
	for (int index = 0; index < count; index++) {
		char * end = nullptr;
		convert(cursor, &end);
		if (end == cursor) {
			return(false);
		}
		cursor = end;
		if (index + 1 < count) {
			while (*cursor != '\0' && Is_Blank(*cursor)) {
				cursor++;
			}
			if (*cursor != ',') {
				return(false);
			}
			cursor++;
		}
	}
	return(true);
}


bool Whole_Numbers_Fit(std::string const & value, int count)
{
	return(Numbers_Fit(value, count, [](char const * cursor, char ** end) { return(std::strtol(cursor, end, 10)); }));
}


bool Real_Numbers_Fit(std::string const & value, int count)
{
	return(Numbers_Fit(value, count, [](char const * cursor, char ** end) { return(std::strtof(cursor, end)); }));
}


// Matches InfantryTypeClass::Read_Sequence_INI, which scans "%d,%d,%d,%s" and takes the facing
// only from the eight names below. No blank may precede a comma, and a missing or unknown facing
// leaves the facing unset without notice, which the checker still reports.
bool Sequence_Fits(std::string const & value)
{
	int frame = 0;
	int count = 0;
	int jump = 0;
	char facing[64] = {0};
	int const read = std::sscanf(value.c_str(), "%d,%d,%d,%63s", &frame, &count, &jump, facing);
	if (read < 3) {
		return(false);
	}
	if (read == 3) {
		return(true);
	}
	for (char const * name : {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}) {
		if (std::string_view(facing) == name) {
			return(true);
		}
	}
	return(false);
}


struct Entry {
	int Line;
	std::string Key;
	std::string Value;
};


struct Section {
	std::string Name;
	std::vector<Entry> Entries;
};


// Splits the text into sections and entries as INIClass::Load does, keeping each entry's line.
std::vector<Section> Parse(std::string_view text)
{
	std::vector<Section> sections;
	std::map<std::string, std::size_t> index;
	Section * current = nullptr;

	if (text.substr(0, 3) == "\xEF\xBB\xBF") {
		text.remove_prefix(3);
	}

	int line_number = 0;
	std::size_t start = 0;
	while (start <= text.size()) {
		std::size_t end = text.find('\n', start);
		if (end == std::string_view::npos) {
			end = text.size();
		}
		std::string_view line = text.substr(start, end - start);
		start = end + 1;
		line_number++;
		if (!line.empty() && line.back() == '\r') {
			line.remove_suffix(1);
		}

		std::string_view const lead = Trim_Chars(line, BLANKS);
		if (!lead.empty() && lead.front() == '[' && lead.find(']') != std::string_view::npos) {
			std::string const name(lead.substr(1, lead.find(']') - 1));
			auto found = index.find(name);
			if (found == index.end()) {
				found = index.emplace(name, sections.size()).first;
				sections.push_back(Section{name, {}});
			}
			current = &sections[found->second];
			continue;
		}
		if (current == nullptr) {
			continue;
		}

		std::size_t const comment = line.find(';');
		if (comment != std::string_view::npos) {
			line = line.substr(0, comment);
		}
		std::size_t const divider = line.find('=');
		if (divider == std::string_view::npos) {
			continue;
		}
		std::string_view const key = Trim_Chars(line.substr(0, divider), BLANKS);
		std::string_view const value = Trim_Chars(line.substr(divider + 1), BLANKS);
		if (key.empty() || value.empty()) {
			continue;
		}
		current->Entries.push_back(Entry{line_number, std::string(key), std::string(value)});
	}
	return(sections);
}


// The last value of a key in a section, or null when the section holds no such line.
std::string const * Last_Value(Section const & section, char const * key)
{
	std::string const * value = nullptr;
	for (Entry const & entry : section.Entries) {
		if (entry.Key == key) {
			value = &entry.Value;
		}
	}
	return(value);
}


char const * Kind_Name(ValueKind kind)
{
	switch (kind) {
		case ValueKind::BOOLEAN: return("yes or no");
		case ValueKind::INTEGER: return("a whole number");
		case ValueKind::FLOAT: return("a number");
		case ValueKind::POINT2: return("two whole numbers separated by a comma");
		case ValueKind::POINT3: return("three numbers separated by commas");
		case ValueKind::COLOR: return("three whole numbers separated by commas");
		case ValueKind::INTEGER_LIST: return("whole numbers separated by commas");
		case ValueKind::SEQUENCE: return("a frame, a count and a jump as whole numbers separated by commas, then optionally a facing of N, NE, E, SE, S, SW, W or NW");
		default: return("a value");
	}
}

}


/// <summary>
/// The value form named by a catalog value type, or OTHER when the checker cannot test it.
/// </summary>
ValueKind Kind_From_Name(std::string_view value_type)
{
	static std::pair<char const *, ValueKind> const NAMES[] = {
		{"boolean", ValueKind::BOOLEAN},
		{"integer", ValueKind::INTEGER},
		{"floating point", ValueKind::FLOAT},
		{"point (x,y)", ValueKind::POINT2},
		{"point (x,y,z)", ValueKind::POINT3},
		{"color (R,G,B)", ValueKind::COLOR},
		{"list of integers", ValueKind::INTEGER_LIST},
		{"infantry sequence", ValueKind::SEQUENCE},
	};
	for (auto const & name : NAMES) {
		if (value_type == name.first) {
			return(name.second);
		}
	}
	return(ValueKind::OTHER);
}


/// <summary>
/// Would the engine read this value as the given form instead of falling back to a default or
/// to zero? An OTHER value always fits.
/// </summary>
bool Value_Fits(ValueKind kind, std::string_view text)
{
	std::string const value(text);
	switch (kind) {
		case ValueKind::BOOLEAN:
			return(!value.empty() && std::string_view("YTN1F0").find((char)std::toupper((unsigned char)value[0])) != std::string_view::npos);

		case ValueKind::INTEGER:
			return(Integer_Fits(value));

		case ValueKind::FLOAT:
			return(Real_Numbers_Fit(value, 1));

		case ValueKind::POINT2:
			return(Whole_Numbers_Fit(value, 2));

		case ValueKind::POINT3:
			return(Real_Numbers_Fit(value, 3));

		case ValueKind::COLOR:
			return(Whole_Numbers_Fit(value, 3));

		case ValueKind::INTEGER_LIST:
			for (std::string const & part : Split_Parts(value, ',')) {
				if (!Integer_Fits(std::string(Trim_Chars(part, BLANKS)))) {
					return(false);
				}
			}
			return(true);

		case ValueKind::SEQUENCE:
			return(Sequence_Fits(value));

		default:
			return(true);
	}
}


/// <summary>
/// Reads a catalog written by the export script: one tab separated line per scope holding the
/// key, file, section, applies-to list and value type. A section of "*" is an object section;
/// one starting with "@" is a section the checker cannot place. Lines starting with '#' are
/// skipped.
/// </summary>
/// <returns>bool; Was every line well formed? On failure error names the first bad line.</returns>
bool Catalog::Load(std::istream & in, std::string & error)
{
	std::string line;
	int line_number = 0;
	while (std::getline(in, line)) {
		line_number++;
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		if (line.empty() || line[0] == '#') {
			continue;
		}
		std::vector<std::string> const fields = Split_Parts(line, '\t');
		if (fields.size() != 5 || fields[0].empty() || fields[2].empty()) {
			error = "line " + std::to_string(line_number) + " does not hold five tab separated fields";
			return(false);
		}
		KeyScope scope;
		scope.File = fields[1];
		scope.Section = fields[2] == "*" ? std::string() : fields[2];
		if (!fields[3].empty()) {
			scope.AppliesTo = Split_Parts(fields[3], ',');
		}
		scope.Kind = Kind_From_Name(fields[4]);
		Add(fields[0], std::move(scope));
	}
	return(true);
}


/// <summary>
/// Adds one scope for a key. A key holding a range such as "Weapon{1-18}" is kept as a pattern.
/// </summary>
void Catalog::Add(std::string const & key, KeyScope scope)
{
	if (!scope.Section.empty() && scope.Section[0] != '@') {
		Sections.insert(scope.File + "\n" + scope.Section);
	}
	KeyPattern pattern;
	if (key.find('{') != std::string::npos && KeyPattern::Parse(key, pattern)) {
		Patterns.emplace_back(std::move(pattern), std::move(scope));
		return;
	}
	Keys[key].push_back(std::move(scope));
}


/// <summary>
/// Does the engine read any key from this literal section of this file?
/// </summary>
bool Catalog::Has_Section(std::string const & file, std::string const & section) const
{
	return(Sections.contains(file + "\n" + section));
}


std::vector<KeyScope> const * Catalog::Find(std::string const & key) const
{
	auto const found = Keys.find(key);
	return(found != Keys.end() ? &found->second : nullptr);
}


/// <summary>
/// Every scope for this key: its exact entries, then the patterns it matches.
/// </summary>
std::vector<KeyScope const *> Catalog::Find_All(std::string const & key) const
{
	std::vector<KeyScope const *> scopes;
	if (auto const * exact = Find(key)) {
		for (KeyScope const & scope : *exact) {
			scopes.push_back(&scope);
		}
	}
	for (auto const & [pattern, scope] : Patterns) {
		if (pattern.Matches(key)) {
			scopes.push_back(&scope);
		}
	}
	return(scopes);
}


/// <summary>
/// Reads a pattern such as "Weapon{1-18}FLH" or "DockingOffset{0-}".
/// </summary>
/// <returns>bool; Does text hold exactly one well formed range?</returns>
bool KeyPattern::Parse(std::string const & text, KeyPattern & pattern)
{
	std::size_t const open = text.find('{');
	std::size_t const close = text.find('}', open);
	if (open == std::string::npos || close == std::string::npos || text.find('{', close) != std::string::npos) {
		return(false);
	}
	std::string const range = text.substr(open + 1, close - open - 1);
	pattern.Any = false;
	if (range == "*") {
		pattern.Any = true;
		pattern.Prefix = text.substr(0, open);
		pattern.Suffix = text.substr(close + 1);
		return(true);
	}
	std::size_t const dash = range.find('-');
	if (dash == std::string::npos || dash == 0) {
		return(false);
	}
	char * end = nullptr;
	pattern.Low = std::strtol(range.c_str(), &end, 10);
	if (end != range.c_str() + dash) {
		return(false);
	}
	pattern.Width = (dash > 1 && range[0] == '0') ? (int)dash : 0;
	pattern.High = -1;
	if (dash + 1 < range.size()) {
		pattern.High = std::strtol(range.c_str() + dash + 1, &end, 10);
		if (*end != '\0' || pattern.High < pattern.Low) {
			return(false);
		}
	}
	pattern.Prefix = text.substr(0, open);
	pattern.Suffix = text.substr(close + 1);
	return(true);
}


bool KeyPattern::Matches(std::string_view key) const
{
	if (key.size() <= Prefix.size() + Suffix.size() || !key.starts_with(Prefix) || !key.ends_with(Suffix)) {
		return(false);
	}
	std::string_view const digits = key.substr(Prefix.size(), key.size() - Prefix.size() - Suffix.size());
	if (Any) {
		return(digits.find('.') == std::string_view::npos);
	}
	if (digits.size() > 9) {
		return(false);
	}
	long number = 0;
	for (char const letter : digits) {
		if (!std::isdigit((unsigned char)letter)) {
			return(false);
		}
		number = number * 10 + (letter - '0');
	}

	// Only the spelling the engine prints counts, so "007" does not match a width of 2.
	char printed[16];
	std::snprintf(printed, sizeof(printed), "%0*ld", Width, number);
	return(digits == printed && number >= Low && (High < 0 || number <= High));
}


/// <summary>
/// The catalog spelling of a key that matches this one only when case is ignored, or an empty
/// string.
/// </summary>
std::string Catalog::Find_Other_Case(std::string const & key) const
{
	std::string const wanted = Lower(key);
	for (auto const & entry : Keys) {
		if (Lower(entry.first) == wanted) {
			return(entry.first);
		}
	}
	return(std::string());
}


using KindMap = std::map<std::string, std::set<std::string>>;


// The lists in a map file that name its own sections, and the kind the catalog uses for each.
RegistryType const MAP_REGISTRIES[] = {
	{"Houses", "@house"},
	{"TeamTypes", "TeamType"},
	{"TaskForces", "TaskForce"},
};


// Records the type kind of every section a list in these sections names.
template<std::size_t N>
static void Add_Listed_Kinds(std::vector<Section> const & sections, RegistryType const (&registries)[N], KindMap & kinds)
{
	for (Section const & section : sections) {
		for (RegistryType const & registry : registries) {
			if (section.Name == registry.List) {
				for (Entry const & entry : section.Entries) {
					kinds[entry.Value].insert(registry.Kind);
				}
			}
		}
	}
}


// A section a checked object section names, such as a weapon in Primary=, is checked as that
// kind too; repeat until no section gains a kind, so weapons lead on to their warheads.
static void Follow_References(std::vector<Section> const & sections, KindMap & kinds)
{
	bool added = true;
	while (added) {
		added = false;
		for (Section const & section : sections) {
			auto const kind = kinds.find(section.Name);
			if (kind == kinds.end()) {
				continue;
			}
			for (Entry const & entry : section.Entries) {
				for (Reference const & reference : RULES_REFERENCES) {
					bool from = false;
					for (std::string const & type : Split_Parts(reference.From, ',')) {
						from = from || kind->second.contains(type);
					}
					if (from && Names_Key(reference.Key, entry.Key) && !kinds[entry.Value].contains(reference.Kind)) {
						kinds[entry.Value].insert(reference.Kind);
						added = true;
					}
				}
			}
		}
	}
}


// TaskForceClass::Read_INI reads its members from the keys 0 to 5, each a count and a type name.
static bool Is_Task_Force_Slot(std::string const & key)
{
	return(key.size() == 1 && key[0] >= '0' && key[0] <= '5');
}


// BaseClass::Read_INI reads a house's base nodes from the keys "%03d" below the section's NodeCount.
static bool Is_Base_Node_Slot(Section const & section, std::string const & key)
{
	int count = 0;
	for (Entry const & entry : section.Entries) {
		if (entry.Key == "NodeCount") {
			count = std::atoi(entry.Value.c_str());
		}
	}
	std::optional<int> const index = Parse_Decimal_Int(key);
	if (!index || *index < 0 || *index >= count) {
		return(false);
	}
	char name[16];
	std::snprintf(name, sizeof(name), "%03d", *index);
	return(key == name);
}


/// <summary>
/// Checks INI sections against the catalog scopes for the files given. Sections named in a rules list such as
/// [VehicleTypes] are checked against the keys of that type kind, and literal sections such as
/// [General] against their own keys. A kind starting with @, such as a map's houses, matches
/// scopes with that section. Every other section is listed as unchecked. Findings come
/// in line order.
/// </summary>
static Report Check_Sections(Catalog const & catalog, std::vector<Section> const & sections, KindMap kinds, std::set<std::string> const & files, std::stop_token const & stop = {})
{
	std::set<std::string> lists;
	for (RegistryType const & registry : RULES_REGISTRIES) {
		lists.insert(registry.List);
	}
	for (RegistryType const & registry : MAP_REGISTRIES) {
		lists.insert(registry.List);
	}

	// Only the rules files hold the weapons, projectiles and warheads a type's keys name.
	if (files.contains("rules.ini")) {
		Follow_References(sections, kinds);
	}

	Report report;
	for (Section const & section : sections) {
		if (stop.stop_requested()) {
			break;
		}
		if (lists.contains(section.Name)) {
			continue;
		}
		auto const kind = kinds.find(section.Name);
		bool const is_object = kind != kinds.end();
		bool is_literal = false;
		for (std::string const & file : files) {
			is_literal = is_literal || catalog.Has_Section(file, section.Name);
		}
		if (!is_object && !is_literal) {
			report.UncheckedSections.push_back(section.Name);
			continue;
		}

		for (Entry const & entry : section.Entries) {
			if (is_object && kind->second.contains("TaskForce") && Is_Task_Force_Slot(entry.Key)) {
				continue;
			}
			if (is_object && kind->second.contains("@house") && Is_Base_Node_Slot(section, entry.Key)) {
				continue;
			}
			std::vector<KeyScope const *> matches;
			for (KeyScope const * scope : catalog.Find_All(entry.Key)) {
				if (!files.contains(scope->File)) {
					continue;
				}
				bool applies = is_literal && scope->Section == section.Name;
				if (!applies && is_object && !scope->Section.empty() && scope->Section[0] == '@' && kind->second.contains(scope->Section)) {
					applies = true;
				}
				if (!applies && is_object && (scope->Section.empty() || scope->Section == "@image")) {
					for (std::string const & type : scope->AppliesTo) {
						if (kind->second.contains(type)) {
							applies = true;
						}
					}
				}
				if (applies) {
					matches.push_back(scope);
				}
			}

			Finding finding;
			finding.Line = entry.Line;
			finding.Section = section.Name;
			if (is_object) {
				for (std::string const & type : kind->second) {
					finding.Kinds += (finding.Kinds.empty() ? "" : ",") + type;
				}
			}
			finding.Key = entry.Key;
			finding.Value = entry.Value;

			if (matches.empty()) {
				std::string const other = catalog.Find_Other_Case(entry.Key);
				if (!other.empty() && other != entry.Key) {
					finding.Type = FindingType::WRONG_CASE;
					finding.Detail = other;
				} else {
					finding.Type = FindingType::UNKNOWN_KEY;
				}
				report.Findings.push_back(finding);
				continue;
			}

			bool fits = false;
			for (KeyScope const * scope : matches) {
				if (Value_Fits(scope->Kind, entry.Value)) {
					fits = true;
				}
			}
			if (!fits) {
				finding.Type = FindingType::BAD_VALUE;
				finding.Detail = Kind_Name(matches.front()->Kind);
				report.Findings.push_back(finding);
			}
		}
	}

	std::stable_sort(report.Findings.begin(), report.Findings.end(), [](Finding const & a, Finding const & b) { return(a.Line < b.Line); });
	return(report);
}

Report Check_Rules(Catalog const & catalog, std::string_view text, std::string const & file, std::stop_token stop)
{
	std::vector<Section> const sections = Parse(text);
	KindMap kinds;
	Add_Listed_Kinds(sections, RULES_REGISTRIES, kinds);
	return(Check_Sections(catalog, sections, kinds, {file}, stop));
}


/// <summary>
/// Checks a file read over the rules, such as a mod's rules overlay, against the rules keys.
/// A type section is placed through the rules lists in the file or in the rules it is read over.
/// </summary>
Report Check_Rules_Overlay(Catalog const & catalog, std::string_view text, std::string_view rules, std::stop_token stop)
{
	std::vector<Section> const sections = Parse(text);
	KindMap kinds;
	Add_Listed_Kinds(Parse(rules), RULES_REGISTRIES, kinds);
	Add_Listed_Kinds(sections, RULES_REGISTRIES, kinds);
	return(Check_Sections(catalog, sections, kinds, {"rules.ini"}, stop));
}


/// <summary>
/// Checks a map file against the catalog: its own keys and its rule overrides. A type section is
/// placed through the rules lists in the map or in the rules file, and a house, team or task
/// force section through the map's own lists.
/// </summary>
Report Check_Map(Catalog const & catalog, std::string_view text, std::string_view rules, std::stop_token stop)
{
	std::vector<Section> const sections = Parse(text);
	KindMap kinds;
	Add_Listed_Kinds(Parse(rules), RULES_REGISTRIES, kinds);
	Add_Listed_Kinds(sections, RULES_REGISTRIES, kinds);
	Add_Listed_Kinds(sections, MAP_REGISTRIES, kinds);
	return(Check_Sections(catalog, sections, kinds, {"rules.ini", "map file", "ai.ini or map file"}, stop));
}


// The object kinds that read an art section, and whether they read one only when the rules
// section holds an Image=. Animation types read the section of their own name and have no
// Image= redirect.
struct ArtKind {
	char const * Kind;
	bool Needs_Image;
};

ArtKind const ART_KINDS[] = {
	{"InfantryType", false},
	{"UnitType", false},
	{"AircraftType", false},
	{"BuildingType", false},
	{"TerrainType", false},
	{"OverlayType", false},
	{"SmudgeType", false},
	{"VoxelAnimType", false},
	{"ParticleType", false},
	{"ParticleSystemType", false},
	{"AnimType", false},
	{"BulletType", true},
};


/// <summary>
/// Checks art.ini against the catalog, placing each section through the rules. An object type
/// reads the art section named by its Image= in the rules, or else the section of its own name;
/// an animation always reads its own name, and a projectile reads art only when it has an Image=.
/// A section that an infantry type's art section names with Sequence= is checked against the
/// sequence keys. A section nothing places is listed as unchecked.
/// </summary>
Report Check_Art(Catalog const & catalog, std::string_view text, std::string_view rules, std::stop_token stop)
{
	std::vector<Section> const rules_sections = Parse(rules);
	KindMap types;
	Add_Listed_Kinds(rules_sections, RULES_REGISTRIES, types);
	Follow_References(rules_sections, types);

	std::map<std::string, std::string> images;
	for (Section const & section : rules_sections) {
		for (Entry const & entry : section.Entries) {
			if (entry.Key == "Image" && !entry.Value.empty()) {
				images[section.Name] = entry.Value;
			}
		}
	}

	std::vector<Section> const art_sections = Parse(text);
	KindMap kinds;
	for (auto const & [name, type_kinds] : types) {
		auto const image = images.find(name);
		for (ArtKind const & art : ART_KINDS) {
			if (!type_kinds.contains(art.Kind) || (art.Needs_Image && image == images.end())) {
				continue;
			}
			bool const own_section = image == images.end() || std::string_view(art.Kind) == "AnimType";
			kinds[own_section ? name : image->second].insert(art.Kind);
		}
	}

	// An infantry type's art section names the section that holds its do-strings.
	for (Section const & section : art_sections) {
		auto const kind = kinds.find(section.Name);
		if (kind != kinds.end() && kind->second.contains("InfantryType")) {
			if (std::string const * sequence = Last_Value(section, "Sequence")) {
				kinds[*sequence].insert("@sequence");
			}
		}
	}
	return(Check_Sections(catalog, art_sections, kinds, {"art.ini"}, stop));
}


// Reads a whole number as INIClass::Get_Int does: '$' or a trailing 'h' marks hexadecimal, and
// anything else reads as atoi does. A value without a number reads as 0.
static int Read_Whole_Number(std::string const & value)
{
	return(Parse_Whole_Number(value).value_or(0));
}


// Places the sections IsometricTileTypeClass::Init reads from a theater control file. It reads
// TileSet0000, TileSet0001 and so on, and stops at the first section whose TilesInSet is missing
// or negative, so a later TileSet section is never read. A set's SetName= names a second section
// that holds the per-tile keys such as Tile01Anim=.
static void Add_Tile_Sets(std::vector<Section> const & sections, KindMap & kinds)
{
	std::map<std::string, Section const *> by_name;
	for (Section const & section : sections) {
		by_name[section.Name] = &section;
	}
	for (int set = 0; ; set++) {
		char name[32];
		std::snprintf(name, sizeof(name), "TileSet%04d", set);
		auto const found = by_name.find(name);
		if (found == by_name.end()) {
			break;
		}
		std::string const * tiles = Last_Value(*found->second, "TilesInSet");
		if (tiles == nullptr || Read_Whole_Number(*tiles) < 0) {
			break;
		}
		kinds[name].insert("@tile-set");
		if (std::string const * set_name = Last_Value(*found->second, "SetName")) {
			kinds[*set_name].insert("@tile-set-name");
		}
	}
}


/// <summary>
/// Checks a theater control file such as temperat.ini against the catalog: its [General]
/// section, each TileSet%04d section the engine reads, and the section each set's SetName=
/// names. A TileSet section the engine does not reach is listed as unchecked.
/// </summary>
Report Check_Theater(Catalog const & catalog, std::string_view text)
{
	std::vector<Section> const sections = Parse(text);
	KindMap kinds;
	Add_Tile_Sets(sections, kinds);
	return(Check_Sections(catalog, sections, kinds, {"theater control file"}));
}


/// <summary>
/// One line describing the finding, starting with its line number.
/// </summary>
std::string Format(Finding const & finding)
{
	std::ostringstream text;
	text << "line " << finding.Line << ": [" << finding.Section << "] " << finding.Key << "=" << finding.Value << ": ";
	switch (finding.Type) {
		case FindingType::UNKNOWN_KEY:
			text << "the engine does not read this key in this section";
			break;
		case FindingType::WRONG_CASE:
			text << "the engine does not read this key in this section; it reads " << finding.Detail << ", and key names are case sensitive";
			break;
		case FindingType::BAD_VALUE:
			text << "expected " << finding.Detail;
			break;
	}
	return(text.str());
}

}
