/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The cues of the multiplayer lobbies: a player joins or leaves a room, a message arrives, and the game is about to start.
// The player's Lobby sounds setting turns them on or off, and a mod's [Lobby] Sounds= forces it either way. Each cue plays a
// sound of the game's list: the rules' PlayerJoined, PlayerLeft and IncomingMessage and GameForming by default, or the
// sound a mod's [Lobby] SoundJoin=, SoundLeave=, SoundMessage= or SoundStart= names ("none" for silence).

#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <vector>


enum class UILobbyCue
{
	JOIN,
	LEAVE,
	MESSAGE,
	START
};


/// Whether the cues play: the mod's [Lobby] Sounds= when it sets one, otherwise the player's Lobby sounds setting.
bool UI_Lobby_Sounds_In_Force(void);

/// Whether a mod sets [Lobby] Sounds=, so the player's setting does not apply.
bool UI_Lobby_Sounds_Forced(void);

/// What plays a cue. The game sets it to UI_Lobby_Cue_Play; a harness with no audio leaves it empty and cues do nothing.
inline std::function<void(UILobbyCue)> & UI_Lobby_Cue_Handler(void)
{
	static std::function<void(UILobbyCue)> handler;
	return(handler);
}

/// Plays the cue's sound when the cues are on, and logs "AUTOTEST lobby cue <name> played" or "muted".
void UI_Lobby_Cue_Play(UILobbyCue cue);

/// Calls for a cue; screens use this.
inline void UI_Lobby_Cue(UILobbyCue cue)
{
	if (UI_Lobby_Cue_Handler()) {
		UI_Lobby_Cue_Handler()(cue);
	}
}

/// The name of a cue as the log and the mod keys say it: join, leave, message or start.
char const * UI_Lobby_Cue_Name(UILobbyCue cue);


/// Watches what a lobby screen shows and finds the cues it calls for: a name that joined the players, a name that left, a
/// chat line from someone else, and the game starting. The first call only takes note of what is there, so opening a room
/// that already holds players is silent.
class UILobbyCuesClass
{
	public:
		/// players: the names in the room. last_said: the newest chat line another player wrote (empty for none). starting:
		/// whether the game is about to start. A changed last_said is a new message; comparing the line, not a count, keeps
		/// the cue working once a long chat drops its oldest lines. Returns the cues to play, in the order join, leave,
		/// message, start, one for each change.
		std::vector<UILobbyCue> Changes(std::vector<std::string> const & players, std::string const & last_said, bool starting)
		{
			std::vector<UILobbyCue> cues;
			auto const held = [](std::vector<std::string> const & names, std::string const & name) {
				return(std::find(names.begin(), names.end(), name) != names.end());
			};
			if (Seen) {
				for (std::string const & name : players) {
					if (!held(Players, name)) {
						cues.push_back(UILobbyCue::JOIN);
					}
				}
				for (std::string const & name : Players) {
					if (!held(players, name)) {
						cues.push_back(UILobbyCue::LEAVE);
					}
				}
				if (!last_said.empty() && last_said != LastSaid) {
					cues.push_back(UILobbyCue::MESSAGE);
				}
				if (starting && !Started) {
					cues.push_back(UILobbyCue::START);
				}
			}
			Seen = true;
			Players = players;
			LastSaid = last_said;
			Started = starting;
			return(cues);
		}

	private:
		bool Seen = false;
		std::vector<std::string> Players;
		std::string LastSaid;
		bool Started = false;
};
