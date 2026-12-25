/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A mod's game modes, game options and map list, declared in the CnCNet client's own files (docs/LOBBY_MODES.md).

#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class INIClass;


// INI text as the client reads it: sections and entries in file order, with empty values kept, since an
// overlay's empty value removes a map object. A repeated section adds to the first, and a repeated key replaces
// the value in its first place.
class LobbyIniClass
{
	public:
		struct EntryType
		{
			std::string Key;
			std::string Value;
		};

		struct SectionType
		{
			std::string Name;
			std::vector<EntryType> Entries;
		};

		void Parse(std::string_view text);

		// False, leaving the sections empty, when the file cannot be read.
		bool Load(std::string const & path);

		// Section and key names match without regard to case.
		SectionType const * Find(std::string_view section) const;
		std::string Get(std::string_view section, std::string_view key, std::string_view fallback = {}) const;
		bool Has(std::string_view section, std::string_view key) const;

		std::vector<SectionType> Sections;
};


struct LobbyKeyValueType
{
	std::string Key;
	std::string Value;
};


// A control a mode or a map sets and locks. A number is a drop-down's item; true or false is a check box.
struct LobbyForcedType
{
	std::string Option;
	int Value = 0;
	bool Index = false;
};


enum class LobbyOptionKind
{
	CHECK,
	LIST,
};


// What a drop-down writes for its chosen item. MAPCODE writes no launch key; the chosen item is an overlay file.
enum class LobbyWriteMode
{
	BOOLEAN,
	INDEX,
	STRING,
	MAPCODE,
};


struct LobbyOptionType
{
	LobbyOptionKind Kind = LobbyOptionKind::CHECK;
	std::string Name;
	std::string Label;
	std::string Tip;
	bool Shown = true;
	// A check box's 0 or 1, or a drop-down's item.
	int Default = 0;
	std::string LaunchKey;

	bool Reversed = false;
	std::string EnabledValue = "True";
	std::string DisabledValue = "False";
	std::string Overlay;

	// A drop-down's values, and the text shown for each.
	std::vector<std::string> Items;
	std::vector<std::string> Labels;
	LobbyWriteMode WriteMode = LobbyWriteMode::BOOLEAN;

	int Value_Count(void) const;
};


// What one of the game's own modes asks of the teams. A mod's modes leave it FREE and use ForceNoTeams instead.
enum class LobbyTeamRule
{
	FREE,
	// Free For All: nobody has a team, and nobody can ally during the match.
	NONE,
	// Team Alliance: every player has a team, and the alliances stay as they are.
	REQUIRED,
};


struct LobbyModeType
{
	std::string Name;
	std::string UIName;
	// What the mode is, in a sentence, for its tip; empty for a mod's mode.
	std::string Tip;
	LobbyTeamRule Teams = LobbyTeamRule::FREE;
	// The players start with a base whatever the Bases switch says.
	bool ForceBases = false;
	// The rules overlay, as a path from the declaration folder.
	std::string MapCode;
	// The file name an older client's CustomIniPath gives the mode's overlay, which the same folder holds; empty when
	// the section has none.
	std::string LegacyMapCode;
	// True when the mode's section is in the map list's file, as opposed to a mode only a map names.
	bool HasSection = false;
	std::vector<LobbyForcedType> Forced;
	std::vector<LobbyKeyValueType> ForcedLaunch;
	bool MultiplayerOnly = false;
	bool HumanPlayersOnly = false;
	// A co-op or challenge mode's computer difficulty as a handicap (0 the hardest, 2 the easiest); -1 when not set.
	int CoopDifficulty = -1;
	// The mode takes the team and start choices away from the players.
	bool ForceNoTeams = false;
	bool ForceRandomStarts = false;
	// Why the mode cannot be played, in words; empty when it can. A mode whose map code file the mod lacks is shown
	// but cannot be picked.
	std::string Problem;
	// True when the mode's own map code file is missing and the file its section's CustomIniPath names stands in.
	bool FellBack = false;
};


// A computer seat a co-op or challenge map fixes: the country and colour as the client numbers them, and the map's start
// waypoint, counted from 0.
struct LobbyEnemyType
{
	int Side = -1;
	int Color = -1;
	int Start = -1;
};


// What a co-op or challenge map fixes about the seats: IsCoopMission, MinPlayers, DisallowedPlayerSides,
// DisallowedPlayerColors and the EnemyHouse<n> and AllyHouse<n> entries.
struct LobbyCoopMapType
{
	bool Is = false;
	// How many people the map is made for at least; 1 when it does not say.
	int MinPlayers = 1;
	std::vector<int> DisallowedSides;
	std::vector<int> DisallowedColors;
	std::vector<LobbyEnemyType> Enemies;
	// Computer seats on the people's team.
	std::vector<LobbyEnemyType> Allies;
};


