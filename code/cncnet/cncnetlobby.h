/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// What the CnCNet lobby screen shows: the connection state, the channels we
// sit in with their users and recent chat, private conversations, and the
// games announced in the broadcast channel. It is built only from IRC events
// and a clock, and copies cheaply, so the game thread reads a copy while the
// network thread keeps the original.

#pragma once

#include "cncnet/cncnetgame.h"
#include "cncnet/cncnetignore.h"
#include "cncnet/ircclient.h"

#include <cstdint>
#include <deque>
#include <string>
#include <vector>


enum class CnCNetStatus
{
	OFFLINE,
	CONNECTING,
	ONLINE,
	RECONNECTING,
	FAILED
};


struct CnCNetUserType
{
	std::string Nick;
	std::string Ident;      // Empty until the user is seen joining.
	bool Operator = false;
};


enum class CnCNetLineKind
{
	CHAT,
	NOTICE,
	ACTION,
	SYSTEM
};


struct CnCNetChatLineType
{
	CnCNetLineKind Kind = CnCNetLineKind::CHAT;
	std::string Nick;
	std::string Text;
	uint64_t Time = 0;
};


struct CnCNetChannelType
{
	std::string Name;       // "#channel", or the other user's nick for a private conversation.
	bool Private = false;
	std::string Topic;
	std::vector<CnCNetUserType> Users;      // Operators first, then by nick.
	std::deque<CnCNetChatLineType> Lines;
	int Unread = 0;
};


struct CnCNetGameType
{
	std::string HostNick;
	CnCNetGameListingType Listing;
	bool Compatible = false;    // Same game version as ours, so joining can work.
	uint64_t LastSeen = 0;
};


struct CnCNetLobbyConfigType
{
	std::string BroadcastChannel = "#cncnet-yr-games";
	std::string GameVersion;
	std::string RoomPrefix = "#cncnet-yr-game";
	std::size_t MaxLines = 200;
	std::size_t MaxRoomMessages = 256;
	std::size_t MaxPrivate = 50;
};


// How long the lobby waits for the chat server's answer to a nick change.
inline constexpr uint64_t RENAME_WAIT_MS = 10000;


class CnCNetLobbyClass
{
	public:
		explicit CnCNetLobbyClass(CnCNetLobbyConfigType config = CnCNetLobbyConfigType());

		void Apply(IRCEventType const & event, uint64_t now);
		void Expire(uint64_t now);

		void Set_Status(CnCNetStatus status, std::string const & text);
		void Connection_Lost(std::string const & reason, uint64_t now);
		void Add_System_Line(std::string const & channel, std::string const & text, uint64_t now);
		void Add_Own_Line(std::string const & channel, std::string const & text, uint64_t now);
		void Mark_Read(std::string const & channel);

		// The nicks whose chat is hidden: nothing they say in a channel or in private is kept, and what they said
		// before is dropped, with any private conversation with them. Our own nick is never hidden. Their joins,
		// parts and the room messages that run the game are not chat and still arrive.
		void Set_Ignored(CnCNetIgnoreListClass const & ignored);
		bool Is_Ignored(std::string const & nick) const;

		// Names the conversation the player has open. It is never dropped to make room for a new private
		// conversation. Past MaxPrivate conversations, a new sender replaces the oldest conversation with
		// nothing unread; when all have unread lines, the oldest one that is not open.
		void Set_Viewed(std::string const & channel) { ViewedChannel = channel; }

		CnCNetStatus Status(void) const { return(CurrentStatus); }
		std::string const & Status_Text(void) const { return(StatusText); }
		std::string const & Own_Nick(void) const { return(OwnNick); }

		// Whether we asked for another nick and the server has not answered, so Own_Nick may be about to change.
		// The wait ends after RENAME_WAIT_MS at the latest.
		bool Renaming(void) const { return(!RenameTo.empty()); }
		void Begin_Rename(std::string const & nick, uint64_t now);

		std::vector<CnCNetChannelType> const & Channels(void) const { return(ChannelList); }
		CnCNetChannelType const * Find_Channel(std::string const & name) const;
		std::vector<CnCNetGameType> const & Games(void) const { return(GameList); }

		// Events for the game room to act on, oldest first: CTCP messages other
		// than game listings, refused joins, joins, parts and kicks in channels
		// named with RoomPrefix, and every quit and nick change. Taking them
		// clears the list; past MaxRoomMessages the oldest are dropped.
		std::vector<IRCEventType> Take_Room_Messages(void);

		// Whether a channel from a game listing can be joined as a room: it starts with RoomPrefix, is not the
		// broadcast channel and holds no comma, space or control character, which a JOIN would read as more channels.
		bool Valid_Room_Channel(std::string const & channel) const;

		static bool Same_Nick(std::string const & a, std::string const & b);

		// True for the channel named by the config's BroadcastChannel, which carries game listings rather than chat.
		bool Is_Broadcast_Channel(std::string const & name) const;

	private:
		CnCNetChannelType * Channel(std::string const & name, bool create, bool is_private = false);
		void Remove_Channel(std::string const & name);
		bool Make_Room_For_Private(void);
		void Add_Line(CnCNetChannelType & channel, CnCNetLineKind kind, std::string const & nick, std::string const & text, uint64_t now);
		void Add_User(CnCNetChannelType & channel, CnCNetUserType user);
		void Remove_User(CnCNetChannelType & channel, std::string const & nick);
		void Sort_Users(CnCNetChannelType & channel);
		void Remove_Games_Of(std::string const & nick);
		void Game_Listing(std::string const & nick, std::string const & arguments, uint64_t now);
		void Queue_Room_Message(IRCEventType const & event);
		void Queue_Room_Message_If_Room(IRCEventType const & event);
		CnCNetChannelType * Incoming_Channel(IRCEventType const & event);
		bool Is_Room_Channel(std::string const & name) const;
		void Apply_Nick_Changed(IRCEventType const & event, uint64_t now);
		void Apply_Joined(IRCEventType const & event);
		void Apply_Parted(IRCEventType const & event);
		void Apply_Quit(IRCEventType const & event);
		void Apply_Kicked(IRCEventType const & event, uint64_t now);
		void Apply_CTCP(IRCEventType const & event, uint64_t now);
		void Apply_Names(IRCEventType const & event);
		void Apply_Channel_Refused(IRCEventType const & event, uint64_t now);

		CnCNetLobbyConfigType Config;
		CnCNetStatus CurrentStatus = CnCNetStatus::OFFLINE;
		std::string StatusText;
		std::string OwnNick;
		std::string RenameTo;           // The nick we asked for; empty when no answer is awaited.
		uint64_t RenameSince = 0;
		std::string ViewedChannel;
		std::vector<CnCNetChannelType> ChannelList;
		std::vector<CnCNetGameType> GameList;
		std::vector<IRCEventType> RoomMessages;
		CnCNetIgnoreListClass Ignored;
};
