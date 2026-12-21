/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The multiplayer lobbies' alerts: what a lobby event earns, a sound and a flashing taskbar button, from who caused it, whether
// the window is in front, the player's Lobby alerts setting and how long ago the last sound of its kind played. Pure, so a test
// can run every case (docs/LOBBY_MODES.md). The screens' side is ui/uilobbysounds.h.

#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>


enum class LobbyAlert
{
	JOIN,
	LEAVE,
	MESSAGE,
	START,
	READY
};

// The values of the Lobby alerts setting (Options.LobbyAlerts): sound and a flashing button, sound only, or neither.
enum class LobbyAlertMode
{
	ON,
	SOUND_ONLY,
	OFF
};

// The least time between two sounds of one kind, so sixteen players joining at once make one sound.
constexpr long long LOBBY_ALERT_GAP_MS = 500;


struct LobbyAlertCase
{
	LobbyAlert Event = LobbyAlert::JOIN;
	bool Own = false;            // The player's own action: no alert.
	bool Ignored = false;        // The player ignores whoever caused it: no alert.
	bool Host = false;           // The player hosts the room.
	bool Mentioned = false;      // For a message: it names the player.
	bool InFront = false;        // The game window has the focus.
	LobbyAlertMode Mode = LobbyAlertMode::ON;
	std::optional<bool> SoundForced;   // A mod's [Lobby] Sounds=, which wins over the setting for the sound.
	long long NowMs = 0;
	long long LastSoundMs = -1;  // When a sound of this kind last played; negative for never.
};


struct LobbyAlertDecision
{
	bool Sound = false;
	bool Flash = false;

	bool operator==(LobbyAlertDecision const & other) const { return(Sound == other.Sound && Flash == other.Flash); }
};


/// What the event earns. The sound plays whatever the window shows. The button flashes only while the window is not in
/// front: when a player joins the host's room, when everyone is ready (host), when a message names the player, and when the
/// match starts.
inline LobbyAlertDecision Lobby_Alert_Decide(LobbyAlertCase const & c)
{
	LobbyAlertDecision decision;
	if (c.Own || c.Ignored) {
		return(decision);
	}
	bool const sound_on = c.SoundForced.value_or(c.Mode != LobbyAlertMode::OFF);
	bool const spaced = c.LastSoundMs < 0 || c.NowMs - c.LastSoundMs >= LOBBY_ALERT_GAP_MS;
	decision.Sound = sound_on && spaced && c.Event != LobbyAlert::READY;

	bool wanted = false;
	switch (c.Event) {
		case LobbyAlert::JOIN:
		case LobbyAlert::READY:
			wanted = c.Host;
			break;
		case LobbyAlert::MESSAGE:
			wanted = c.Mentioned;
			break;
		case LobbyAlert::START:
			wanted = true;
			break;
		default:
			break;
	}
	decision.Flash = wanted && c.Mode == LobbyAlertMode::ON && !c.InFront;
	return(decision);
}


/// Decides in turn and remembers when each kind last sounded.
class LobbyAlertGateClass
{
	public:
		LobbyAlertDecision Decide(LobbyAlertCase c)
		{
			long long & last = Last[(int)c.Event];
			c.LastSoundMs = last;
			LobbyAlertDecision const decision = Lobby_Alert_Decide(c);
			if (decision.Sound) {
				last = c.NowMs;
			}
			return(decision);
		}

	private:
		long long Last[5] = {-1, -1, -1, -1, -1};
};


/// Whether a chat line names the player: their name as a whole word, in any letter case, in what was said (not in the "Name: "
/// that begins the line, nor in the "* Name " of an action).
inline bool Lobby_Line_Names(std::string const & line, std::string const & name)
{
	if (name.empty()) {
		return(false);
	}
	size_t from = 0;
	if (line.rfind("* ", 0) == 0) {
		from = line.find(' ', 2);
	} else {
		size_t const colon = line.find(": ");
		from = (colon == std::string::npos) ? 0 : colon + 2;
	}
	if (from == std::string::npos) {
		return(false);
	}
	auto const word = [](unsigned char c) { return(std::isalnum(c) || c == '_' || c == '-' || c == '[' || c == ']'); };
	for (size_t at = from; at + name.size() <= line.size(); at++) {
		bool same = true;
		for (size_t i = 0; i < name.size() && same; i++) {
			same = std::tolower((unsigned char)line[at + i]) == std::tolower((unsigned char)name[i]);
		}
		if (same && (at == 0 || !word((unsigned char)line[at - 1]))
				&& (at + name.size() == line.size() || !word((unsigned char)line[at + name.size()]))) {
			return(true);
		}
	}
	return(false);
}