// The seats a mode and a map settle together for the lobby rows (docs/LOBBY_MODES.md, "Co-op and challenge seats").
struct LobbyLayoutType
{
	// The map is a co-op or challenge map in this mode: the people share a team and the computer seats are the map's.
	bool Coop = false;
	// The fewest people who may start the match in a network lobby; 1 for any map that is not a co-op map.
	int MinPeople = 1;
	std::vector<LobbyEnemyType> Enemies;
	// Computer seats on the people's team.
	std::vector<LobbyEnemyType> Allies;
	std::vector<int> DisallowedSides;
	std::vector<int> DisallowedColors;
	// The computer seats' handicap, or -1 for the lobby's own difficulty.
	int Difficulty = -1;
	// Whether the computer seats are on one team, which the mod's CoopEnemiesAllied key sets.
	bool EnemiesAllied = true;
	// The mode's own locks, which hold for any map.
	bool NoTeams = false;
	bool RandomStarts = false;
	bool HumansOnly = false;
	LobbyTeamRule Teams = LobbyTeamRule::FREE;
	bool ForceBases = false;

	// Whether a person or computer player who plays may have this team; -1 is no team.
	bool Team_Allowed(int team) const;
	// The team of a person in a network lobby: their own when they may have it, otherwise none, or where everyone needs a
	// team the first or the second, whichever holds fewer of the others.
	int Settled_Team(int team, std::vector<int> const & others) const;

	// Every computer seat the map fixes, the people's allies first.
	std::vector<LobbyEnemyType> Computers(void) const;

	// A country or colour a person may take. A random country (-1) is allowed only when none is barred.
	bool Side_Allowed(int side) const;
	bool Color_Allowed(int color) const;
	// Whether a computer seat holds the start, counted from 0.
	bool Start_Reserved(int start) const;
	// Whether a person may choose this start, counted from 0; -1 is a random one.
	bool Start_Allowed(int start) const;
	// The first of these countries a person may take; -1 when none.
	int First_Side(std::vector<int> const & countries) const;
	// The first color below `count` that a person may take and `taken` does not hold; -1 when none.
	int First_Color(int count, std::function<bool(int color)> const & taken) const;
	// Why these people (spectators not counted) are too few to start, in words for a player; empty when they are enough.
	std::string People_Problem(int people) const;
	// A line for a log: the seats and what is barred.
	std::string Describe(void) const;
};


// Inline, so the CnCNet room's rules can ask them without the declaration reader.
inline bool LobbyLayoutType::Side_Allowed(int side) const
{
	if (side < 0) {
		return(DisallowedSides.empty());
	}
	return(std::find(DisallowedSides.begin(), DisallowedSides.end(), side) == DisallowedSides.end());
}


inline bool LobbyLayoutType::Color_Allowed(int color) const
{
	return(std::find(DisallowedColors.begin(), DisallowedColors.end(), color) == DisallowedColors.end());
}


inline bool LobbyLayoutType::Team_Allowed(int team) const
{
	if (Teams == LobbyTeamRule::REQUIRED) {
		return(team >= 0);
	}
	return(team < 0 || (!Coop && !NoTeams && Teams == LobbyTeamRule::FREE));
}


inline int LobbyLayoutType::Settled_Team(int team, std::vector<int> const & others) const
{
	if (Team_Allowed(team)) {
		return(team);
	}
	if (Teams != LobbyTeamRule::REQUIRED) {
		return(-1);
	}
	return(std::count(others.begin(), others.end(), 1) < std::count(others.begin(), others.end(), 0) ? 1 : 0);
}


inline std::vector<LobbyEnemyType> LobbyLayoutType::Computers(void) const
{
	std::vector<LobbyEnemyType> seats = Allies;
	seats.insert(seats.end(), Enemies.begin(), Enemies.end());
	return(seats);
}


inline bool LobbyLayoutType::Start_Reserved(int start) const
{
	std::vector<LobbyEnemyType> const seats = Computers();
	return(std::any_of(seats.begin(), seats.end(), [start](LobbyEnemyType const & seat) { return(seat.Start == start); }));
}


inline bool LobbyLayoutType::Start_Allowed(int start) const
{
	return(start < 0 || (!RandomStarts && !(Coop && Start_Reserved(start))));
}


inline int LobbyLayoutType::First_Side(std::vector<int> const & countries) const
{
	auto const found = std::find_if(countries.begin(), countries.end(), [this](int country) { return(Side_Allowed(country)); });
	return(found == countries.end() ? -1 : *found);
}


inline int LobbyLayoutType::First_Color(int count, std::function<bool(int color)> const & taken) const
{
	for (int color = 0; color < count; color++) {
		if (Color_Allowed(color) && !taken(color)) {
			return(color);
		}
	}
	return(-1);
}


