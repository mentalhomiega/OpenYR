/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "stocklobby.h"

#include "strutil.h"

#include <algorithm>


namespace
{

// The filter gamemd gives a map that lists no mode (0x69AE10).
char const * const STANDARD_FILTER = "standard";

// The label a mode's name comes from, without this prefix, names the mode in a save, a replay and a network lobby, since
// it is the same in every language.
constexpr std::string_view LABEL_PREFIX = "GUI:";


LobbyModeType Stock_Mode(MPModeType const & mode, std::function<std::string(std::string const &)> const & text,
	std::function<bool(std::string const &)> const & present)
{
	LobbyModeType stock;
	stock.Name = mode.Name.starts_with(LABEL_PREFIX) ? mode.Name.substr(LABEL_PREFIX.size()) : mode.Name;
	stock.UIName = text(mode.Name);
	stock.Tip = text(mode.Tip);
	stock.ForcedLaunch.push_back(LobbyKeyValueType{"GameMode", std::to_string(mode.Index)});
	stock.ForceBases = mode.Kind == MPModeKind::Unholy;
	if (!mode.AlliesAllowed) {
		stock.Teams = LobbyTeamRule::NONE;
		stock.ForceNoTeams = true;
	} else if (mode.MustAlly) {
		stock.Teams = LobbyTeamRule::REQUIRED;
	}
	if (!present(mode.RulesOverride)) {
		stock.Problem = mode.RulesOverride + " is missing.";
	}
	return(stock);
}

}


LobbyDeclarationsClass Stock_Lobby_Build(std::vector<MPModeType> const & modes, std::vector<StockMapType> const & maps,
	std::string_view random_map, std::function<std::string(std::string const & label)> const & text,
	std::function<bool(std::string const & file)> const & present)
{
	LobbyDeclarationsClass lobby;

	std::vector<MPModeType> offered;
	for (MPModeType const & mode : modes) {
		LobbyModeType const stock = Stock_Mode(mode, text, present);
		if (mode.Kind != MPModeKind::Cooperative && mode.Kind != MPModeKind::Siege && !stock.UIName.empty()) {
			offered.push_back(mode);
			lobby.Modes.push_back(stock);
		}
	}

	lobby.Stock = !lobby.Modes.empty();

	auto const modes_where = [&](std::function<bool(MPModeType const &)> const & wanted) {
		std::vector<std::string> names;
		for (std::size_t index = 0; index < offered.size(); index++) {
			if (wanted(offered[index])) {
				names.push_back(lobby.Modes[index].Name);
			}
		}
		return(names);
	};
	lobby.CustomMapModes = modes_where([](MPModeType const & mode) { return(Equals_No_Case(mode.MapFilter, STANDARD_FILTER)); });

	LobbyMapType generated;
	generated.File = Lower(random_map);
	generated.Modes = modes_where([](MPModeType const & mode) { return(mode.RandomMapsAllowed); });
	lobby.Maps.push_back(generated);

	for (StockMapType const & map : maps) {
		std::vector<std::string> const filters = Split_List(map.Filters, ',', TRIM_SPACE_TAB, true);
		LobbyMapType declared;
		declared.Path = map.File;
		declared.File = Lower(map.File);
		declared.Modes = modes_where([&filters](MPModeType const & mode) {
			return(std::any_of(filters.begin(), filters.end(), [&mode](std::string const & filter) { return(Equals_No_Case(filter, mode.MapFilter)); }));
		});
		// A map of the player's own is never lost to a list that names no mode we offer.
		if (!filters.empty() && !(map.Loose && declared.Modes.empty()) && lobby.Find_Map(declared.File) < 0) {
			lobby.Maps.push_back(declared);
		}
	}
	return(lobby);
}
