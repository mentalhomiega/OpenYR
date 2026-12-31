/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The CnCNet lobby screen: the game list with a search and filters, the chat
// with a tab for every channel and private conversation, and the user list.

#pragma once

#include "cncnet/cncnetlobby.h"
#include "ui/uilobbysounds.h"
#include "ui/uiscreen.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

class CnCNetSessionClass;
class UIViewClass;


// One status glyph of a game row: a shape (lock, key, play or warn) and the words it stands for, so no state is shown by colour
// alone.
struct UICnCNetGlyph
{
	std::string Name;
	std::string Tip;
};


struct UICnCNetGameRow
{
	std::string Host;
	std::string Name;
	std::string Map;
	std::string Players;
	std::string Status;         // "Open", "Locked", "In progress", "Password", "Full" or "Other version"; never shown by colour alone.
	std::string Tip;
	std::string Hover;          // The whole row in words, for the hover tip: the columns cut long names short.
	std::vector<UICnCNetGlyph> Glyphs;  // A padlock for a locked game, a key for a password, a play mark for one in progress, a warning for another version.
	bool Joinable = false;
	bool Watchable = false;     // A running match of a room that can have late spectators.
	bool Selected = false;
};


struct UICnCNetTabRow
{
	std::string Label;
	std::string Channel;
	bool Selected = false;
	bool Unread = false;
};


struct UICnCNetUserRow
{
	std::string Name;
	std::string Mark;           // "@" for a channel operator.
	bool Selected = false;
	bool Ignored = false;       // Their chat is hidden; the row says "ignored" in words as well.
};


struct UICnCNetLineRow
{
	std::string Time;
	std::string Nick;
	std::string Text;
	std::string Kind;           // chat, own, notice, action or system; the view styles each by class.
};


struct UICnCNetLobbyState
{
	std::string Status;
	bool Online = false;
	bool Failed = false;

	std::string Filter;
	bool HideLocked = false;
	bool HideOther = true;
	std::vector<UICnCNetGameRow> Games;
	int Game = -1;
	std::string GameCount;
	std::string Detail;

	std::vector<UICnCNetTabRow> Tabs;
	int Tab = 0;
	std::string Topic;
	std::vector<UICnCNetLineRow> Lines;
	std::string Say;
	std::vector<UICnCNetUserRow> Users;
	int User = -1;
	std::string UserCount;

	std::string Name;           // The player's name as typed, the one the skirmish and LAN screens use.
	std::string Password;

	bool CanJoin = false;
	bool CanHost = false;
	bool CanWhisper = false;
	bool CanClose = false;
	bool CanIgnore = false;
	std::string IgnoreLabel = "Ignore";     // "Unignore" while the player picked is ignored.
	bool JoinWatches = false;               // The game picked is a running match that lets people watch, so Join reads "Watch".
	std::string JoinTip;
	std::string HostTip;
};


enum class UICnCNetLobbyChoice
{
	NONE,
	JOIN,
	HOST,
	WATCH
};


class UICnCNetLobbyPresenterClass : public UIPresenterClass
{
	public:
		// rename keeps a name the player typed and gives it to the session.
		UICnCNetLobbyPresenterClass(CnCNetSessionClass & session, std::string chat_channel, std::string name,
			std::function<void(std::string const &)> rename);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UICnCNetLobbyState State;

		// Bumped whenever the rows change, so the view rebuilds lists only then.
		uint64_t Generation = 0;

		// What closed the screen: a game to join or to watch (its room channel, host and
		// password) or a game to host with the password typed.
		UICnCNetLobbyChoice Choice = UICnCNetLobbyChoice::NONE;
		std::string JoinChannel;
		std::string JoinHost;
		std::string JoinName;

		// Ready to show the lobby again after a room closes.
		void Reopen(void);

	private:
		void Rebuild(void);
		void Take_Name(void);
		std::string Name_Problem(void) const;
		void Build_Games(void);
		void Build_Chat(void);
		std::string Current_Channel(void) const;
		void Open_Conversation(std::string const & nick);
		void Close_Conversation(std::string const & channel);
		void Send_Line(std::string const & channel, std::string const & text);

		CnCNetSessionClass & Session;
		std::string ChatChannel;
		std::string NameInUse;
		std::function<void(std::string const &)> Rename;
		CnCNetLobbyClass Lobby;
		uint64_t Revision = 0;
		std::string SelectedHost;
		std::string SelectedChannel;
		std::string SelectedUser;
		std::vector<std::string> ClosedTabs;
		std::vector<std::string> OpenedTabs;
		std::vector<std::string> SeenPrivate;
		std::string ViewedSent;
		// The sound cue for a message from someone else in the tab shown; it starts again when another tab is shown.
		UILobbyCuesClass Cues;
		std::string CuedChannel;
};


std::unique_ptr<UIViewClass> UI_CnCNet_Lobby_View(UICnCNetLobbyPresenterClass & presenter);

// Runs the lobby until the player leaves it. False without opening the screen
// when the settings name no server the lobby may reach.
bool UI_CnCNet_Lobby_Dialog(void);

// True when the settings turn the native lobby on, so the CnCNet page offers it.
bool UI_CnCNet_Lobby_Enabled(void);