// A name in the country list that stands for one of several countries picked at random, such as Mental Omega's "Any
// Soviets": the options file's [RandomSelectors] entry, whose value lists the countries by their place in the lobby's
// country list, counted from 0 and not counting Random.
struct LobbySelectorType
{
	std::string Name;
	std::vector<int> Sides;
};


// One colour of the options file's [MPColors]: the name the lobby shows, the swatch it draws and the colour's place in the
// game's own list, as the CnCNet client reads it (`Name=red,green,blue,index`).
struct LobbyColorType
{
	std::string Name;
	unsigned char Red = 0;
	unsigned char Green = 0;
	unsigned char Blue = 0;
	int Index = 0;
};


struct LobbyMapType
{
	// As [MultiMaps] names it, such as Maps\Standard\example.
	std::string Path;
	// The map's file name, lower case, which is how a map on hand is matched to its declaration.
	std::string File;
	std::string Description;
	std::vector<std::string> Modes;
	std::vector<LobbyForcedType> Forced;
	std::vector<LobbyKeyValueType> ForcedLaunch;
	// True when the mod has no file for the map, so no lobby offers it.
	bool Missing = false;
	LobbyCoopMapType Coop;
};


// The person's choice: a mode, and a value for each option they set. Forced values are not stored here, so a
// choice comes back when another mode stops forcing it.
struct LobbyChoiceType
{
	std::string Mode;
	std::vector<std::pair<std::string, int>> Values;

	bool Is_Empty(void) const {return(Mode.empty());}
	int Value_Of(std::string_view option, int fallback) const;
	void Set(std::string const & option, int value);

	// One line, "Mode|option=value|...", for a settings file and a save.
	std::string To_Text(void) const;
	static LobbyChoiceType From_Text(std::string_view text);
};


struct LobbyResolvedType
{
	int Value = 0;
	bool Forced = false;
	// The UI name of the mode that forced it, or empty when the map did.
	std::string ForcedBy;
};


class LobbyDeclarationsClass
{
	public:
		// Reads [GameModes], the mode and map sections, and the options a lobby section lists, such as
		// SkirmishLobby. False when neither file declares a mode.
		bool Read(LobbyIniClass const & maps, LobbyIniClass const & options, std::string_view lobby);

		bool Is_Empty(void) const {return(Modes.empty());}

		// Marks each mode whose map code file is missing, with the file named in its Problem. exists tells whether a path,
		// taken from the declaration folder, is there. With legacy_paths, a mode whose own file is missing takes the file
		// its section's CustomIniPath names from the same folder, when that is there.
		void Check_Map_Codes(std::function<bool(std::string const & path)> const & exists, bool legacy_paths = true);

		// Marks each declared map whose file the mod lacks. A mode that some declared map names, and no other map can be
		// picked for, whose maps are all missing, cannot be played and says so in its Problem. exists tells whether a map
		// file name, such as example.map, is on hand.
		void Check_Map_Files(std::function<bool(std::string const & file)> const & exists);

		// One line for each mode that cannot be played and each declared map that is missing, for the log. hidden says
		// whether the lobby drops such modes (Drop_Unplayable_Modes) or lists them disabled.
		std::vector<std::string> Availability_Lines(bool hidden) const;

		// Removes every mode that cannot be played, for a mod that asks for them hidden.
		void Drop_Unplayable_Modes(void);

		// Read lists a mode that only a map's GameModes names, as the client does, from the mode's own section. A listed
		// mode that no map names, has no section and shares its UI name with another mode that a map names is the same
		// mode spelled for display, and is dropped. Call after CustomMapModes is set.
		void Drop_Duplicate_Modes(void);

		bool Mode_Is_Playable(int mode) const;
		// The wanted mode when it can be played, otherwise the first mode that can; -1 when none can.
		int Playable_Mode(int wanted) const;

		int Find_Mode(std::string_view name) const;
		int Find_Option(std::string_view name) const;
		// The declaration of a map file, matched by file name alone; -1 when none declares it.
		int Find_Map(std::string_view file) const;

		// The seats the mode and the map fix. Not Coop when the map is not declared a co-op map or is not offered in the mode.
		LobbyLayoutType Layout(int mode, std::string_view file) const;

		// A map the declarations name is offered in its modes; any other map in the modes listed in CustomMapModes.
		bool Map_In_Mode(std::string_view file, int mode) const;

		// The option values after the mode's forced options, then the map's, are applied over the choice.
		std::vector<LobbyResolvedType> Resolve(LobbyChoiceType const & choice, std::string_view file) const;

		// The launch keys in the order the client writes them: the options, [ForcedSpawnIniOptions], the mode's
		// forced keys, then the map's. A key written twice keeps its first place and its last value.
		std::vector<LobbyKeyValueType> Launch_Keys(LobbyChoiceType const & choice, std::string_view file) const;

