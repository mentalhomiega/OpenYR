/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uilobbyrows.h"

#include "ui/uiclamp.h"


int UI_Lobby_Build_Rows(LobbyDeclarationsClass const & lobby, LobbyChoiceType const & choice, std::string_view map_file,
	std::string_view key_prefix, bool read_only, std::vector<UISettingRow> & rows)
{
	std::vector<LobbyResolvedType> const resolved = lobby.Resolve(choice, map_file);
	int locked = 0;
	rows.clear();
	for (std::size_t index = 0; index < lobby.Options.size(); index++) {
		LobbyOptionType const & option = lobby.Options[index];
		if (!option.Shown) {
			continue;
		}
		UISettingRow row;
		row.Kind = option.Kind == LobbyOptionKind::CHECK ? UISettingRowKind::SWITCH : UISettingRowKind::CHOICE;
		row.Key = std::string(key_prefix) + option.Name;
		row.Label = option.Label;
		row.Tip = option.Tip;
		row.Items = option.Labels;
		row.Value = resolved[index].Value;
		row.Start = row.Value;
		row.Default = option.Default;
		if (resolved[index].Forced) {
			std::string const by = resolved[index].ForcedBy.empty() ? "the map" : resolved[index].ForcedBy;
			row.Locked = true;
			row.Note = "Set by " + by;
			row.Tip = "Set by " + by + "." + std::string(row.Tip.empty() ? "" : " ") + row.Tip;
			locked++;
		} else if (read_only) {
			row.Locked = true;
			row.Note = "Set by the host";
			row.Tip = std::string("Set by the host.") + (row.Tip.empty() ? "" : " ") + row.Tip;
		}
		rows.push_back(row);
	}
	UI_Setting_Rows_Refresh(rows, [](SettingCondition) { return(true); });
	return(locked);
}


void UI_Lobby_Take_Rows(std::vector<UISettingRow> const & rows, std::string_view key_prefix, LobbyChoiceType & choice)
{
	for (UISettingRow const & row : rows) {
		if (row.Kind != UISettingRowKind::HEADING && !row.Locked && row.Key.starts_with(key_prefix)) {
			choice.Set(row.Key.substr(key_prefix.size()), row.Value);
		}
	}
}


std::string UI_Lobby_Mode_Label(LobbyModeType const & mode)
{
	return(mode.Problem.empty() ? mode.UIName : mode.UIName + " (unavailable)");
}


std::string UI_Lobby_Mode_Tip(LobbyDeclarationsClass const & lobby, int mode, int locked)
{
	std::string tip = Index_In_Range(mode, lobby.Modes.size()) ? lobby.Modes[mode].Tip : std::string();
	if (locked != 0) {
		tip += (tip.empty() ? "" : " ") + UI_Lobby_Locked_Tip(locked);
	}
	for (LobbyModeType const & mode : lobby.Modes) {
		if (!mode.Problem.empty()) {
			tip += (tip.empty() ? "" : " ") + mode.UIName + " is unavailable. " + mode.Problem;
			break;
		}
	}
	return(tip);
}


std::string UI_Lobby_Locked_Tip(int locked)
{
	return(locked == 0 ? std::string() : std::to_string(locked) + (locked == 1 ? " option is" : " options are") + " set by this mode or map.");
}
