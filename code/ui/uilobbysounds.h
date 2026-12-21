/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The alerts of the multiplayer lobbies: a player joins or leaves a room, a message arrives, everyone is ready and the game is
// about to start. Each plays a sound of the game's list and some flash the taskbar button (lobbyalerts.h decides which, from the
// player's Lobby alerts setting). The sounds are the rules' PlayerJoined, PlayerLeft (GameClosed where the rules set none, as
// the stock rules do), IncomingMessage and GameForming, or the sound a mod's [Lobby] SoundJoin=, SoundLeave=, SoundMessage= or
// SoundStart= names ("none" for silence). A mod's [Lobby] Sounds= forces the sounds on or off.

#pragma once

#include "lobbyalerts.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>


using UILobbyCue = LobbyAlert;

/// One thing that happened in a lobby, and who it concerns.
struct UILobbyEvent
{
	UILobbyCue Cue = UILobbyCue::JOIN;
	bool Own = false;
	bool Ignored = false;
	bool Host = false;
	bool Mentioned = false;
	// Set by the autotest cue step to treat the window as in front or behind; a run that hides its window has no real answer.
	std::optional<bool> InFront;
};


/// Whether the sounds play: the mod's [Lobby] Sounds= when it sets one, otherwise whether the player's Lobby alerts is not Off.
bool UI_Lobby_Sounds_In_Force(void);

/// Whether a mod sets [Lobby] Sounds=, so the player's setting does not decide the sounds.
bool UI_Lobby_Sounds_Forced(void);

/// What raises an alert. The game sets it to UI_Lobby_Alert_Raise; a harness with no audio leaves it empty and alerts do nothing.
inline std::function<void(UILobbyEvent const &)> & UI_Lobby_Alert_Handler(void)
{
	static std::function<void(UILobbyEvent const &)> handler;
	return(handler);
}

/// Decides, plays the sound, flashes the button and logs "AUTOTEST lobby alert <name> sound=<0|1> flash=<0|1> front=<0|1>".
void UI_Lobby_Alert_Raise(UILobbyEvent const & event);

/// Raises an alert; screens use this.
inline void UI_Lobby_Alert(UILobbyEvent const & event)
{
	if (UI_Lobby_Alert_Handler()) {
		UI_Lobby_Alert_Handler()(event);
	}
}

/// Raises the alert of another player's action in the player's own room (the autotest steps use this).
inline void UI_Lobby_Cue(UILobbyCue cue)
{
	UILobbyEvent event;
	event.Cue = cue;
	event.Host = true;
	event.Mentioned = true;
	UI_Lobby_Alert(event);
}

/// The name of a cue as the log and the mod keys say it: join, leave, message, start or ready.
char const * UI_Lobby_Cue_Name(UILobbyCue cue);


struct UILobbyPlayer
{
	std::string Name;
	bool Own = false;
	bool Ignored = false;
};


/// What a lobby screen shows at one look.
struct UILobbyScene
{
	std::vector<UILobbyPlayer> Players;
	/// The newest chat line another player wrote and the player does not ignore; empty for none.
	std::string LastSaid;
	/// Whether that line names the player.
	bool Mentioned = false;
	/// Whether the game is about to start, and whether the player started it.
	bool Starting = false;
	bool StartedByPlayer = false;
	bool Host = false;
	/// Whether the player hosts and every other player is ready.
	bool EveryoneReady = false;
};


/// Watches what a lobby screen shows and finds the events it calls for: a name that joined the players, a name that left, a
/// chat line from someone else, everyone getting ready and the game starting. The first look only takes note of what is
/// there, so opening a room that already holds players is silent.
class UILobbyCuesClass
{
	public:
		/// Returns the events, in the order join, leave, message, ready, start, one for each change. A changed LastSaid is a
		/// new message; comparing the line, not a count, keeps the cue working once a long chat drops its oldest lines.
		std::vector<UILobbyEvent> Changes(UILobbyScene const & scene)
		{
			std::vector<UILobbyEvent> events;
			auto const find = [](std::vector<UILobbyPlayer> const & list, std::string const & name) {
				return(std::find_if(list.begin(), list.end(), [&](UILobbyPlayer const & p) { return(p.Name == name); }));
			};
			auto const add = [&](UILobbyCue cue, bool own, bool ignored, bool mentioned) {
				UILobbyEvent event;
				event.Cue = cue;
				event.Own = own;
				event.Ignored = ignored;
				event.Host = scene.Host;
				event.Mentioned = mentioned;
				events.push_back(event);
			};
			if (Seen) {
				for (UILobbyPlayer const & player : scene.Players) {
					if (find(Players, player.Name) == Players.end()) {
						add(UILobbyCue::JOIN, player.Own, player.Ignored, false);
					}
				}
				for (UILobbyPlayer const & player : Players) {
					if (find(scene.Players, player.Name) == scene.Players.end()) {
						add(UILobbyCue::LEAVE, player.Own, player.Ignored, false);
					}
				}
				if (!scene.LastSaid.empty() && scene.LastSaid != LastSaid) {
					add(UILobbyCue::MESSAGE, false, false, scene.Mentioned);
				}
				if (scene.EveryoneReady && !Ready) {
					add(UILobbyCue::READY, false, false, false);
				}
				if (scene.Starting && !Started) {
					add(UILobbyCue::START, scene.StartedByPlayer, false, false);
				}
			}
			Seen = true;
			Players = scene.Players;
			LastSaid = scene.LastSaid;
			Ready = scene.EveryoneReady;
			Started = scene.Starting;
			return(events);
		}

	private:
		bool Seen = false;
		std::vector<UILobbyPlayer> Players;
		std::string LastSaid;
		bool Ready = false;
		bool Started = false;
};