		// The overlay files in the order they apply over the map: the mode's map code, GlobalCode.ini, the
		// check boxes in their order, then the drop-downs.
		// GlobalCode.ini is left out when with_global is false, since a mod need not have it.
		std::vector<std::string> Overlays(LobbyChoiceType const & choice, std::string_view file, bool with_global = true) const;

		// A number that stands for the modes and options as declared, so a host and a guest can tell they read the same
		// files: it covers the mode names, and each option's name, kind and item count.
		unsigned int Signature(void) const;

		// A choice as the two short texts a network room sends: the mode's name, and one character per option in
		// declared order, a base 36 digit for a value the person set and '.' for the rest. Choice_From_Digits
		// reads them back; false when the mode is not declared or the digits do not match the options.
		std::string Choice_Digits(LobbyChoiceType const & choice) const;
		bool Choice_From_Digits(std::string_view mode, std::string_view digits, LobbyChoiceType & choice) const;

		// A choice by name, so a room and its guests need not declare the same lists: a token for every declared option,
		// of a four character code made from its name and one base 36 digit for its value, default or not (short, since a
		// chat line is limited). Choice_From_Tokens reads the mode's name and the tokens against these declarations and
		// returns empty, or why it cannot: the mode or a sent option is not declared, a value is out of range, or an option
		// here that writes a launch key or applies a file is not in the host's. Other options here take their default.
		std::string Choice_Tokens(LobbyChoiceType const & choice) const;
		std::string Choice_From_Tokens(std::string_view mode, std::string_view tokens, LobbyChoiceType & choice) const;

		// The signature and the mode and option counts as text, for a room to send and a log to show both sides' files.
		std::string Declared_Text(void) const;

		// A choice as the one line a LAN lobby sends: "LN", Declared_Text, the tokens, then the mode's name, apart by
		// '|'. Network_Read also reads the earlier line, "L", the signature, the digits, the mode, which needs equal
		// declarations. It gives why a line differs in problem when that is not null.
		std::string Network_Text(LobbyChoiceType const & choice) const;
		enum class NetworkReadType
		{
			OK,
			MALFORMED,
			SIGNATURE,
			UNKNOWN_MODE,
			DIFFERENT,
			UNPLAYABLE,
		};
		NetworkReadType Network_Read(std::string_view text, LobbyChoiceType & choice, std::string * problem = nullptr) const;

		// These are the game's own modes (stocklobby.h), not a mod's: the first is the match a lobby sets up without a mode.
		bool Stock = false;

		std::vector<LobbyModeType> Modes;
		std::vector<LobbyOptionType> Options;
		std::vector<LobbyMapType> Maps;
		std::vector<LobbyKeyValueType> ForcedLaunch;
		std::vector<LobbySelectorType> Selectors;
		std::vector<LobbyColorType> Colors;
		std::vector<std::string> CustomMapModes;
		// Whether a co-op map's computer seats are allies of each other, from the mod's [Lobby] CoopEnemiesAllied.
		bool CoopEnemiesAllied = true;
		// Whether a co-op map's MinPlayers is the fewest people who may start it, from the mod's [Lobby] CoopMinPlayers.
		bool CoopMinPlayers = true;
};


// The name a lobby shows for a map, in one format: the declared description, else the map's own name, else its file name
// read as words. A leading player count such as "(2) " or "(2-4) " is dropped, since the lobby shows the count in its own
// column, and a name the interface font cannot draw is passed over for the next. With tidy set, a placeholder such as
// "No Name" or "<none>" is passed over too, and a name in one case, or made from a file name, gets capitals on its words.
std::string Lobby_Map_Name(std::string_view declared, std::string_view own, std::string_view file, bool tidy = true);

// The file name a map path declares, lower case with .map added: Maps\Standard\Example gives example.map.
std::string Lobby_Map_File(std::string_view path);

// The folders a map list ([MultiMaps]) names, each once and in list order, with forward slashes and a slash at the end.
// A map at the top of the mod folder adds none, and neither does a path that could leave the mod folder.
std::vector<std::string> Lobby_Map_Folders(LobbyIniClass const & maps);

// Reads a file an overlay names, from the declaration folder. False when it cannot be read.
using LobbyIniLoader = std::function<bool(std::string const & path, LobbyIniClass & ini)>;

// Applies an overlay over the map the way the client merges map code: its [GameModeIncludes] entry for the mode adds
// a second file, its ReplaceMap<Section> sections swap or remove the map's objects of a type, and every other entry
// replaces the map's entry of that name. An empty value removes the map's entry.
void Lobby_Apply_Map_Code(INIClass & map, LobbyIniClass const & code, std::string_view mode, LobbyIniLoader const & loader);
